#ifndef ACE6_UFCS_ELF_IMAGE_H
#define ACE6_UFCS_ELF_IMAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ACE6_ELF_PAGE_SIZE UINT64_C(4096)
#define ACE6_ELF_PROGRAM_HEADER_SIZE 56u

enum ace6_elf_permission {
    ACE6_ELF_EXECUTE = 1,
    ACE6_ELF_WRITE = 2,
    ACE6_ELF_READ = 4,
};

struct ace6_elf_segment {
    uint64_t address;
    uint64_t offset;
    uint64_t file_size;
    uint64_t memory_size;
    unsigned permissions;
};

struct ace6_elf_image {
    uint64_t base;
    uint64_t limit;
    uint64_t entry;
    uint64_t program_headers;
    uint16_t program_header_count;
    struct ace6_elf_segment segments[16];
    size_t segment_count;
};

/* This layout describes interpreted guest memory. A guest executable segment
 * must never be passed to the host CPU as executable code. */
bool ace6_elf_parse(const void *data, size_t size, bool main_program,
                    struct ace6_elf_image *image);

/* The destination covers [image->base, image->limit). The interpreter is
 * responsible for enforcing the per-segment guest permissions. */
bool ace6_elf_materialize(const void *data, size_t size, bool main_program,
                           struct ace6_elf_image *image, void *memory, size_t memory_size);

/* Check an access to the initial guest image. Addresses are relative to the
 * load bias. Anonymous mappings and subsequent mprotect are separate. */
bool ace6_elf_check_access(const struct ace6_elf_image *image, uint64_t address,
                            size_t size, unsigned permissions);

#endif
