#ifndef ACE6_UFCS_LINUX_EXEC_H
#define ACE6_UFCS_LINUX_EXEC_H

#include "elf-image.h"
#include "../../hackios-xnu-kernel/xnu26/files/bsd/sys/ace6_ufcs_provider.h"

#include <unicorn/unicorn.h>

#define ACE6_GUEST_BASE UINT64_C(0x10000000)
#define ACE6_GUEST_LIMIT UINT64_C(0x20000000)
#define ACE6_GUEST_MAP_START UINT64_C(0x13000000)
#define ACE6_GUEST_PAGES ((ACE6_GUEST_LIMIT - ACE6_GUEST_BASE) / ACE6_ELF_PAGE_SIZE)
#define ACE6_GUEST_FDS 32
#define ACE6_GUEST_PATH 256

/* Linux ARM64 returns negative Linux errno values in x0. */
enum ace6_linux_errno {
    ACE6_EPERM = 1, ACE6_ENOENT = 2, ACE6_EINTR = 4, ACE6_EIO = 5,
    ACE6_ENXIO = 6, ACE6_EBADF = 9, ACE6_EAGAIN = 11, ACE6_ENOMEM = 12, ACE6_EACCES = 13,
    ACE6_EFAULT = 14, ACE6_ENOTDIR = 20, ACE6_EINVAL = 22, ACE6_EMFILE = 24,
    ACE6_ENOTTY = 25, ACE6_ENAMETOOLONG = 36, ACE6_ENOSYS = 38, ACE6_EOVERFLOW = 75,
    ACE6_ECANCELED = 125,
};

struct ace6_guest_fd {
    int host;
    char path[ACE6_GUEST_PATH];
    bool fixture;
    bool consumed;
    bool provider;
};

struct ace6_guest_thread {
    uc_context *context;
    uint64_t mask;
    uint64_t altstack[3];
    uint64_t clear_tid;
    uint64_t futex;
    uint64_t wake_at;
    bool finished;
};

struct ace6_guest {
    uc_engine *cpu;
    unsigned char *memory;
    uint8_t pages[ACE6_GUEST_PAGES];
    int root;
    int provider_fd;
    struct ace6_ufcs_provider_command provider_command;
    struct ace6_guest_fd files[ACE6_GUEST_FDS];
    struct ace6_guest_thread threads[2];
    uint64_t signals[65][4];
    uint64_t syscall[7];
    uint64_t deadline;
    uint64_t tagged_addr;
    uint64_t dumpable;
    unsigned active;
    unsigned probes;
    unsigned calls;
    unsigned exit_status;
    bool exit_fixture;
    bool bridge;
    bool provider_submitted;
    bool trace;
    bool exit_read;
    bool group_exited;
    bool trap;
};

int ace6_guest_errno(int host_error);
bool ace6_guest_read(struct ace6_guest *guest, uint64_t address, void *buffer, size_t size);
bool ace6_guest_write(struct ace6_guest *guest, uint64_t address, const void *buffer, size_t size);
bool ace6_guest_put_image(struct ace6_guest *guest, const void *bytes, size_t size,
                          bool main_program, uint64_t bias, struct ace6_elf_image *image);
bool ace6_guest_map(struct ace6_guest *guest, uint64_t address, size_t size, unsigned permissions);
int64_t ace6_guest_memory_call(struct ace6_guest *guest, unsigned number, const uint64_t args[6]);
int ace6_guest_open_readonly(int root, const char *path, char canonical[ACE6_GUEST_PATH]);
int64_t ace6_guest_file_call(struct ace6_guest *guest, unsigned number, const uint64_t args[6]);
int64_t ace6_guest_thread_call(struct ace6_guest *guest, unsigned number, const uint64_t args[6]);
uint64_t ace6_monotonic_ns(void);

#endif
