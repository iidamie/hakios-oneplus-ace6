#define _POSIX_C_SOURCE 200809L
#include "linux-exec.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { MAPPED = 0x80, REUSED = 0x40, ANONYMOUS = 0x10, WIPE_ON_FORK = 0x20,
       MAP_PRIVATE_LINUX = 2, MAP_FIXED_LINUX = 16,
       MAP_ANONYMOUS_LINUX = 32, MAP_NORESERVE_LINUX = 0x4000 };

static bool range(uint64_t address, size_t size)
{
    return address >= ACE6_GUEST_BASE && address < ACE6_GUEST_LIMIT && size <= ACE6_GUEST_LIMIT - address;
}

static size_t page_index(uint64_t address)
{
    return (address - ACE6_GUEST_BASE) / ACE6_ELF_PAGE_SIZE;
}

static bool page_range(uint64_t address, size_t size)
{
    return size && range(address, size) && (address | size) % ACE6_ELF_PAGE_SIZE == 0;
}

static bool access_ok(const struct ace6_guest *guest, uint64_t address, size_t size, unsigned permissions)
{
    if (!size) {
        return true;
    }
    if (!range(address, size)) {
        return false;
    }
    unsigned required = MAPPED | permissions;
    for (size_t page = page_index(address); page <= page_index(address + size - 1); page++) {
        if ((guest->pages[page] & required) != required) {
            return false;
        }
    }
    return true;
}

bool ace6_guest_read(struct ace6_guest *guest, uint64_t address, void *buffer, size_t size)
{
    if (guest->tagged_addr) {
        address &= UINT64_C(0x00ffffffffffffff);
    }
    return access_ok(guest, address, size, UC_PROT_READ) &&
        (!size || uc_mem_read(guest->cpu, address, buffer, size) == UC_ERR_OK);
}

bool ace6_guest_write(struct ace6_guest *guest, uint64_t address, const void *buffer, size_t size)
{
    if (guest->tagged_addr) {
        address &= UINT64_C(0x00ffffffffffffff);
    }
    return access_ok(guest, address, size, UC_PROT_WRITE) &&
        (!size || uc_mem_write(guest->cpu, address, buffer, size) == UC_ERR_OK);
}

bool ace6_guest_map(struct ace6_guest *guest, uint64_t address, size_t size, unsigned permissions)
{
    if (!page_range(address, size) || permissions > 7 ||
        ((permissions & UC_PROT_WRITE) && (permissions & UC_PROT_EXEC))) {
        return false;
    }
    size_t start = page_index(address);
    size_t count = size / ACE6_ELF_PAGE_SIZE;
    unsigned char *backing = guest->memory + (address - ACE6_GUEST_BASE);
    for (size_t index = 0; index < count; index++) {
        if (guest->pages[start + index] & MAPPED) {
            return false;
        }
        if (guest->pages[start + index] & REUSED) {
            memset(backing + index * ACE6_ELF_PAGE_SIZE, 0, ACE6_ELF_PAGE_SIZE);
        }
    }
    // Guest permissions are separate from the lazily committed, non-executable host arena.
    if (uc_mem_map_ptr(guest->cpu, address, size, permissions, backing) != UC_ERR_OK) {
        return false;
    }
    memset(guest->pages + start, MAPPED | permissions, count);
    return true;
}

bool ace6_guest_put_image(struct ace6_guest *guest, const void *bytes, size_t size,
                          bool main_program, uint64_t bias, struct ace6_elf_image *image)
{
    if (!ace6_elf_parse(bytes, size, main_program, image)) {
        return false;
    }
    size_t span = (size_t)(image->limit - image->base);
    unsigned char *materialized = malloc(span);
    if (!materialized) {
        return false;
    }
    bool result = ace6_elf_materialize(bytes, size, main_program, image, materialized, span);
    for (size_t index = 0; result && index < image->segment_count; index++) {
        const struct ace6_elf_segment *segment = &image->segments[index];
        uint64_t start = segment->address & ~(ACE6_ELF_PAGE_SIZE - 1);
        uint64_t end = (segment->address + segment->memory_size + ACE6_ELF_PAGE_SIZE - 1) &
            ~(ACE6_ELF_PAGE_SIZE - 1);
        unsigned permissions = 0;
        if (segment->permissions & ACE6_ELF_READ) {
            permissions |= UC_PROT_READ;
        }
        if (segment->permissions & ACE6_ELF_WRITE) {
            permissions |= UC_PROT_WRITE;
        }
        if (segment->permissions & ACE6_ELF_EXECUTE) {
            permissions |= UC_PROT_EXEC;
        }
        result = ace6_guest_map(guest, bias + start, end - start, permissions) &&
            uc_mem_write(guest->cpu, bias + start, materialized + (start - image->base), end - start) == UC_ERR_OK;
    }
    free(materialized);
    return result;
}

static bool unmap(struct ace6_guest *guest, uint64_t address, size_t size)
{
    if (!page_range(address, size)) {
        return false;
    }
    size_t page = page_index(address);
    size_t end = page + size / ACE6_ELF_PAGE_SIZE;
    while (page < end) {
        if (!(guest->pages[page] & MAPPED)) {
            page++;
            continue;
        }
        size_t start = page++;
        while (page < end && (guest->pages[page] & MAPPED)) {
            page++;
        }
        if (uc_mem_unmap(guest->cpu, ACE6_GUEST_BASE + start * ACE6_ELF_PAGE_SIZE,
                         (page - start) * ACE6_ELF_PAGE_SIZE) != UC_ERR_OK) {
            return false;
        }
        memset(guest->pages + start, REUSED, page - start);
    }
    return true;
}

static uint64_t free_span(const struct ace6_guest *guest, uint64_t hint, size_t size)
{
    if (hint < ACE6_GUEST_MAP_START || !page_range(hint, size)) {
        hint = ACE6_GUEST_MAP_START;
    }
    size_t needed = size / ACE6_ELF_PAGE_SIZE;
    size_t count = 0;
    for (size_t page = page_index(hint); page < ACE6_GUEST_PAGES; page++) {
        count = (guest->pages[page] & MAPPED) ? 0 : count + 1;
        if (count == needed) {
            return ACE6_GUEST_BASE + (page + 1 - needed) * ACE6_ELF_PAGE_SIZE;
        }
    }
    return hint == ACE6_GUEST_MAP_START ? 0 : free_span(guest, ACE6_GUEST_MAP_START, size);
}

static int64_t map_call(struct ace6_guest *guest, const uint64_t args[6], size_t size)
{
    uint64_t address = args[0];
    unsigned flags = (unsigned)args[3];
    unsigned permissions = (unsigned)args[2];
    bool fixed = (flags & MAP_FIXED_LINUX) != 0;
    bool anonymous = (flags & MAP_ANONYMOUS_LINUX) != 0;
    if (args[2] > 7 || (permissions & (UC_PROT_WRITE | UC_PROT_EXEC)) == (UC_PROT_WRITE | UC_PROT_EXEC) ||
        !(flags & MAP_PRIVATE_LINUX) || (args[3] & ~(uint64_t)(MAP_PRIVATE_LINUX | MAP_FIXED_LINUX |
                                                             MAP_ANONYMOUS_LINUX | MAP_NORESERVE_LINUX))) {
        return -ACE6_EINVAL;
    }
    if (fixed && (!page_range(address, size) || address < ACE6_GUEST_MAP_START)) {
        return -ACE6_EINVAL;
    }
    if (!anonymous && (args[4] >= ACE6_GUEST_FDS || guest->files[args[4]].host < 0)) {
        return -ACE6_EBADF;
    }
    if (!anonymous && (args[5] % ACE6_ELF_PAGE_SIZE || args[5] > INT64_MAX - size)) {
        return -ACE6_EOVERFLOW;
    }
    if (!fixed) {
        address = free_span(guest, address, size);
    }
    if (!address || (fixed && !unmap(guest, address, size)) || !ace6_guest_map(guest, address, size, permissions)) {
        return -ACE6_ENOMEM;
    }
    if (anonymous) {
        memset(guest->pages + page_index(address), MAPPED | ANONYMOUS | permissions, size / ACE6_ELF_PAGE_SIZE);
        return (int64_t)address;
    }

    unsigned char buffer[16384];
    for (size_t copied = 0; copied < args[1];) {
        size_t remaining = (size_t)args[1] - copied;
        size_t chunk = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
        ssize_t received = pread(guest->files[args[4]].host, buffer, chunk, (off_t)(args[5] + copied));
        if (received == 0) {
            break;
        }
        if (received < 0 || uc_mem_write(guest->cpu, address + copied, buffer, (size_t)received) != UC_ERR_OK) {
            int error = received < 0 ? ace6_guest_errno(errno) : ACE6_EIO;
            if (!unmap(guest, address, size)) {
                guest->trap = true;
            }
            return -error;
        }
        copied += (size_t)received;
    }
    return (int64_t)address;
}

int64_t ace6_guest_memory_call(struct ace6_guest *guest, unsigned number, const uint64_t args[6])
{
    uint64_t length = args[1];
    if (!length || length > ACE6_GUEST_LIMIT - ACE6_GUEST_BASE) {
        return -ACE6_EINVAL;
    }
    size_t size = (size_t)((length + ACE6_ELF_PAGE_SIZE - 1) & ~(ACE6_ELF_PAGE_SIZE - 1));
    uint64_t address = args[0];
    if (number == 222) {
        return map_call(guest, args, size);
    }
    if (!page_range(address, size)) {
        return -ACE6_EINVAL;
    }
    if (number == 215) {
        return unmap(guest, address, size) ? 0 : -ACE6_EINVAL;
    }
    if (!access_ok(guest, address, size, 0)) {
        return -ACE6_ENOMEM;
    }
    if (number == 226) {
        if (args[2] > 7 || (args[2] & (UC_PROT_WRITE | UC_PROT_EXEC)) == (UC_PROT_WRITE | UC_PROT_EXEC)) {
            return -ACE6_EACCES;
        }
        if (uc_mem_protect(guest->cpu, address, size, (unsigned)args[2]) != UC_ERR_OK) {
            return -ACE6_ENOMEM;
        }
        size_t first = page_index(address);
        for (size_t index = first; index < first + size / ACE6_ELF_PAGE_SIZE; index++) {
            guest->pages[index] = (uint8_t)((guest->pages[index] & ~7u) | (unsigned)args[2]);
        }
        return 0;
    }
    if (number == 233 && args[2] == 18 && access_ok(guest, address, size, ANONYMOUS)) {
        // Guest processes cannot fork. Record the attribute on private pages;
        // CLONE_THREAD intentionally shares them without clearing the data.
        size_t first = page_index(address);
        for (size_t index = first; index < first + size / ACE6_ELF_PAGE_SIZE; index++) {
            guest->pages[index] |= WIPE_ON_FORK;
        }
        return 0;
    }
    if (number == 233 && args[2] == 4 && access_ok(guest, address, size, ANONYMOUS)) {
        static const unsigned char zero[ACE6_ELF_PAGE_SIZE];
        for (size_t offset = 0; offset < size; offset += sizeof(zero)) {
            if (uc_mem_write(guest->cpu, address + offset, zero, sizeof(zero)) != UC_ERR_OK) {
                return -ACE6_EFAULT;
            }
        }
        return 0;
    }
    return -ACE6_EINVAL;
}
