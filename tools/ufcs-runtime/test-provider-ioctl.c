/* SPDX-License-Identifier: MIT */
/* Host-only Unix socket stand-in. It reports that the ioctl was invoked,
 * without reading or exporting any of the stock provider's response. */
#include "../../hackios-xnu-kernel/xnu26/files/bsd/sys/ace6_ufcs_provider.h"

#include <errno.h>
#include <stdarg.h>
#include <unistd.h>

int __wrap_ioctl(int fd, unsigned long request, ...)
{
    if (request != ACE6_UFCS_PROVIDER_IOCTL) {
        errno = ENOTTY;
        return -1;
    }
    va_list args;
    va_start(args, request);
    struct ace6_ufcs_provider_reply *reply = va_arg(args, struct ace6_ufcs_provider_reply *);
    va_end(args);
    if (!reply) {
        errno = EFAULT;
        return -1;
    }
    return write(fd, "R", 1) == 1 ? 0 : -1;
}
