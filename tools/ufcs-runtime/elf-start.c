#include "elf-start.h"

#include <string.h>

enum {
    AT_NULL = 0,
    AT_PHDR = 3,
    AT_PHENT = 4,
    AT_PHNUM = 5,
    AT_PAGESZ = 6,
    AT_BASE = 7,
    AT_ENTRY = 9,
    AT_UID = 11,
    AT_EUID = 12,
    AT_GID = 13,
    AT_EGID = 14,
    AT_SECURE = 23,
    AT_RANDOM = 25,
    AT_EXECFN = 31,
    ANDROID_SYSTEM_ID = 1000,
};

struct guest_range {
    uint64_t base;
    uint64_t limit;
};

static bool overlaps(struct guest_range first, struct guest_range second)
{
    return first.base < second.limit && second.base < first.limit;
}

static bool page_aligned(uint64_t value)
{
    return (value & (ACE6_ELF_PAGE_SIZE - 1)) == 0;
}

static void write64(unsigned char *destination, uint64_t value)
{
    for (unsigned index = 0; index < 8; index++) {
        destination[index] = (unsigned char)(value >> (index * 8));
    }
}

bool ace6_elf_initial_stack(const struct ace6_elf_image *program, uint64_t program_bias,
                            const struct ace6_elf_image *linker, uint64_t linker_bias,
                            void *stack, size_t stack_size, uint64_t stack_base,
                            const unsigned char random[16], struct ace6_elf_start *start)
{
    static const char executable[] = "/odm/bin/hw/ufcsd";
    const size_t random_size = 16;
    if (!page_aligned(program_bias) || !page_aligned(linker_bias) || !page_aligned(stack_base) ||
        !page_aligned(stack_size) || stack_size < ACE6_ELF_PAGE_SIZE ||
        program_bias > UINT64_MAX - program->limit || linker_bias > UINT64_MAX - linker->limit ||
        stack_base > UINT64_MAX - stack_size) {
        return false;
    }
    struct guest_range program_range = {program_bias + program->base, program_bias + program->limit};
    struct guest_range linker_range = {linker_bias + linker->base, linker_bias + linker->limit};
    struct guest_range stack_range = {stack_base, stack_base + stack_size};
    if (overlaps(program_range, linker_range) || overlaps(program_range, stack_range) ||
        overlaps(linker_range, stack_range)) {
        return false;
    }

    size_t path_offset = stack_size - sizeof(executable);
    size_t random_offset = path_offset - random_size;
    uint64_t words[] = {
        1, stack_base + path_offset, 0, /* argc and argv */
        0,                             /* envp */
        AT_PHDR, program_bias + program->program_headers,
        AT_PHENT, ACE6_ELF_PROGRAM_HEADER_SIZE,
        AT_PHNUM, program->program_header_count,
        AT_PAGESZ, ACE6_ELF_PAGE_SIZE,
        AT_BASE, linker_bias,
        AT_ENTRY, program_bias + program->entry,
        AT_UID, ANDROID_SYSTEM_ID, AT_EUID, ANDROID_SYSTEM_ID,
        AT_GID, ANDROID_SYSTEM_ID, AT_EGID, ANDROID_SYSTEM_ID,
        AT_SECURE, 0,
        AT_RANDOM, stack_base + random_offset,
        AT_EXECFN, stack_base + path_offset,
        AT_NULL, 0,
    };
    size_t offset = (random_offset - sizeof(words)) & ~(size_t)15;
    unsigned char *memory = stack;
    memset(memory, 0, stack_size);
    memcpy(memory + path_offset, executable, sizeof(executable));
    memcpy(memory + random_offset, random, random_size);
    for (size_t index = 0; index < sizeof(words) / sizeof(words[0]); index++) {
        write64(memory + offset + 8 * index, words[index]);
    }
    *start = (struct ace6_elf_start){linker_bias + linker->entry, stack_base + offset};
    return true;
}
