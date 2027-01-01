#include "elf-image.h"

#include <string.h>

enum {
    ELF_HEADER_SIZE = 64,
    ELF_MAX_PROGRAM_HEADERS = 128,
    ELF_MAX_IMAGE_SIZE = 64 * 1024 * 1024,
    PT_LOAD = 1,
    PT_INTERP = 3,
    PT_PHDR = 6,
    PT_GNU_STACK = 0x6474e551,
};

static uint16_t read16(const unsigned char *bytes)
{
    return (uint16_t)(bytes[0] | (unsigned)bytes[1] << 8);
}

static uint32_t read32(const unsigned char *bytes)
{
    return read16(bytes) | (uint32_t)read16(bytes + 2) << 16;
}

static uint64_t read64(const unsigned char *bytes)
{
    return read32(bytes) | (uint64_t)read32(bytes + 4) << 32;
}

static bool contains(uint64_t extent, uint64_t start, uint64_t size)
{
    return start <= extent && size <= extent - start;
}

static uint64_t page_floor(uint64_t address)
{
    return address & ~(ACE6_ELF_PAGE_SIZE - 1);
}

static uint64_t segment_limit(struct ace6_elf_segment segment)
{
    return page_floor(segment.address + segment.memory_size + ACE6_ELF_PAGE_SIZE - 1);
}

static bool segment_add(struct ace6_elf_image *image, struct ace6_elf_segment segment,
                        uint64_t alignment, size_t file_extent)
{
    const unsigned write_execute = ACE6_ELF_WRITE | ACE6_ELF_EXECUTE;
    if (image->segment_count == sizeof(image->segments) / sizeof(image->segments[0]) ||
        segment.memory_size < segment.file_size || !segment.memory_size ||
        !contains(file_extent, segment.offset, segment.file_size) ||
        !contains(ELF_MAX_IMAGE_SIZE, segment.address, segment.memory_size) ||
        segment.permissions > (ACE6_ELF_READ | write_execute) ||
        (segment.permissions & write_execute) == write_execute ||
        alignment < ACE6_ELF_PAGE_SIZE || (alignment & (alignment - 1)) ||
        (segment.offset & (alignment - 1)) != (segment.address & (alignment - 1))) {
        return false;
    }

    uint64_t start = page_floor(segment.address);
    uint64_t limit = segment_limit(segment);
    /* Android maps file segments in ascending virtual address order. The
     * fixture loader rejects overlap instead of merging page permissions. */
    if (image->segment_count && start < image->limit) {
        return false;
    }
    if (!image->segment_count) {
        image->base = start;
    }
    image->limit = limit;
    image->segments[image->segment_count++] = segment;
    return true;
}

bool ace6_elf_parse(const void *data, size_t size, bool main_program,
                    struct ace6_elf_image *image)
{
    static const unsigned char identification[] = {0x7f, 'E', 'L', 'F', 2, 1, 1};
    static const char interpreter[] = "/system/bin/linker64";
    const unsigned char *bytes = data;
    if (size < ELF_HEADER_SIZE || memcmp(bytes, identification, sizeof(identification)) ||
        read16(bytes + 16) != 3 || read16(bytes + 18) != 183 || read32(bytes + 20) != 1 ||
        read16(bytes + 52) != ELF_HEADER_SIZE || read16(bytes + 54) != ACE6_ELF_PROGRAM_HEADER_SIZE) {
        return false;
    }

    uint64_t offset = read64(bytes + 32);
    uint16_t count = read16(bytes + 56);
    uint64_t table_size = (uint64_t)count * ACE6_ELF_PROGRAM_HEADER_SIZE;
    if (offset < ELF_HEADER_SIZE || count == 0 || count > ELF_MAX_PROGRAM_HEADERS ||
        !contains(size, offset, table_size)) {
        return false;
    }

    struct ace6_elf_image parsed = {
        .entry = read64(bytes + 24),
        .program_header_count = count,
    };
    bool has_interpreter = false;
    bool has_program_headers = false;
    bool has_entry = false;
    uint64_t declared_program_headers = 0;

    for (uint16_t index = 0; index < count; index++) {
        const unsigned char *header = bytes + offset + (size_t)index * ACE6_ELF_PROGRAM_HEADER_SIZE;
        uint32_t type = read32(header);
        struct ace6_elf_segment segment = {
            .address = read64(header + 16),
            .offset = read64(header + 8),
            .file_size = read64(header + 32),
            .memory_size = read64(header + 40),
            .permissions = read32(header + 4),
        };
        switch (type) {
        case PT_LOAD:
            if (!segment_add(&parsed, segment, read64(header + 48), size)) {
                return false;
            }
            if ((segment.permissions & ACE6_ELF_EXECUTE) && parsed.entry >= segment.address &&
                parsed.entry - segment.address < segment.file_size) {
                has_entry = true;
            }
            if ((segment.permissions & ACE6_ELF_READ) && offset >= segment.offset &&
                contains(segment.file_size, offset - segment.offset, table_size)) {
                if (parsed.program_headers) {
                    return false;
                }
                parsed.program_headers = segment.address + (offset - segment.offset);
            }
            break;
        case PT_INTERP:
            if (!main_program || has_interpreter || segment.file_size != sizeof(interpreter) ||
                !contains(size, segment.offset, segment.file_size) ||
                memcmp(bytes + segment.offset, interpreter, sizeof(interpreter))) {
                return false;
            }
            has_interpreter = true;
            break;
        case PT_PHDR:
            if (has_program_headers || segment.offset != offset || segment.file_size != table_size ||
                segment.memory_size != table_size) {
                return false;
            }
            has_program_headers = true;
            declared_program_headers = segment.address;
            break;
        case PT_GNU_STACK:
            if (segment.permissions & ACE6_ELF_EXECUTE) {
                return false;
            }
            break;
        }
    }

    if (has_interpreter != main_program || !has_entry || (parsed.entry & 3) ||
        !parsed.program_headers || (has_program_headers && declared_program_headers != parsed.program_headers)) {
        return false;
    }
    *image = parsed;
    return true;
}

bool ace6_elf_check_access(const struct ace6_elf_image *image, uint64_t address,
                            size_t size, unsigned permissions)
{
    if (!size || !permissions || address < image->base || !contains(image->limit, address, size)) {
        return false;
    }
    uint64_t end = address + size;
    for (size_t index = 0; index < image->segment_count; index++) {
        struct ace6_elf_segment segment = image->segments[index];
        uint64_t limit = segment_limit(segment);
        if (address >= limit) {
            continue;
        }
        if (address < page_floor(segment.address) || (permissions & segment.permissions) != permissions) {
            return false;
        }
        if (end <= limit) {
            return true;
        }
        address = limit;
    }
    return false;
}

bool ace6_elf_materialize(const void *data, size_t size, bool main_program,
                           struct ace6_elf_image *image, void *memory, size_t memory_size)
{
    struct ace6_elf_image parsed;
    if (!ace6_elf_parse(data, size, main_program, &parsed) || memory_size != parsed.limit - parsed.base) {
        return false;
    }
    const unsigned char *file = data;
    unsigned char *guest = memory;
    memset(guest, 0, memory_size);
    for (size_t index = 0; index < parsed.segment_count; index++) {
        const struct ace6_elf_segment *segment = &parsed.segments[index];
        const uint64_t page_offset = segment->address - page_floor(segment->address);
        /* A file-backed mmap includes the prefix of its first page. The rest
         * of the guest mapping is zero initialized, including .bss. */
        if (segment->file_size) {
            memcpy(guest + (segment->address - page_offset - parsed.base),
                   file + (segment->offset - page_offset), segment->file_size + page_offset);
        }
    }
    *image = parsed;
    return true;
}
