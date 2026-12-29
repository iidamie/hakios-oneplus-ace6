/* SPDX-License-Identifier: MIT */
#ifndef ACE6_TELEMETRY_H
#define ACE6_TELEMETRY_H

#include <pthread.h>
#include <stdint.h>
#include <stddef.h>

#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "The telemetry v1 wire format requires a little-endian target"
#endif

#define ACE6_RECORD_MAGIC 0x31523641u
#define ACE6_RECORD_BYTES 1024
#define ACE6_PAYLOAD_BYTES 960
#define ACE6_JOURNAL_SLOTS 8192
#define ACE6_JOURNAL_HEADER 4096
#define ACE6_LOG_RECORD 1
#define ACE6_BATTERY_RECORD 2
#define ACE6_STATUS_RECORD 3

/* Version 1 uses little-endian integers, including the 8-byte receiver ACK.
 * crc32 covers all 1024 bytes with the crc32 field temporarily zeroed. */
struct ace6_record {
    uint32_t magic;
    uint16_t version, kind;
    uint8_t session[16];
    uint64_t sequence, monotonic_ns, source_start, source_end;
    uint32_t length, checksum;
    uint8_t data[ACE6_PAYLOAD_BYTES];
};
_Static_assert(sizeof(struct ace6_record) == ACE6_RECORD_BYTES, "wire record size");

struct ace6_journal {
    int fd;
    uint8_t session[16];
    uint64_t last, log_cursor, durable;
    pthread_mutex_t lock;
};

uint64_t ace6_monotonic_ns(void);
uint32_t ace6_record_checksum(const struct ace6_record *record);
int ace6_record_valid(const struct ace6_record *record, const uint8_t session[16]);
int ace6_journal_open(struct ace6_journal *journal, const char *path, uint64_t boot);
int ace6_journal_append(struct ace6_journal *journal, uint16_t kind, uint64_t start,
    uint64_t end, const void *data, size_t bytes, uint64_t ns);
int ace6_journal_read(struct ace6_journal *journal, uint64_t *next, struct ace6_record *record);
int ace6_journal_sync(struct ace6_journal *journal);
void ace6_journal_close(struct ace6_journal *journal);
size_t ace6_battery_sample(char *data, size_t capacity);

#endif
