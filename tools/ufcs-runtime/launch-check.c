/* Native supervisor for the one-shot Android ELF EXIT qualification. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("ACE6_UFCS_JOB_ENTER pid=%ld parent=%ld uid=%ld\n",
        (long)getpid(), (long)getppid(), (long)getuid());
    if (argc != 3 || argv[1][0] != '/' || argv[2][0] != '/') {
        fprintf(stderr, "ACE6_UFCS_JOB_USAGE_ERROR\n");
        return 2;
    }

    /* Run the approved qualification command with no inherited overrides. */
    char *child_args[] = {argv[1], argv[2], "qualify", NULL};
    char *child_environment[] = {NULL};
    pid_t child;
    int error = posix_spawn(&child, argv[1], NULL, NULL, child_args, child_environment);
    if (error != 0) {
        printf("ACE6_UFCS_JOB_SPAWN_ERROR errno=%d %s\n", error, strerror(error));
        return 1;
    }
    printf("ACE6_UFCS_JOB_SPAWNED pid=%ld\n", (long)child);

    int status;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    if (waited != child) {
        error = errno;
        printf("ACE6_UFCS_JOB_WAIT_ERROR errno=%d %s\n", error, strerror(error));
        return 1;
    }
    if (WIFEXITED(status)) {
        printf("ACE6_UFCS_JOB_CHILD_EXIT=%d\n", WEXITSTATUS(status));
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        int signal_number = WTERMSIG(status);
        printf("ACE6_UFCS_JOB_CHILD_SIGNAL=%d\n", signal_number);
        return 128 + signal_number;
    }
    printf("ACE6_UFCS_JOB_WAIT_STATUS=%d\n", status);
    return 1;
}
