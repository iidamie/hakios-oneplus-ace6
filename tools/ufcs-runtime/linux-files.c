#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "linux-exec.h"
#include <sys/ioctl.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/uio.h>
#include <unistd.h>

static const char *const readonly_files[] = {
    "/odm/bin/hw/ufcsd",
    "/apex/apex-info-list.xml",
    "/apex/com.android.runtime/bin/linker64",
    "/apex/com.android.runtime/lib64/bionic/libc.so",
    "/apex/com.android.runtime/lib64/bionic/libdl.so",
    "/apex/com.android.runtime/lib64/bionic/libdl_android.so",
    "/apex/com.android.runtime/lib64/bionic/libm.so",
    "/linkerconfig/ld.config.txt",
    "/linkerconfig/apex.libraries.config.txt",
    "/system/lib64/libc++.so",
    "/system/lib64/liblog.so",
    "/system/lib64/libvndksupport.so",
    "/vendor/lib64/libbase.so",
    "/vendor/lib64/libc++.so",
    "/vendor/lib64/libcutils.so",
    "/vendor/lib64/libutils.so",
};

static const char *const aliases[][2] = {
    {"/proc/self/exe", "/odm/bin/hw/ufcsd"},
    {"/system/bin/linker64", "/apex/com.android.runtime/bin/linker64"},
    {"/system/lib64/libc.so", "/apex/com.android.runtime/lib64/bionic/libc.so"},
    {"/system/lib64/libdl.so", "/apex/com.android.runtime/lib64/bionic/libdl.so"},
    {"/system/lib64/libdl_android.so", "/apex/com.android.runtime/lib64/bionic/libdl_android.so"},
    {"/system/lib64/libm.so", "/apex/com.android.runtime/lib64/bionic/libm.so"},
};

int ace6_guest_errno(int host_error)
{
    switch (host_error) {
    case ENOENT: return ACE6_ENOENT;
    case EINTR: return ACE6_EINTR;
    case ENXIO: return ACE6_ENXIO;
    case EBADF: return ACE6_EBADF;
    case EAGAIN: return ACE6_EAGAIN;
    case ENOMEM: return ACE6_ENOMEM;
    case EACCES: return ACE6_EACCES;
    case EPERM: return ACE6_EPERM;
    case ENOTDIR: return ACE6_ENOTDIR;
    case EINVAL: return ACE6_EINVAL;
    case EMFILE: return ACE6_EMFILE;
    case ENOTTY: return ACE6_ENOTTY;
    case ENAMETOOLONG: return ACE6_ENAMETOOLONG;
    case EOVERFLOW: return ACE6_EOVERFLOW;
    case ECANCELED: return ACE6_ECANCELED;
    default: return ACE6_EIO;
    }
}

static const char *resolve_alias(const char *path)
{
    for (size_t index = 0; index < sizeof(aliases) / sizeof(aliases[0]); index++) {
        if (strcmp(path, aliases[index][0]) == 0) {
            return aliases[index][1];
        }
    }
    return path;
}

static bool allowed(const char *path, bool *directory)
{
    size_t length = strlen(path);
    for (size_t index = 0; index < sizeof(readonly_files) / sizeof(readonly_files[0]); index++) {
        const char *candidate = readonly_files[index];
        if (strncmp(path, candidate, length) == 0 && (!candidate[length] || candidate[length] == '/')) {
            *directory = candidate[length] == '/';
            return true;
        }
    }
    if (strcmp(path, "/system/bin") == 0) {
        *directory = true;
        return true;
    }
    return false;
}

int ace6_guest_open_readonly(int root, const char *path, char canonical[ACE6_GUEST_PATH])
{
    const char *resolved = resolve_alias(path);
    bool directory;
    if (*resolved != '/' || !allowed(resolved, &directory)) {
        return -ACE6_ENOENT;
    }
    char components[ACE6_GUEST_PATH];
    strcpy(components, resolved + 1);
    char *state;
    char *component = strtok_r(components, "/", &state);
    int current = root;
    while (component) {
        char *next = strtok_r(NULL, "/", &state);
        int flags = O_RDONLY | O_CLOEXEC | O_NOFOLLOW | (next || directory ? O_DIRECTORY : O_NONBLOCK);
        int opened = openat(current, component, flags);
        int failure = errno;
        if (current != root) {
            close(current);
        }
        if (opened < 0) {
            return -ace6_guest_errno(failure);
        }
        current = opened;
        component = next;
    }
    struct stat status;
    if (fstat(current, &status) != 0 || (directory ? !S_ISDIR(status.st_mode) : !S_ISREG(status.st_mode))) {
        close(current);
        return -ACE6_EACCES;
    }
    strcpy(canonical, resolved);
    return current;
}

static int read_path(struct ace6_guest *guest, uint64_t address, char path[ACE6_GUEST_PATH])
{
    for (size_t index = 0; index < ACE6_GUEST_PATH; index++) {
        if (!ace6_guest_read(guest, address + index, path + index, 1)) {
            return -ACE6_EFAULT;
        }
        if (!path[index]) {
            return 0;
        }
    }
    return -ACE6_ENAMETOOLONG;
}

static bool descriptor_active(const struct ace6_guest_fd *file)
{
    return file->host >= 0 || file->fixture || file->provider;
}

static int64_t open_guest(struct ace6_guest *guest, const char *path, uint64_t flags)
{
    enum { LINUX_O_LARGEFILE = 0x8000, LINUX_O_CLOEXEC = 0x80000, LINUX_O_PATH = 0x200000 };
    size_t descriptor = 3;
    while (descriptor < ACE6_GUEST_FDS && descriptor_active(&guest->files[descriptor])) {
        descriptor++;
    }
    if (descriptor == ACE6_GUEST_FDS) {
        return -ACE6_EMFILE;
    }
    struct ace6_guest_fd *file = &guest->files[descriptor];
    if (strcmp(path, "/dev/ufcs_dev") == 0) {
        guest->probes++;
        if (guest->bridge && guest->provider_fd >= 0 && flags == 2) {
            for (size_t index = 3; index < ACE6_GUEST_FDS; index++) {
                if (guest->files[index].provider) return -ACE6_EACCES;
            }
            file->provider = true;
            strcpy(file->path, path);
            return (int64_t)descriptor;
        }
        if (!guest->exit_fixture || guest->exit_read || flags != 2) {
            return -ACE6_ENOENT;
        }
        file->fixture = true;
        strcpy(file->path, path);
        return (int64_t)descriptor;
    }
    if (flags & ~(uint64_t)(LINUX_O_LARGEFILE | LINUX_O_CLOEXEC | LINUX_O_PATH)) {
        // Android logging probes this device even though the isolated launcher doesn't expose it.
        return strcmp(path, "/dev/kmsg") == 0 ? -ACE6_ENOENT : -ACE6_EACCES;
    }
    int opened = ace6_guest_open_readonly(guest->root, path, file->path);
    if (opened < 0) {
        return opened;
    }
    file->host = opened;
    return (int64_t)descriptor;
}

static void store32(unsigned char *target, uint32_t value)
{
    memcpy(target, &value, sizeof(value));
}

static void store64(unsigned char *target, uint64_t value)
{
    memcpy(target, &value, sizeof(value));
}

static int64_t write_stat(struct ace6_guest *guest, int fd, uint64_t address)
{
    struct stat status;
    if (fstat(fd, &status) != 0) {
        return -ace6_guest_errno(errno);
    }
    unsigned char wire[128] = {0};
    store64(wire, status.st_dev);
    store64(wire + 8, status.st_ino);
    store32(wire + 16, status.st_mode);
    store32(wire + 20, (uint32_t)status.st_nlink);
    store32(wire + 24, status.st_uid);
    store32(wire + 28, status.st_gid);
    store64(wire + 32, status.st_rdev);
    store64(wire + 48, (uint64_t)status.st_size);
    store32(wire + 56, (uint32_t)status.st_blksize);
    store64(wire + 64, (uint64_t)status.st_blocks);
#if defined(__APPLE__)
    const struct timespec times[] = {status.st_atimespec, status.st_mtimespec, status.st_ctimespec};
#else
    const struct timespec times[] = {status.st_atim, status.st_mtim, status.st_ctim};
#endif
    for (size_t index = 0; index < 3; index++) {
        store64(wire + 72 + 16 * index, (uint64_t)times[index].tv_sec);
        store64(wire + 80 + 16 * index, (uint64_t)times[index].tv_nsec);
    }
    return ace6_guest_write(guest, address, wire, sizeof(wire)) ? 0 : -ACE6_EFAULT;
}

static int64_t write_statfs(struct ace6_guest *guest, int fd, uint64_t address)
{
    struct statvfs stats;
    if (fstatvfs(fd, &stats) != 0) {
        return -ace6_guest_errno(errno);
    }
    uint64_t wire[15] = {
        0x41434536, stats.f_bsize, stats.f_blocks, stats.f_bfree, stats.f_bavail, stats.f_files,
        stats.f_ffree, 0, stats.f_namemax, stats.f_frsize, 1,
    };
    return ace6_guest_write(guest, address, wire, sizeof(wire)) ? 0 : -ACE6_EFAULT;
}

static int64_t read_link(struct ace6_guest *guest, const char *path, uint64_t target, uint64_t limit)
{
    const char *resolved = resolve_alias(path);
    const char prefix[] = "/proc/self/fd/";
    if (strncmp(path, prefix, sizeof(prefix) - 1) == 0) {
        const char *name = path + sizeof(prefix) - 1;
        char *end;
        unsigned long descriptor = strtoul(name, &end, 10);
        if (end == name || *end || descriptor >= ACE6_GUEST_FDS || !guest->files[descriptor].path[0]) {
            return -ACE6_ENOENT;
        }
        resolved = guest->files[descriptor].path;
    }
    if (resolved == path) {
        return -ACE6_ENOENT;
    }
    size_t length = strlen(resolved);
    if (limit < length) {
        length = (size_t)limit;
    }
    return ace6_guest_write(guest, target, resolved, length) ? (int64_t)length : -ACE6_EFAULT;
}

static int64_t write_log(struct ace6_guest *guest, const uint64_t args[6], bool vector)
{
    if (args[0] != 1 && args[0] != 2) {
        return -ACE6_EBADF;
    }
    unsigned char bytes[4096];
    struct iovec buffers[16];
    uint64_t wire[16][2];
    size_t count = 1;
    if (vector) {
        if (args[2] > sizeof(wire) / sizeof(wire[0])) {
            return -ACE6_EINVAL;
        }
        count = (size_t)args[2];
        if (!ace6_guest_read(guest, args[1], wire, count * sizeof(wire[0]))) {
            return -ACE6_EFAULT;
        }
    } else {
        wire[0][0] = args[1];
        wire[0][1] = args[2];
    }
    size_t used = 0;
    for (size_t index = 0; index < count; index++) {
        if (wire[index][1] > sizeof(bytes) - used) {
            return -ACE6_EINVAL;
        }
        size_t size = (size_t)wire[index][1];
        if (!ace6_guest_read(guest, wire[index][0], bytes + used, size)) {
            return -ACE6_EFAULT;
        }
        buffers[index] = (struct iovec){.iov_base = bytes + used, .iov_len = size};
        used += size;
    }
    ssize_t written = writev(guest->files[args[0]].host, buffers, (int)count);
    return written < 0 ? -ace6_guest_errno(errno) : written;
}

static int64_t provider_call(struct ace6_guest *guest, struct ace6_guest_fd *file,
                             unsigned number, const uint64_t args[6])
{
    if (number == 63) {
        struct ace6_ufcs_provider_command command = guest->provider_command;
        if (args[2] != sizeof(command)) return -ACE6_EINVAL;
        if (file->consumed) {
            if (!guest->provider_submitted) return -ACE6_EAGAIN;
            if (guest->exit_read) return 0;
            ssize_t count = read(guest->provider_fd, &command, sizeof(command));
            if (count < 0) return -ace6_guest_errno(errno);
            const struct ace6_ufcs_provider_command exit_command = {0};
            if (count != sizeof(command) || memcmp(&command, &exit_command, sizeof(command))) return -ACE6_EIO;
        }
        if (!ace6_guest_write(guest, args[1], &command, sizeof(command))) return -ACE6_EFAULT;
        guest->exit_read = file->consumed;
        file->consumed = true;
        return sizeof(command);
    }
    if (number == 29) {
        if (args[1] != ACE6_UFCS_GUEST_IOCTL) return -ACE6_ENOTTY;
        if (!file->consumed || guest->provider_submitted) return -ACE6_EINVAL;
        struct ace6_ufcs_provider_reply reply;
        if (!ace6_guest_read(guest, args[2], &reply, sizeof(reply))) return -ACE6_EFAULT;
        int result = ioctl(guest->provider_fd, ACE6_UFCS_PROVIDER_IOCTL, &reply);
        int error = result < 0 ? ace6_guest_errno(errno) : 0;
        volatile uint8_t *bytes = reply.bytes;
        for (size_t i = 0; i < sizeof(reply.bytes); i++) bytes[i] = 0;
        if (!error) guest->provider_submitted = true;
        return -error;
    }
    return -ACE6_ENOSYS;
}

int64_t ace6_guest_file_call(struct ace6_guest *guest, unsigned number, const uint64_t args[6])
{
    if (number == 48 || number == 56 || number == 78 || number == 79) {
        char path[ACE6_GUEST_PATH];
        if ((int64_t)args[0] != -100 && (int32_t)args[0] != -100) {
            return -ACE6_EBADF;
        }
        int error = read_path(guest, args[1], path);
        if (error) {
            return error;
        }
        if (number == 56) {
            return open_guest(guest, path, args[2]);
        }
        if (number == 78) {
            return read_link(guest, path, args[2], args[3]);
        }
        char canonical[ACE6_GUEST_PATH];
        int fd = ace6_guest_open_readonly(guest->root, path, canonical);
        if (fd < 0) {
            return fd;
        }
        int64_t result = number == 79 ? write_stat(guest, fd, args[2]) : (args[2] & ~UINT64_C(5) ? -ACE6_EACCES : 0);
        close(fd);
        return result;
    }
    if (args[0] >= ACE6_GUEST_FDS || !descriptor_active(&guest->files[args[0]])) {
        return -ACE6_EBADF;
    }
    struct ace6_guest_fd *file = &guest->files[args[0]];
    if (number == 57) {
        if (file->provider) {
            close(guest->provider_fd);
            guest->provider_fd = -1;
        } else if (!file->fixture) {
            close(file->host);
        }
        *file = (struct ace6_guest_fd){.host = -1};
        return 0;
    }
    if (number == 25 && args[1] == 3) {
        return 0x8000 | (args[0] == 1 || args[0] == 2 ? 1 : (file->fixture || file->provider ? 2 : 0));
    }
    if (file->provider) return provider_call(guest, file, number, args);
    if (number == 29) return -ACE6_ENOTTY;
    if (number == 64 || number == 66) {
        return write_log(guest, args, number == 66);
    }
    if (number == 63 && file->fixture) {
        static const unsigned char exit_only[136];
        if (file->consumed) {
            return 0;
        }
        if (args[2] != sizeof(exit_only)) {
            return -ACE6_EINVAL;
        }
        if (!ace6_guest_write(guest, args[1], exit_only, sizeof(exit_only))) {
            return -ACE6_EFAULT;
        }
        file->consumed = true;
        guest->exit_read = true;
        return sizeof(exit_only);
    }
    if (file->host < 0) {
        return -ACE6_EBADF;
    }
    if (number == 80) {
        return write_stat(guest, file->host, args[1]);
    }
    if (number == 44) {
        return write_statfs(guest, file->host, args[1]);
    }
    if (number == 63 || number == 67) {
        unsigned char buffer[16384];
        size_t size = args[2] < sizeof(buffer) ? (size_t)args[2] : sizeof(buffer);
        if (number == 67 && args[3] > INT64_MAX) {
            return -ACE6_EINVAL;
        }
        ssize_t count = number == 63 ? read(file->host, buffer, size) :
            pread(file->host, buffer, size, (off_t)args[3]);
        if (count < 0) {
            return -ace6_guest_errno(errno);
        }
        return ace6_guest_write(guest, args[1], buffer, (size_t)count) ? count : -ACE6_EFAULT;
    }
    return -ACE6_ENOSYS;
}
