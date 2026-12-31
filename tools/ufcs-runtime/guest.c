/* One-shot headless Linux guest for UFCS runtime qualification. */
#define _POSIX_C_SOURCE 200809L

#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifndef ACE6_GUEST_TIMEOUT
#define ACE6_GUEST_TIMEOUT 180
#endif

static int
run_guest(char *library, char *directory)
{
    char kernel[PATH_MAX], initrd[PATH_MAX];
    int kernel_length = snprintf(kernel, sizeof(kernel), "%s/vmlinuz-virt", directory);
    int initrd_length = snprintf(initrd, sizeof(initrd), "%s/initramfs.cpio.gz", directory);
    if (kernel_length < 0 || (size_t)kernel_length >= sizeof(kernel) ||
        initrd_length < 0 || (size_t)initrd_length >= sizeof(initrd)) {
        fputs("ace6-ufcs-runtime: guest path too long\n", stderr);
        return EXIT_FAILURE;
    }
    if (access(kernel, R_OK) || access(initrd, R_OK)) {
        perror("ace6-ufcs-runtime: guest image");
        return EXIT_FAILURE;
    }

    void *handle = dlopen(library, RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        fprintf(stderr, "ace6-ufcs-runtime: loader error: %s\n", dlerror());
        return EXIT_FAILURE;
    }

    /* utmapp/qemu v10.0.12-utm: qemu_init returns with both locks held.
     * Keep init, the main loop and cleanup on the same thread. */
    void (*initialize)(int, char **) = dlsym(handle, "qemu_init");
    int (*main_loop)(void) = dlsym(handle, "qemu_main_loop");
    void (*cleanup)(int) = dlsym(handle, "qemu_cleanup");
    void (*unlock_bql)(void) = dlsym(handle, "bql_unlock");
    void (*unlock_replay)(void) = dlsym(handle, "replay_mutex_unlock");
    if (!initialize || !main_loop || !cleanup || !unlock_bql || !unlock_replay) {
        fputs("ace6-ufcs-runtime: incompatible QEMU entry points\n", stderr);
        return EXIT_FAILURE;
    }

    char *arguments[] = {
        "ace6-ufcs-guest", "-M", "virt", "-cpu", "cortex-a76",
        "-m", "256", "-smp", "1", "-accel", "tcg,thread=single",
        "-nodefaults", "-no-user-config", "-display", "none", "-monitor", "none",
        "-serial", "stdio", "-nic", "none", "-no-reboot", "-L", directory,
        "-kernel", kernel, "-initrd", initrd,
        "-append", "console=ttyAMA0 rdinit=/init quiet loglevel=3", NULL
    };
    int count = sizeof(arguments) / sizeof(arguments[0]) - 1;
    fprintf(stderr, "ace6-ufcs-runtime: core loaded uid=%lu\n", (unsigned long)getuid());
    initialize(count, arguments);
    int status = main_loop();
    cleanup(status);
    unlock_bql();
    unlock_replay();
    /* QEMU owns process-wide state and background threads until process exit. */
    fprintf(stderr, "ace6-ufcs-runtime: QEMU cleanup status=%d\n", status);
    return status;
}

static volatile sig_atomic_t stopping;

static void
request_stop(int signal_number)
{
    stopping = signal_number;
}

static int
wait_for_guest(pid_t child, time_t deadline)
{
    int status;
    for (;;) {
        pid_t result = waitpid(child, &status, WNOHANG);
        if (result == child) {
            if (WIFEXITED(status)) {
                fprintf(stderr, "ace6-ufcs-runtime: child exit=%d\n", WEXITSTATUS(status));
                return WEXITSTATUS(status);
            }
            fprintf(stderr, "ace6-ufcs-runtime: child signal=%d\n", WTERMSIG(status));
            return EXIT_FAILURE;
        }
        if (result < 0 && errno != EINTR) {
            perror("ace6-ufcs-runtime: waitpid");
            return EXIT_FAILURE;
        }
        struct timespec now;
        if (stopping || clock_gettime(CLOCK_MONOTONIC, &now) || now.tv_sec >= deadline) {
            fputs("ace6-ufcs-runtime: guest cancelled or timed out\n", stderr);
            kill(child, SIGKILL);
            while (waitpid(child, &status, 0) < 0 && errno == EINTR) {
            }
            return EXIT_FAILURE;
        }
        const struct timespec interval = { .tv_nsec = 100000000 };
        nanosleep(&interval, NULL);
    }
}

int
main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "--worker")) {
        return run_guest(argv[2], argv[3]);
    }
    if (argc != 3) {
        fputs("usage: ace6-ufcs-runtime CORE GUEST_DIRECTORY\n", stderr);
        return EXIT_FAILURE;
    }

    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now)) {
        perror("ace6-ufcs-runtime: clock_gettime");
        return EXIT_FAILURE;
    }
    struct sigaction action = { .sa_handler = request_stop };
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) || sigaction(SIGINT, &action, NULL)) {
        perror("ace6-ufcs-runtime: sigaction");
        return EXIT_FAILURE;
    }

    /* Keep QEMU process state separate so the supervisor can reap a hang. */
    char *arguments[] = { argv[0], "--worker", argv[1], argv[2], NULL };
    char *environment[] = { "PATH=/usr/bin:/bin", "HOME=/var/empty", NULL };
    pid_t child;
    int result = posix_spawn(&child, argv[0], NULL, NULL, arguments, environment);
    if (result) {
        fprintf(stderr, "ace6-ufcs-runtime: spawn error: %s\n", strerror(result));
        return EXIT_FAILURE;
    }
    return wait_for_guest(child, now.tv_sec + ACE6_GUEST_TIMEOUT);
}
