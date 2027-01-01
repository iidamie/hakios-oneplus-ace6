#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "linux-exec.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

uint64_t ace6_monotonic_ns(void)
{
    struct timespec now;
    return clock_gettime(CLOCK_MONOTONIC, &now) == 0 ?
        (uint64_t)now.tv_sec * 1000000000 + (uint64_t)now.tv_nsec : 0;
}

static uint32_t tid(unsigned index)
{
    return 1000 + index;
}

static int64_t clone_thread(struct ace6_guest *guest, const uint64_t args[6])
{
    // CLONE_VM|FS|FILES|SIGHAND|THREAD|SYSVSEM|SETTLS|PARENT_SETTID|CHILD_CLEARTID.
    if (args[0] != 0x3d0f00 || !args[1] || guest->active != 0 || guest->threads[1].context) {
        return -ACE6_EINVAL;
    }
    uc_context *child = NULL;
    if (uc_context_alloc(guest->cpu, &child) != UC_ERR_OK) {
        return -ACE6_ENOMEM;
    }
    uint64_t zero = 0;
    if (uc_context_save(guest->cpu, child) != UC_ERR_OK ||
        uc_context_reg_write(child, UC_ARM64_REG_X0, &zero) != UC_ERR_OK ||
        uc_context_reg_write(child, UC_ARM64_REG_SP, &args[1]) != UC_ERR_OK ||
        uc_context_reg_write(child, UC_ARM64_REG_TPIDR_EL0, &args[3]) != UC_ERR_OK) {
        uc_context_free(child);
        guest->trap = true;
        return -ACE6_EIO;
    }
    uint32_t child_id = tid(1);
    if (!ace6_guest_write(guest, args[2], &child_id, sizeof(child_id))) {
        uc_context_free(child);
        return -ACE6_EFAULT;
    }
    guest->threads[1] = (struct ace6_guest_thread){.context = child, .mask = guest->threads[0].mask,
        .clear_tid = args[4], .altstack = {0, 2, 0}};
    return child_id;
}

static int64_t wake(struct ace6_guest *guest, uint64_t address, uint64_t count)
{
    int64_t woken = 0;
    for (size_t index = 0; index < 2 && count; index++) {
        if (guest->threads[index].futex == address) {
            guest->threads[index].futex = 0;
            woken++;
            count--;
        }
    }
    return woken;
}

static int64_t futex_call(struct ace6_guest *guest, const uint64_t args[6])
{
    uint32_t value;
    if (!args[0] || (args[0] & 3)) {
        return -ACE6_EINVAL;
    }
    if (!ace6_guest_read(guest, args[0], &value, sizeof(value))) {
        return -ACE6_EFAULT;
    }
    uint32_t function = (uint32_t)args[1] & ~128u;
    if (function == 1) {
        return wake(guest, args[0], args[2]);
    }
    if ((function != 0 && function != 9) || args[3] || (function == 9 && !args[5])) {
        return -ACE6_ENOSYS;
    }
    if (value != (uint32_t)args[2]) {
        return -ACE6_EAGAIN;
    }
    guest->threads[guest->active].futex = args[0];
    return 0;
}

static int64_t thread_exit(struct ace6_guest *guest)
{
    struct ace6_guest_thread *thread = &guest->threads[guest->active];
    if (thread->clear_tid) {
        const uint32_t zero = 0;
        if (ace6_guest_write(guest, thread->clear_tid, &zero, sizeof(zero))) {
            wake(guest, thread->clear_tid, 1);
        }
    }
    thread->finished = true;
    return 0;
}

static int64_t signals(struct ace6_guest *guest, unsigned number, const uint64_t args[6])
{
    struct ace6_guest_thread *thread = &guest->threads[guest->active];
    if (number == 132) {
        uint64_t replacement[3];
        if ((args[0] && !ace6_guest_read(guest, args[0], replacement, sizeof(replacement))) ||
            (args[1] && !ace6_guest_write(guest, args[1], thread->altstack, sizeof(thread->altstack)))) {
            return -ACE6_EFAULT;
        }
        if (args[0]) {
            memcpy(thread->altstack, replacement, sizeof(replacement));
        }
        return 0;
    }
    if (number == 134) {
        if (args[3] != 8 || !args[0] || args[0] >= 65 || args[0] == 9 || args[0] == 19) {
            return -ACE6_EINVAL;
        }
        uint64_t replacement[4];
        if ((args[1] && !ace6_guest_read(guest, args[1], replacement, sizeof(replacement))) ||
            (args[2] && !ace6_guest_write(guest, args[2], guest->signals[args[0]], sizeof(replacement)))) {
            return -ACE6_EFAULT;
        }
        if (args[1]) {
            memcpy(guest->signals[args[0]], replacement, sizeof(replacement));
        }
        return 0;
    }
    if (args[3] != 8 || (args[1] && args[0] > 2)) {
        return -ACE6_EINVAL;
    }
    uint64_t mask;
    if ((args[1] && !ace6_guest_read(guest, args[1], &mask, sizeof(mask))) ||
        (args[2] && !ace6_guest_write(guest, args[2], &thread->mask, sizeof(thread->mask)))) {
        return -ACE6_EFAULT;
    }
    if (args[1]) {
        thread->mask = args[0] == 0 ? thread->mask | mask : (args[0] == 1 ? thread->mask & ~mask : mask);
        thread->mask &= ~((UINT64_C(1) << 8) | (UINT64_C(1) << 18));
    }
    return 0;
}

static int64_t clock_call(struct ace6_guest *guest, unsigned number, const uint64_t args[6])
{
    if (number == 101) {
        int64_t delay[2];
        if (!ace6_guest_read(guest, args[0], delay, sizeof(delay))) {
            return -ACE6_EFAULT;
        }
        if (delay[0] < 0 || delay[0] > 60 || delay[1] < 0 || delay[1] >= 1000000000) {
            return -ACE6_EINVAL;
        }
        guest->threads[guest->active].wake_at = ace6_monotonic_ns() + (uint64_t)delay[0] * 1000000000 +
            (uint64_t)delay[1];
        return 0;
    }
    if (number == 169) {
        struct timeval now;
        if (gettimeofday(&now, NULL)) {
            return -ace6_guest_errno(errno);
        }
        int64_t wire[] = {now.tv_sec, now.tv_usec};
        return ace6_guest_write(guest, args[0], wire, sizeof(wire)) ? 0 : -ACE6_EFAULT;
    }
    clockid_t clock;
    switch (args[0]) {
    case 0: case 5: clock = CLOCK_REALTIME; break;
    case 1: case 4: case 6: case 7: clock = CLOCK_MONOTONIC; break;
    default: return -ACE6_EINVAL;
    }
    struct timespec now;
    if (clock_gettime(clock, &now)) {
        return -ace6_guest_errno(errno);
    }
    int64_t wire[] = {now.tv_sec, now.tv_nsec};
    return ace6_guest_write(guest, args[1], wire, sizeof(wire)) ? 0 : -ACE6_EFAULT;
}

int64_t ace6_guest_thread_call(struct ace6_guest *guest, unsigned number, const uint64_t args[6])
{
    switch (number) {
    case 93:
        return thread_exit(guest);
    case 94:
        guest->group_exited = true;
        guest->exit_status = args[0] & 255;
        return 0;
    case 96:
        guest->threads[guest->active].clear_tid = args[0];
        return tid(guest->active);
    case 98: return futex_call(guest, args);
    case 101: case 113: case 169: return clock_call(guest, number, args);
    case 120: return args[0] == 0 ? 0 : -ACE6_ENOSYS;
    case 132: case 134: case 135: return signals(guest, number, args);
    case 167:
        switch (args[0]) {
        case 3: return (int64_t)guest->dumpable;
        case 4:
            if (args[1] > 1) {
                return -ACE6_EINVAL;
            }
            guest->dumpable = args[1];
            return 0;
        case 55:
            if (args[1] > 1) {
                return -ACE6_EINVAL;
            }
            guest->tagged_addr = args[1];
            return 0;
        case 56: return (int64_t)guest->tagged_addr;
        default: return -ACE6_EINVAL;
        }
    case 172: return tid(0);
    case 174: case 175: case 176: case 177: return 1000;
    case 178: return tid(guest->active);
    case 220: return clone_thread(guest, args);
    case 278: {
        unsigned char bytes[256];
        if (args[2] & ~UINT64_C(1)) {
            return -ACE6_EINVAL;
        }
        size_t count = args[1] < sizeof(bytes) ? (size_t)args[1] : sizeof(bytes);
        arc4random_buf(bytes, count);
        return ace6_guest_write(guest, args[0], bytes, count) ? (int64_t)count : -ACE6_EFAULT;
    }
    default: return -ACE6_ENOSYS;
    }
}
