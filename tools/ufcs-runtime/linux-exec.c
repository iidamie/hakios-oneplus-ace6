#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "elf-start.h"
#include "linux-exec.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static int64_t dispatch(struct ace6_guest *guest);

struct phase_stamp {
    uint64_t wall_ns;
    int64_t cpu_us;
};

struct run_timing {
    uint64_t sleep_requested_ns;
    uint64_t sleep_elapsed_ns;
    uint64_t engine_ns;
    uint64_t first_slice_ns;
    uint64_t longest_slice_ns;
    unsigned slices;
    unsigned sleeps;
};

static struct phase_stamp phase_now(void)
{
    struct phase_stamp stamp = {.wall_ns = ace6_monotonic_ns(), .cpu_us = -1};
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        stamp.cpu_us = ((int64_t)usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000000 +
            usage.ru_utime.tv_usec + usage.ru_stime.tv_usec;
    }
    return stamp;
}

static struct phase_stamp report_phase(const char *pass, const char *phase,
                                       struct phase_stamp start, int status)
{
    struct phase_stamp end = phase_now();
    int64_t wall_us = start.wall_ns && end.wall_ns >= start.wall_ns ?
        (int64_t)((end.wall_ns - start.wall_ns) / 1000) : -1;
    int64_t cpu_us = start.cpu_us >= 0 && end.cpu_us >= start.cpu_us ? end.cpu_us - start.cpu_us : -1;
    printf("ACE6_UFCS_ELF_PHASE pass=%s phase=%s status=%d start_us=%" PRIu64
           " wall_us=%" PRId64 " cpu_us=%" PRId64 "\n", pass, phase, status,
           start.wall_ns / 1000, wall_us, cpu_us);
    return end;
}

static void supervisor_trap(uc_engine *cpu, uint32_t interrupt, void *opaque)
{
    struct ace6_guest *guest = opaque;
    uint64_t pc = 0;
    uint32_t opcode = 0;
    if (interrupt != 2 || uc_reg_read(cpu, UC_ARM64_REG_PC, &pc) != UC_ERR_OK || pc < 4 ||
        uc_mem_read(cpu, pc - 4, &opcode, sizeof(opcode)) != UC_ERR_OK || opcode != 0xd4000001) {
        fprintf(stderr, "ace6-ufcs-elf: exception=%u pc=%#" PRIx64 "\n", interrupt, pc);
        guest->trap = true;
        uc_emu_stop(cpu);
        return;
    }
    static int registers[] = {UC_ARM64_REG_X0, UC_ARM64_REG_X1, UC_ARM64_REG_X2,
        UC_ARM64_REG_X3, UC_ARM64_REG_X4, UC_ARM64_REG_X5, UC_ARM64_REG_X8};
    void *values[7];
    for (size_t index = 0; index < 7; index++) {
        values[index] = &guest->syscall[index];
    }
    if (uc_reg_read_batch(cpu, registers, values, 7) != UC_ERR_OK) {
        guest->trap = true;
        uc_emu_stop(cpu);
        return;
    }
    guest->calls++;
    int64_t result = dispatch(guest);
    if (!guest->bridge && (guest->trace || result == -ACE6_ENOSYS)) {
        fprintf(stderr, "ace6-ufcs-elf: tid=%u syscall=%" PRIu64 " (%#" PRIx64 ", %#" PRIx64
                ", %#" PRIx64 ") -> %" PRId64 "\n", guest->active, guest->syscall[6],
                guest->syscall[0], guest->syscall[1], guest->syscall[2], result);
    }
    if (uc_reg_write(cpu, UC_ARM64_REG_X0, &result) != UC_ERR_OK) {
        guest->trap = true;
    }
    const struct ace6_guest_thread *thread = &guest->threads[guest->active];
    if (thread->wake_at || thread->futex || thread->finished || guest->group_exited || guest->trap ||
        (!guest->bridge && !guest->exit_fixture && guest->probes >= 2) || guest->calls >= 40000 ||
        ace6_monotonic_ns() >= guest->deadline) {
        uc_emu_stop(cpu);
    }
}

static bool memory_fault(uc_engine *cpu, uc_mem_type kind, uint64_t address, int size, int64_t value, void *opaque)
{
    (void)cpu;
    (void)value;
    (void)opaque;
    fprintf(stderr, "ace6-ufcs-elf: memory fault %u address=%#" PRIx64 " size=%d\n", kind, address, size);
    return false;
}

static int64_t dispatch(struct ace6_guest *guest)
{
    if (guest->syscall[6] > UINT32_MAX) {
        return -ACE6_ENOSYS;
    }
    unsigned number = (unsigned)guest->syscall[6];
    switch (number) {
    case 25: case 29: case 44: case 48: case 56: case 57: case 63: case 64: case 66: case 67: case 78: case 79: case 80:
        return ace6_guest_file_call(guest, number, guest->syscall);
    case 215: case 222: case 226: case 233:
        return ace6_guest_memory_call(guest, number, guest->syscall);
    default:
        return ace6_guest_thread_call(guest, number, guest->syscall);
    }
}

static bool load_image(struct ace6_guest *guest, const char *path, bool main_program,
                       uint64_t bias, struct ace6_elf_image *image)
{
    char canonical[ACE6_GUEST_PATH];
    int fd = ace6_guest_open_readonly(guest->root, path, canonical);
    if (fd < 0) {
        fprintf(stderr, "ace6-ufcs-elf: open %s: %d\n", path, fd);
        return false;
    }
    struct stat status;
    unsigned char *data = NULL;
    bool result = false;
    if (!fstat(fd, &status) && status.st_size > 0 && status.st_size <= 8 * 1024 * 1024) {
        size_t size = (size_t)status.st_size;
        data = malloc(size);
        if (data && pread(fd, data, size, 0) == (ssize_t)size) {
            result = ace6_guest_put_image(guest, data, size, main_program, bias, image);
        }
    }
    free(data);
    close(fd);
    return result;
}

static bool boot_elf(struct ace6_guest *guest)
{
    const uint64_t program_bias = 0x10100000;
    const uint64_t linker_bias = 0x11000000;
    const uint64_t stack_base = 0x12000000;
    struct ace6_elf_image program;
    struct ace6_elf_image linker;
    struct ace6_elf_start start;
    unsigned char stack[ACE6_ELF_PAGE_SIZE];
    unsigned char random[16];
    arc4random_buf(random, sizeof(random));
    return load_image(guest, "/odm/bin/hw/ufcsd", true, program_bias, &program) &&
        load_image(guest, "/system/bin/linker64", false, linker_bias, &linker) &&
        ace6_guest_map(guest, stack_base, 0x100000, UC_PROT_READ | UC_PROT_WRITE) &&
        ace6_elf_initial_stack(&program, program_bias, &linker, linker_bias, stack, sizeof(stack),
                               stack_base + 0x100000 - sizeof(stack), random, &start) &&
        ace6_guest_write(guest, stack_base + 0x100000 - sizeof(stack), stack, sizeof(stack)) &&
        uc_reg_write(guest->cpu, UC_ARM64_REG_SP, &start.sp) == UC_ERR_OK &&
        uc_reg_write(guest->cpu, UC_ARM64_REG_PC, &start.pc) == UC_ERR_OK;
}

static bool configure_cpu(uc_engine *cpu)
{
    // Match Linux ARM64 user addresses: TBI0 applies to data, TBID0 excludes fetch.
    uc_arm64_cp_reg tcr_el1 = {.crn = 2, .crm = 0, .op0 = 3, .op1 = 0, .op2 = 2};
    if (uc_ctl_set_tcg_buffer_size(cpu, 8u * 1024 * 1024) != UC_ERR_OK ||
        uc_ctl_set_cpu_model(cpu, UC_CPU_ARM64_MAX) != UC_ERR_OK ||
        uc_reg_read(cpu, UC_ARM64_REG_CP_REG, &tcr_el1) != UC_ERR_OK) {
        return false;
    }
    tcr_el1.val |= (UINT64_C(1) << 37) | (UINT64_C(1) << 51);
    uint64_t fp_access = UINT64_C(3) << 20;
    uint32_t el0 = 0;
    return uc_reg_write(cpu, UC_ARM64_REG_CP_REG, &tcr_el1) == UC_ERR_OK &&
        uc_reg_write(cpu, UC_ARM64_REG_CPACR_EL1, &fp_access) == UC_ERR_OK &&
        uc_reg_write(cpu, UC_ARM64_REG_PSTATE, &el0) == UC_ERR_OK;
}

static int choose_thread(struct ace6_guest *guest, struct run_timing *timing)
{
    uint64_t now = ace6_monotonic_ns();
    uint64_t wake = guest->deadline;
    bool sleeping = false;
    for (unsigned index = 0; index < 2; index++) {
        unsigned choice = (guest->active + index) % 2;
        struct ace6_guest_thread *thread = &guest->threads[choice];
        if (!thread->context || thread->finished || thread->futex) {
            continue;
        }
        if (thread->wake_at > now) {
            if (thread->wake_at < wake) {
                wake = thread->wake_at;
            }
            sleeping = true;
        } else {
            thread->wake_at = 0;
            return (int)choice;
        }
    }
    if (!sleeping || now >= wake) {
        return -1;
    }
    uint64_t wait = wake - now;
    struct timespec delay = {(time_t)(wait / 1000000000), (long)(wait % 1000000000)};
    nanosleep(&delay, NULL);
    if (timing) {
        uint64_t resumed = ace6_monotonic_ns();
        timing->sleeps++;
        timing->sleep_requested_ns += wait;
        if (resumed >= now) {
            timing->sleep_elapsed_ns += resumed - now;
        }
    }
    return -2;
}

static int run(struct ace6_guest *guest, struct run_timing *timing)
{
    if (uc_context_alloc(guest->cpu, &guest->threads[0].context) != UC_ERR_OK ||
        uc_context_save(guest->cpu, guest->threads[0].context) != UC_ERR_OK) {
        return 1;
    }
    guest->threads[0].altstack[1] = 2;
    guest->deadline = ace6_monotonic_ns() + UINT64_C(20000000000);
    while (!guest->group_exited && !guest->trap && ace6_monotonic_ns() < guest->deadline && guest->calls < 40000) {
        int selected = choose_thread(guest, timing);
        if (selected == -2) {
            continue;
        }
        if (selected < 0) {
            fprintf(stderr, "ace6-ufcs-elf: no runnable thread\n");
            return 1;
        }
        if ((unsigned)selected != guest->active) {
            if (uc_context_restore(guest->cpu, guest->threads[selected].context) != UC_ERR_OK) {
                return 1;
            }
            guest->active = (unsigned)selected;
        }
        uint64_t pc;
        if (uc_reg_read(guest->cpu, UC_ARM64_REG_PC, &pc) != UC_ERR_OK) {
            return 1;
        }
        uint64_t slice_start = timing ? ace6_monotonic_ns() : 0;
        uc_err error = uc_emu_start(guest->cpu, pc, ACE6_GUEST_LIMIT, 10000000, 0);
        if (timing) {
            uint64_t slice_end = ace6_monotonic_ns();
            uint64_t elapsed = slice_start && slice_end >= slice_start ? slice_end - slice_start : 0;
            timing->engine_ns += elapsed;
            if (timing->slices++ == 0) {
                timing->first_slice_ns = elapsed;
            }
            if (elapsed > timing->longest_slice_ns) {
                timing->longest_slice_ns = elapsed;
            }
        }
        struct ace6_guest_thread *thread = &guest->threads[guest->active];
        if (error != UC_ERR_OK || guest->trap || uc_context_save(guest->cpu, thread->context) != UC_ERR_OK) {
            uc_reg_read(guest->cpu, UC_ARM64_REG_PC, &pc);
            fprintf(stderr, "ace6-ufcs-elf: execution stopped at %#" PRIx64 ": %s\n", pc, uc_strerror(error));
            return 1;
        }
        if (!guest->bridge && !guest->exit_fixture && guest->probes >= 2) {
            printf("ACE6_UFCS_ELF_MISSING_ENDPOINT_RETRIED calls=%u\n", guest->calls);
            return 0;
        }
    }
    if (guest->group_exited && guest->exit_read && guest->exit_status == 0) {
        if (guest->bridge && !guest->provider_submitted) {
            puts("ACE6_UFCS_PROVIDER_CANCELLED_AND_EXITED");
            return 1;
        }
        printf("%s calls=%u\n", guest->bridge ? "ACE6_UFCS_PROVIDER_DELIVERED_AND_EXITED" :
               "ACE6_UFCS_ELF_EXIT_ONLY_PASS", guest->calls);
        return 0;
    }
    fprintf(stderr, "ace6-ufcs-elf: guest exit incomplete probes=%u status=%u calls=%u\n",
            guest->probes, guest->exit_status, guest->calls);
    return 1;
}

static int execute(const char *root, bool exit_fixture, bool report_timing, struct ace6_guest *guest)
{
    const char *pass = exit_fixture ? "exit" : "missing";
    struct run_timing timing = {0};
    struct phase_stamp phase = report_timing ? phase_now() : (struct phase_stamp){0};
    guest->root = open(root, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    const size_t arena_size = ACE6_GUEST_LIMIT - ACE6_GUEST_BASE;
    guest->memory = mmap(NULL, arena_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    guest->exit_fixture = exit_fixture;
    guest->trace = !guest->bridge && getenv("ACE6_UFCS_TRACE") != NULL;
    guest->dumpable = 1;
    for (size_t index = 0; index < ACE6_GUEST_FDS; index++) {
        guest->files[index].host = index >= 3 ? -1 : guest->bridge ?
            open("/dev/null", O_RDWR | O_CLOEXEC) : dup((int)index);
    }
    int result = 1;
    uc_hook trap;
    uc_hook fault;
    union {
        uc_cb_hookintr_t typed;
        void *opaque;
    } callback = {.typed = supervisor_trap};
    union {
        uc_cb_eventmem_t typed;
        void *opaque;
    } bad_access = {.typed = memory_fault};
    bool configured = guest->root >= 0 && guest->memory != MAP_FAILED &&
        uc_open(UC_ARCH_ARM64, UC_MODE_ARM, &guest->cpu) == UC_ERR_OK &&
        configure_cpu(guest->cpu) &&
        uc_hook_add(guest->cpu, &trap, UC_HOOK_INTR, callback.opaque, guest, 1, 0) == UC_ERR_OK &&
        uc_hook_add(guest->cpu, &fault, UC_HOOK_MEM_INVALID, bad_access.opaque, guest, 1, 0) == UC_ERR_OK;
    if (report_timing) {
        phase = report_phase(pass, "setup", phase, !configured);
    }
    bool loaded = configured && boot_elf(guest);
    if (configured && report_timing) {
        phase = report_phase(pass, "load", phase, !loaded);
    }
    if (loaded) {
        result = run(guest, report_timing ? &timing : NULL);
        if (report_timing) {
            phase = report_phase(pass, "run", phase, result);
            printf("ACE6_UFCS_ELF_RUN_TIMING pass=%s slices=%u engine_us=%" PRIu64
                   " first_slice_us=%" PRIu64 " longest_slice_us=%" PRIu64 " sleeps=%u"
                   " requested_us=%" PRIu64 " slept_us=%" PRIu64 "\n", pass,
                   timing.slices, timing.engine_ns / 1000, timing.first_slice_ns / 1000,
                   timing.longest_slice_ns / 1000, timing.sleeps,
                   timing.sleep_requested_ns / 1000, timing.sleep_elapsed_ns / 1000);
        }
    } else {
        fprintf(stderr, "ace6-ufcs-elf: could not initialize guest\n");
    }
    for (size_t index = 0; index < 2; index++) {
        if (guest->threads[index].context) {
            uc_context_free(guest->threads[index].context);
        }
    }
    if (guest->cpu) {
        uc_close(guest->cpu);
    }
    if (guest->memory != MAP_FAILED) {
        munmap(guest->memory, arena_size);
    }
    if (guest->root >= 0) {
        close(guest->root);
    }
    if (guest->provider_fd >= 0) close(guest->provider_fd);
    for (size_t index = 0; index < ACE6_GUEST_FDS; index++) {
        if (guest->files[index].host >= 0) {
            close(guest->files[index].host);
        }
    }
    if (report_timing) {
        report_phase(pass, "cleanup", phase, result);
    }
    return result;
}

static int qualify(const char *root, bool exit_fixture, bool report_timing)
{
    struct ace6_guest *guest = calloc(1, sizeof(*guest));
    if (!guest) return 1;
    guest->provider_fd = -1;
    int status = execute(root, exit_fixture, report_timing, guest);
    free(guest);
    return status;
}

#if defined(__APPLE__) || defined(ACE6_UFCS_HOST_BRIDGE_TEST)
static int provider_session(const char *root, int fd)
{
    const struct rlimit no_core = {0, 0};
    const struct ace6_ufcs_provider_command request = {.bytes = {1, 0, 0, 0, 4}};
    struct ace6_ufcs_provider_command command;
    if (setrlimit(RLIMIT_CORE, &no_core) || read(fd, &command, sizeof(command)) != sizeof(command) ||
        memcmp(&command, &request, sizeof(command))) {
        close(fd);
        fputs("ACE6_UFCS_PROVIDER_COMMAND_ERROR\n", stderr);
        return 1;
    }
    struct ace6_guest *guest = calloc(1, sizeof(*guest));
    if (!guest) {
        close(fd);
        return 1;
    }
    guest->bridge = true;
    guest->provider_fd = fd;
    guest->provider_command = command;
    int status = execute(root, false, false, guest);
    free(guest);
    return status;
}
#endif

#if defined(__APPLE__)
static int bridge(const char *root)
{
    int fd = -1;
    for (unsigned attempt = 0; attempt < 30; attempt++) {
        fd = open(ACE6_UFCS_PROVIDER_PATH, O_RDWR | O_CLOEXEC | O_NOFOLLOW);
        if (fd >= 0 || (errno != ENOENT && errno != ENXIO && errno != EBUSY)) break;
        sleep(1);
    }
    if (fd < 0) {
        perror("ACE6_UFCS_PROVIDER_OPEN_ERROR");
        return 1;
    }
    struct passwd *mobile = getpwnam("mobile");
    if (!mobile || !mobile->pw_uid || setgroups(0, NULL) || setgid(mobile->pw_gid) || setuid(mobile->pw_uid)) {
        close(fd);
        fputs("ACE6_UFCS_PROVIDER_PRIVILEGE_ERROR\n", stderr);
        return 1;
    }
    puts("ACE6_UFCS_PROVIDER_WAITING");
    return provider_session(root, fd);
}
#endif

int main(int argc, char **argv)
{
#if defined(ACE6_UFCS_HOST_BRIDGE_TEST) && !defined(__APPLE__)
    if (argc == 4 && strcmp(argv[2], "bridge-test") == 0) {
        char *end;
        long fd = strtol(argv[3], &end, 10);
        return !argv[3][0] || *end || fd < 3 || fd > INT32_MAX ? 2 : provider_session(argv[1], (int)fd);
    }
#endif
    if (argc != 3) {
        fprintf(stderr, "usage: %s ANDROID_ROOT missing|exit|qualify|bridge\n", argv[0]);
        return 2;
    }
    if (strcmp(argv[2], "missing") == 0) {
        return qualify(argv[1], false, false);
    }
    if (strcmp(argv[2], "exit") == 0) {
        return qualify(argv[1], true, false);
    }
#if defined(__APPLE__)
    if (strcmp(argv[2], "bridge") == 0) {
        setvbuf(stdout, NULL, _IOLBF, 0);
        return bridge(argv[1]);
    }
#endif
    if (strcmp(argv[2], "qualify") != 0) {
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    puts("ACE6_UFCS_ELF_QUALIFICATION_STARTED");
    int status = qualify(argv[1], false, true);
    if (status == 0) {
        status = qualify(argv[1], true, true);
    }
    printf("ACE6_UFCS_ELF_QUALIFICATION_EXIT=%d\n", status);
    return status;
}
