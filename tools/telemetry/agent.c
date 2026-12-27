/* SPDX-License-Identifier: MIT */
#define _DEFAULT_SOURCE
#include "telemetry.h"
#include "../../hackios-xnu-kernel/xnu26/files/bsd/sys/ace6_log.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/sysctl.h>
#endif

static volatile sig_atomic_t stopping;
static void stop_agent(int signal_number) { (void)signal_number; stopping = 1; }

struct sender {
    struct ace6_journal *journal;
    struct sockaddr_in address;
    uint8_t token[32];
};

static int exact_io(int fd, void *data, size_t bytes, int writing)
{
    size_t done = 0;
    while (done < bytes && !stopping) {
        ssize_t count = writing ? send(fd, (char *)data + done, bytes - done, 0) :
            recv(fd, (char *)data + done, bytes - done, 0);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return -1;
        done += (size_t)count;
    }
    return done == bytes ? 0 : -1;
}

static int connect_receiver(struct sender *sender)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    int flags = fcntl(fd, F_GETFL);
    if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) != 0) goto failed;
    if (connect(fd, (struct sockaddr *)&sender->address, sizeof(sender->address)) != 0) {
        if (errno != EINPROGRESS) goto failed;
        struct pollfd wait = {.fd = fd, .events = POLLOUT};
        if (poll(&wait, 1, 1000) <= 0) goto failed;
        int error = 0;
        socklen_t bytes = sizeof(error);
        if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &bytes) != 0 || error != 0) goto failed;
    }
    if (fcntl(fd, F_SETFL, flags) != 0) goto failed;
    struct timeval timeout = {.tv_sec = 1};
    if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) != 0 ||
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) != 0) goto failed;
    return fd;
failed:
    close(fd);
    return -1;
}

static int transfer_session(int fd, struct sender *sender)
{
    uint8_t hello[56];
    memcpy(hello, "ACE6LOG1", 8);
    memcpy(hello + 8, sender->journal->session, 16);
    memcpy(hello + 24, sender->token, 32);
    uint64_t acknowledged;
    if (exact_io(fd, hello, sizeof(hello), 1) != 0 ||
        exact_io(fd, &acknowledged, sizeof(acknowledged), 0) != 0) return -1;
    pthread_mutex_lock(&sender->journal->lock);
    uint64_t last = sender->journal->last;
    pthread_mutex_unlock(&sender->journal->lock);
    if (acknowledged > last) return -1;
    uint64_t next = acknowledged + 1;
    while (!stopping) {
        struct ace6_record record;
        int found = ace6_journal_read(sender->journal, &next, &record);
        if (found < 0) return -1;
        if (!found) { usleep(100000); continue; }
        /* Never let a receiver acknowledge a record that could disappear from
         * our recovered sequence history after a local power loss. */
        if (ace6_journal_sync(sender->journal) != 0) return -1;
        if (exact_io(fd, &record, sizeof(record), 1) != 0 ||
            exact_io(fd, &acknowledged, sizeof(acknowledged), 0) != 0 || acknowledged != next) return -1;
        ++next;
    }
    return 0;
}

static void *send_records(void *context)
{
    struct sender *sender = context;
    unsigned delay = 1;
    while (!stopping) {
        int fd = connect_receiver(sender);
        if (fd >= 0) {
            delay = 1;
            (void)transfer_session(fd, sender);
            close(fd);
        }
        for (unsigned i = 0; i < delay * 10 && !stopping; ++i) usleep(100000);
        if (delay < 16) delay *= 2;
    }
    return NULL;
}

static int read_token(const char *path, uint8_t token[32])
{
    FILE *file = fopen(path, "r");
    if (!file) return -1;
    char text[66];
    size_t bytes = fread(text, 1, sizeof(text), file);
    int extra = fgetc(file);
    fclose(file);
    if ((bytes != 64 && (bytes != 65 || text[64] != '\n')) || extra != EOF) return -1;
    for (unsigned i = 0; i < 32; ++i) {
        unsigned value = 0;
        for (unsigned j = 0; j < 2; ++j) {
            char c = text[2 * i + j];
            if (c >= '0' && c <= '9') value = value * 16 + (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') value = value * 16 + (unsigned)(c - 'a' + 10);
            else return -1;
        }
        token[i] = (uint8_t)value;
    }
    return 0;
}

static int log_chunk(int input, uint64_t cursor, struct ace6_log_chunk *chunk)
{
    memset(chunk, 0, sizeof(*chunk));
    if (input >= 0) {
        ssize_t bytes = pread(input, chunk->data, sizeof(chunk->data), (off_t)cursor);
        if (bytes < 0) return -1;
        chunk->start = cursor;
        chunk->length = (uint32_t)bytes;
        chunk->end = cursor + (uint64_t)bytes;
        chunk->total = chunk->end;
        chunk->version = ACE6_LOG_VERSION;
        chunk->monotonic_ns = ace6_monotonic_ns();
        return 0;
    }
#ifdef __APPLE__
    int name[CTL_MAXNAME];
    size_t count = CTL_MAXNAME - 3;
    if (sysctlnametomib("kern.ace6_log", name, &count) != 0) return -1;
    name[count++] = ACE6_LOG_VERSION;
    name[count++] = (int)(uint32_t)(cursor >> 32);
    name[count++] = (int)(uint32_t)cursor;
    size_t bytes = sizeof(*chunk);
    if (sysctl(name, (u_int)count, chunk, &bytes, NULL, 0) != 0) return -1;
    if (bytes != sizeof(*chunk)) { errno = EPROTO; return -1; }
    return 0;
#else
    errno = ENOTSUP;
    return -1;
#endif
}

static uint64_t boot_identity(void)
{
#ifdef __APPLE__
    /* Wall-clock corrections can change kern.boottime during the same boot. */
    char uuid[64] = {0};
    size_t bytes = sizeof(uuid);
    if (sysctlbyname("kern.bootsessionuuid", uuid, &bytes, NULL, 0) != 0) return 0;
    uint64_t identity = 0;
    unsigned digits = 0;
    for (unsigned i = 0; i < sizeof(uuid) && uuid[i] && digits < 16; ++i) {
        if (uuid[i] == '-') continue;
        unsigned value;
        if (uuid[i] >= '0' && uuid[i] <= '9') value = (unsigned)(uuid[i] - '0');
        else if (uuid[i] >= 'A' && uuid[i] <= 'F') value = (unsigned)(uuid[i] - 'A' + 10);
        else if (uuid[i] >= 'a' && uuid[i] <= 'f') value = (unsigned)(uuid[i] - 'a' + 10);
        else return 0;
        identity = (identity << 4) | value;
        ++digits;
    }
    return digits == 16 ? identity : 0;
#else
    return 1; /* The portable file-replay mode uses a stable test identity. */
#endif
}

int main(int argc, char **argv)
{
    if (argc != 5 && (argc != 7 || strcmp(argv[5], "--input"))) {
        fprintf(stderr, "usage: %s RECEIVER_IPV4 PORT TOKEN_FILE JOURNAL [--input LOG_FILE]\n", argv[0]);
        return 2;
    }
    umask(0077);
    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, stop_agent);
    signal(SIGTERM, stop_agent);
    struct sender sender = {.address = {.sin_family = AF_INET}};
    char *end;
    long port = strtol(argv[2], &end, 10);
    if (*end || port < 1 || port > 65535 ||
        inet_pton(AF_INET, argv[1], &sender.address.sin_addr) != 1 || read_token(argv[3], sender.token) != 0) {
        fprintf(stderr, "invalid receiver address, port or pairing token\n");
        return 2;
    }
    sender.address.sin_port = htons((uint16_t)port);
    int input = -1;
    if (argc == 7 && (input = open(argv[6], O_RDONLY | O_CLOEXEC)) < 0) { perror("input"); return 1; }
    uint64_t boot = boot_identity();
    if (!boot) { perror("boot identity"); return 1; }
    struct ace6_journal journal;
    if (ace6_journal_open(&journal, argv[4], boot) != 0) { perror("journal"); return 1; }
    sender.journal = &journal;
    pthread_t network;
    int error = pthread_create(&network, NULL, send_records, &sender);
    if (error != 0) { errno = error; perror("network worker"); ace6_journal_close(&journal); return 1; }
    uint64_t cursor = journal.log_cursor, next_sample = 0, next_sync = 0;
    int result = 0, previous_error = 0;
    while (!stopping) {
        for (unsigned i = 0; i < 64; ++i) {
            struct ace6_log_chunk chunk;
            if (log_chunk(input, cursor, &chunk) != 0) {
                if (errno != EAGAIN && errno != previous_error) {
                    char note[96];
                    int current_error = errno;
                    int count = snprintf(note, sizeof(note), "loader log read errno=%d", current_error);
                    if (ace6_journal_append(&journal, ACE6_STATUS_RECORD, cursor, cursor, note, (size_t)count,
                        ace6_monotonic_ns()) != 0) { result = 1; stopping = 1; }
                    previous_error = current_error;
                }
                break;
            }
            previous_error = 0;
            if (chunk.version != ACE6_LOG_VERSION || chunk.length > ACE6_PAYLOAD_BYTES ||
                chunk.start < cursor || chunk.end != chunk.start + chunk.length || chunk.end > chunk.total) {
                fprintf(stderr, "invalid loader log snapshot\n"); result = 1; stopping = 1; break;
            }
            if (!chunk.length && chunk.start == cursor) break;
            if (ace6_journal_append(&journal, ACE6_LOG_RECORD, chunk.start, chunk.end,
                chunk.data, chunk.length, chunk.monotonic_ns) != 0) {
                perror("journal write"); result = 1; stopping = 1; break;
            }
            cursor = chunk.end;
        }
        uint64_t now = ace6_monotonic_ns();
        if (now >= next_sample) {
            char data[ACE6_PAYLOAD_BYTES];
            size_t bytes = input < 0 ? ace6_battery_sample(data, sizeof(data)) : 0;
            if (bytes && ace6_journal_append(&journal, ACE6_BATTERY_RECORD, cursor, cursor, data, bytes, now) != 0) {
                perror("battery journal"); result = 1; stopping = 1;
            }
            next_sample = now + 1000000000;
        }
        if (now >= next_sync) {
            if (ace6_journal_sync(&journal) != 0) { perror("journal sync"); result = 1; stopping = 1; }
            next_sync = now + 1000000000;
        }
        usleep(250000);
    }
    pthread_join(network, NULL);
    ace6_journal_close(&journal);
    if (input >= 0) close(input);
    return result;
}
