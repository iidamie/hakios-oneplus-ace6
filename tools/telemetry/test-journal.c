/* SPDX-License-Identifier: MIT */
#define _DEFAULT_SOURCE
#include "telemetry.h"
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    char directory[] = "/tmp/ace6-journal-XXXXXX", path[256], previous[280];
    assert(mkdtemp(directory));
    snprintf(path, sizeof(path), "%s/spool", directory);
    snprintf(previous, sizeof(previous), "%s.previous", path);
    struct ace6_journal journal;
    assert(ace6_journal_open(&journal, path, 1) == 0);
    struct ace6_journal duplicate;
    assert(ace6_journal_open(&duplicate, path, 1) < 0);
    for (uint64_t i = 0; i < ACE6_JOURNAL_SLOTS + 7; ++i)
        assert(ace6_journal_append(&journal, 1, i, i + 1, "x", 1, i * 10) == 0);
    uint64_t next = 1;
    struct ace6_record record;
    assert(ace6_journal_read(&journal, &next, &record) == 1 && next == 8);
    assert(record.sequence == 8 && record.source_start == 7);
    record.data[0] ^= 1;
    assert(!ace6_record_valid(&record, journal.session));
    uint8_t session[16];
    memcpy(session, journal.session, 16);
    ace6_journal_close(&journal);
    assert(ace6_journal_open(&journal, path, 1) == 0);
    assert(journal.last == ACE6_JOURNAL_SLOTS + 7 && journal.log_cursor == journal.last);
    assert(!memcmp(session, journal.session, 16));
    /* Tear the oldest overwrite and prove it becomes a sequence gap. */
    uint32_t zero = 0;
    assert(pwrite(journal.fd, &zero, sizeof(zero), ACE6_JOURNAL_HEADER + 7 * ACE6_RECORD_BYTES) == sizeof(zero));
    next = 8;
    assert(ace6_journal_read(&journal, &next, &record) == 1 && next == 9);
    ace6_journal_close(&journal);
    assert(ace6_journal_open(&journal, path, 2) == 0);
    assert(journal.last == 0 && access(previous, R_OK) == 0);
    assert(memcmp(session, journal.session, 16));
    ace6_journal_close(&journal);
    unlink(path);
    unlink(previous);
    rmdir(directory);
    puts("Journal bounds, restart, exclusive owner, CRC, torn slot and prior boot passed");
}
