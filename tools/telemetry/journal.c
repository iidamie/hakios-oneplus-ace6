/* SPDX-License-Identifier: MIT */
#define _DEFAULT_SOURCE
#include "telemetry.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>
#ifdef __APPLE__
#include <mach/mach_time.h>
#include <stdlib.h>
#endif

struct journal_header {
    uint8_t magic[8], session[16];
    uint64_t boot;
    uint32_t slots, record_bytes;
    uint8_t reserved[ACE6_JOURNAL_HEADER - 44];
    uint32_t checksum;
};
_Static_assert(sizeof(struct journal_header) == ACE6_JOURNAL_HEADER, "journal header size");

uint64_t ace6_monotonic_ns(void)
{
#ifdef __APPLE__
    mach_timebase_info_data_t scale;
    mach_timebase_info(&scale);
    return (uint64_t)((__uint128_t)mach_absolute_time() * scale.numer / scale.denom);
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000000000 + (uint64_t)now.tv_nsec;
#endif
}

uint32_t ace6_record_checksum(const struct ace6_record *record)
{
    struct ace6_record copy = *record;
    copy.checksum = 0;
    return (uint32_t)crc32(0, (const Bytef *)&copy, sizeof(copy));
}

int ace6_record_valid(const struct ace6_record *record, const uint8_t session[16])
{
    return record->magic == ACE6_RECORD_MAGIC && record->version == 1 && record->sequence != 0 &&
        record->kind >= ACE6_LOG_RECORD && record->kind <= ACE6_STATUS_RECORD &&
        record->length <= ACE6_PAYLOAD_BYTES && !memcmp(record->session, session, 16) &&
        (record->kind != ACE6_LOG_RECORD ||
            (record->source_end >= record->source_start &&
             record->source_end - record->source_start == record->length)) &&
        record->checksum == ace6_record_checksum(record);
}

static off_t slot_offset(uint64_t sequence)
{
    return ACE6_JOURNAL_HEADER + (off_t)((sequence - 1) % ACE6_JOURNAL_SLOTS) * ACE6_RECORD_BYTES;
}

static int new_header(struct journal_header *header, uint64_t boot)
{
    memset(header, 0, sizeof(*header));
    memcpy(header->magic, "A6SPOOL1", 8);
#ifdef __APPLE__
    arc4random_buf(header->session, sizeof(header->session));
#else
    int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    ssize_t count = read(fd, header->session, sizeof(header->session));
    close(fd);
    if (count != sizeof(header->session)) return -1;
#endif
    header->boot = boot;
    header->slots = ACE6_JOURNAL_SLOTS;
    header->record_bytes = ACE6_RECORD_BYTES;
    header->checksum = (uint32_t)crc32(0, (Bytef *)header, sizeof(*header) - 4);
    return 0;
}

int ace6_journal_open(struct ace6_journal *journal, const char *path, uint64_t boot)
{
    memset(journal, 0, sizeof(*journal));
    journal->fd = -1;
    struct journal_header header;
    int fd = open(path, O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) return -1;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) goto failed;
    struct stat metadata;
    if (fstat(fd, &metadata) != 0 || !S_ISREG(metadata.st_mode) || metadata.st_nlink != 1 ||
        metadata.st_uid != geteuid() || (metadata.st_mode & 077) != 0) {
        errno = EACCES;
        goto failed;
    }
    if (metadata.st_size != 0) {
        if (pread(fd, &header, sizeof(header), 0) != sizeof(header) ||
            memcmp(header.magic, "A6SPOOL1", 8) || header.slots != ACE6_JOURNAL_SLOTS ||
            header.record_bytes != ACE6_RECORD_BYTES ||
            header.checksum != crc32(0, (Bytef *)&header, sizeof(header) - 4)) {
            errno = EINVAL;
            goto failed;
        }
        if (header.boot != boot) {
            /* Preserve the previous boot for USB retrieval. Bound storage to two files. */
            char previous[4096];
            if (snprintf(previous, sizeof(previous), "%s.previous", path) >= (int)sizeof(previous)) {
                errno = ENAMETOOLONG;
                goto failed;
            }
            if (rename(path, previous) != 0) goto failed;
            close(fd);
            return ace6_journal_open(journal, path, boot);
        }
    } else {
        if (new_header(&header, boot) != 0 ||
            pwrite(fd, &header, sizeof(header), 0) != sizeof(header) ||
            ftruncate(fd, ACE6_JOURNAL_HEADER + (off_t)ACE6_JOURNAL_SLOTS * ACE6_RECORD_BYTES) != 0 ||
            fsync(fd) != 0) goto failed;
    }
    memcpy(journal->session, header.session, 16);
    uint64_t last_cursor = 0;
    for (unsigned slot = 0; slot < ACE6_JOURNAL_SLOTS; ++slot) {
        struct ace6_record record;
        if (pread(fd, &record, sizeof(record), ACE6_JOURNAL_HEADER + (off_t)slot * sizeof(record)) != sizeof(record))
            goto failed;
        if (!ace6_record_valid(&record, journal->session) ||
            (record.sequence - 1) % ACE6_JOURNAL_SLOTS != slot) continue;
        if (record.sequence > journal->last) journal->last = record.sequence;
        if (record.sequence > last_cursor) {
            last_cursor = record.sequence;
            journal->log_cursor = record.source_end;
        }
    }
    int error = pthread_mutex_init(&journal->lock, NULL);
    if (error != 0) { errno = error; goto failed; }
    journal->durable = journal->last;
    journal->fd = fd;
    return 0;
failed:
    {
        int error = errno;
        close(fd);
        errno = error;
        return -1;
    }
}

int ace6_journal_append(struct ace6_journal *journal, uint16_t kind, uint64_t start,
    uint64_t end, const void *data, size_t bytes, uint64_t ns)
{
    if (bytes > ACE6_PAYLOAD_BYTES) { errno = EINVAL; return -1; }
    struct ace6_record record = {.magic = ACE6_RECORD_MAGIC, .version = 1, .kind = kind,
        .monotonic_ns = ns, .source_start = start, .source_end = end, .length = (uint32_t)bytes};
    memcpy(record.session, journal->session, 16);
    memcpy(record.data, data, bytes);
    pthread_mutex_lock(&journal->lock);
    record.sequence = journal->last + 1;
    record.checksum = ace6_record_checksum(&record);
    ssize_t count = pwrite(journal->fd, &record, sizeof(record), slot_offset(record.sequence));
    if (count == sizeof(record)) {
        journal->last = record.sequence;
        if (kind == ACE6_LOG_RECORD) journal->log_cursor = end;
    }
    pthread_mutex_unlock(&journal->lock);
    if (count != sizeof(record)) { if (count >= 0) errno = EIO; return -1; }
    return 0;
}

int ace6_journal_read(struct ace6_journal *journal, uint64_t *next, struct ace6_record *record)
{
    pthread_mutex_lock(&journal->lock);
    uint64_t oldest = journal->last >= ACE6_JOURNAL_SLOTS ? journal->last - ACE6_JOURNAL_SLOTS + 1 : 1;
    if (*next < oldest) *next = oldest;
    int result = 0;
    while (*next <= journal->last) {
        if (pread(journal->fd, record, sizeof(*record), slot_offset(*next)) != sizeof(*record)) {
            result = -1;
            break;
        }
        if (ace6_record_valid(record, journal->session) && record->sequence == *next) {
            result = 1;
            break;
        }
        /* A crash can tear a slot overwrite. The next surviving sequence makes
         * that hole visible to the receiver and the offline exporter. */
        ++*next;
    }
    pthread_mutex_unlock(&journal->lock);
    if (result < 0) errno = EIO;
    return result;
}

void ace6_journal_close(struct ace6_journal *journal)
{
    (void)ace6_journal_sync(journal);
    close(journal->fd);
    pthread_mutex_destroy(&journal->lock);
}

int ace6_journal_sync(struct ace6_journal *journal)
{
    pthread_mutex_lock(&journal->lock);
    int result = 0;
    if (journal->durable < journal->last) {
        do { result = fsync(journal->fd); } while (result < 0 && errno == EINTR);
        if (result == 0) journal->durable = journal->last;
    }
    pthread_mutex_unlock(&journal->lock);
    return result;
}
