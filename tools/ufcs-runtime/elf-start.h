#ifndef ACE6_UFCS_ELF_START_H
#define ACE6_UFCS_ELF_START_H

#include "elf-image.h"

struct ace6_elf_start {
    uint64_t pc;
    uint64_t sp;
};

/* Serialize the controlled ufcsd process arguments and Linux ELF auxiliary
 * vector. Both loaded images and the stack must have disjoint guest ranges. */
bool ace6_elf_initial_stack(const struct ace6_elf_image *program, uint64_t program_bias,
                            const struct ace6_elf_image *linker, uint64_t linker_bias,
                            void *stack, size_t stack_size, uint64_t stack_base,
                            const unsigned char random[16], struct ace6_elf_start *start);

#endif
