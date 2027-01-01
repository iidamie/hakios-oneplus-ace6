#include "elf-start.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t read64(const unsigned char *data)
{
    uint64_t value = 0;
    for (unsigned index = 0; index < 8; index++) {
        value |= (uint64_t)data[index] << (index * 8);
    }
    return value;
}

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0);
    long length = ftell(file);
    assert(length > 0 && fseek(file, 0, SEEK_SET) == 0);
    *size = (size_t)length;
    unsigned char *bytes = malloc(*size);
    assert(bytes && fread(bytes, 1, *size, file) == *size);
    assert(fclose(file) == 0);
    return bytes;
}

static struct ace6_elf_image check_image(const char *path, bool main_program)
{
    size_t size;
    unsigned char *file = read_file(path, &size);
    struct ace6_elf_image image;
    assert(!ace6_elf_parse(file, 63, main_program, &image));
    assert(!ace6_elf_parse(file, size, !main_program, &image));
    assert(ace6_elf_parse(file, size, main_program, &image));
    size_t memory_size = (size_t)(image.limit - image.base);
    unsigned char *memory = malloc(memory_size);
    assert(memory);
    memset(memory, 0x52, memory_size);
    assert(!ace6_elf_materialize(file, size, main_program, &image, memory, memory_size - 1));
    assert(memory[0] == 0x52);
    assert(ace6_elf_materialize(file, size, main_program, &image, memory, memory_size));
    assert(ace6_elf_check_access(&image, image.entry, 4, ACE6_ELF_EXECUTE));
    assert(!ace6_elf_check_access(&image, image.entry, 4, ACE6_ELF_WRITE));
    assert(!ace6_elf_check_access(&image, image.limit, 1, ACE6_ELF_READ));
    assert(!ace6_elf_check_access(&image, UINT64_MAX, 2, ACE6_ELF_READ));

    bool has_bss = false;
    for (size_t index = 0; index < image.segment_count; index++) {
        const struct ace6_elf_segment *segment = &image.segments[index];
        size_t base = (size_t)(segment->address - image.base);
        assert(memcmp(memory + base, file + segment->offset, (size_t)segment->file_size) == 0);
        for (size_t offset = segment->file_size; offset < segment->memory_size; offset++) {
            assert(memory[base + offset] == 0);
            has_bss = true;
        }
    }
    assert(has_bss);
    assert(memcmp(memory + (image.program_headers - image.base), file + read64(file + 32),
                  image.program_header_count * ACE6_ELF_PROGRAM_HEADER_SIZE) == 0);
    free(memory);

    struct ace6_elf_image rejected;
    size_t table = (size_t)read64(file + 32);
    for (size_t index = 0; index < image.program_header_count; index++) {
        unsigned char *header = file + table + index * ACE6_ELF_PROGRAM_HEADER_SIZE;
        if (header[0] == 1 && !header[1] && !header[2] && !header[3]) {
            unsigned char mode = header[4];
            header[4] = ACE6_ELF_READ | ACE6_ELF_WRITE | ACE6_ELF_EXECUTE;
            assert(!ace6_elf_parse(file, size, main_program, &rejected));
            header[4] = mode;
            unsigned char last_offset = header[15];
            header[15] = 0xff;
            assert(!ace6_elf_parse(file, size, main_program, &rejected));
            header[15] = last_offset;
        }
    }
    assert(ace6_elf_parse(file, size, main_program, &rejected));
    file[24] |= 1;
    assert(!ace6_elf_parse(file, size, main_program, &rejected));
    free(file);
    return image;
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s UFCS_ELF ANDROID_LINKER64\n", argv[0]);
        return 2;
    }
    struct ace6_elf_image program = check_image(argv[1], true);
    struct ace6_elf_image linker = check_image(argv[2], false);
    /* Same-device linker has RX and RW guest pages within one 16 KiB host page. */
    assert(linker.segment_count == 4);
    uint64_t boundary = linker.segments[2].address;
    assert(boundary % (16 * 1024) == ACE6_ELF_PAGE_SIZE);
    assert(ace6_elf_check_access(&linker, boundary - 4, 4, ACE6_ELF_EXECUTE));
    assert(!ace6_elf_check_access(&linker, boundary - 4, 8, ACE6_ELF_EXECUTE));
    assert(ace6_elf_check_access(&linker, boundary - 4, 8, ACE6_ELF_READ));
    assert(ace6_elf_check_access(&linker, boundary, 4, ACE6_ELF_WRITE));
    assert(!ace6_elf_check_access(&linker, boundary, 4, ACE6_ELF_EXECUTE));

    unsigned char stack[ACE6_ELF_PAGE_SIZE];
    unsigned char random[16] = {7, 1, 3, 5};
    struct ace6_elf_start start;
    uint64_t program_bias = 0x10000000;
    uint64_t linker_bias = 0x20000000;
    uint64_t stack_base = 0x30000000;
    assert(!ace6_elf_initial_stack(&program, program_bias, &linker, program_bias,
                                  stack, sizeof(stack), stack_base, random, &start));
    assert(!ace6_elf_initial_stack(&program, program_bias, &linker, linker_bias,
                                  stack, sizeof(stack), linker_bias, random, &start));
    assert(!ace6_elf_initial_stack(&program, program_bias, &linker, linker_bias,
                                  stack, sizeof(stack) - 1, stack_base, random, &start));
    assert(ace6_elf_initial_stack(&program, program_bias, &linker, linker_bias,
                                 stack, sizeof(stack), stack_base, random, &start));
    assert(start.pc == linker_bias + linker.entry && (start.sp & 15) == 0);
    assert(start.sp >= stack_base && start.sp - stack_base < sizeof(stack));
    const unsigned char *cursor = stack + (start.sp - stack_base);
    assert(read64(cursor) == 1);
    uint64_t argv0 = read64(cursor + 8) - stack_base;
    assert(argv0 < sizeof(stack) && strcmp((const char *)stack + argv0, "/odm/bin/hw/ufcsd") == 0);
    assert(read64(cursor + 16) == 0 && read64(cursor + 24) == 0);
    cursor += 32;
    unsigned observed = 0;
    const struct { uint64_t key; uint64_t value; } expected[] = {
        {3, program_bias + program.program_headers}, {4, ACE6_ELF_PROGRAM_HEADER_SIZE},
        {5, program.program_header_count}, {6, ACE6_ELF_PAGE_SIZE}, {7, linker_bias},
        {9, program_bias + program.entry}, {11, 1000}, {12, 1000}, {13, 1000}, {14, 1000},
        {23, 0}, {25, stack_base + argv0 - sizeof(random)}, {31, stack_base + argv0},
    };
    for (size_t index = 0; index < sizeof(expected) / sizeof(expected[0]); index++) {
        assert(cursor + 16 <= stack + sizeof(stack));
        uint64_t key = read64(cursor);
        uint64_t value = read64(cursor + 8);
        for (size_t item = 0; item < sizeof(expected) / sizeof(expected[0]); item++) {
            if (expected[item].key == key) {
                assert(value == expected[item].value && (observed & (1u << item)) == 0);
                observed |= 1u << item;
            }
        }
        cursor += 16;
    }
    assert(observed == (1u << (sizeof(expected) / sizeof(expected[0]))) - 1);
    assert(read64(cursor) == 0 && read64(cursor + 8) == 0);
    assert(argv0 >= sizeof(random) && memcmp(stack + argv0 - sizeof(random), random, sizeof(random)) == 0);
    printf("UFCS ELF layout: %zu program segments, %zu linker segments, Linux ARM64 stack passed\n",
           program.segment_count, linker.segment_count);
}
