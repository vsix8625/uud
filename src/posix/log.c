#include "../internal.h"
#include "uud/error.h"
#include "uud/string.h"
#include "uud/time.h"
#include "uud/alloc.h"

#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

static_assert(UUD_LOG_FD_STDOUT == STDOUT_FILENO && UUD_LOG_FD_STDERR == STDERR_FILENO);

static uud_err write_all(uud_i32 fd, const char *p, uud_usize n)
{
    while (n > 0)
    {
        uud_isize w = write(fd, p, n);

        if (w == 0) return (uud_err) EIO;

        if (w < 0)
        {
            if (errno == EINTR) continue;
            return (uud_err) errno;
        }

        p += w;
        n -= (uud_usize) w;
    }
    return UUD_OK;
}

uud_err uud__log_write(uud_i32 fd, const char *p, uud_usize n)
{
    if (p == nullptr) return UUD_ERR_NULLPTR;

    return write_all(fd, p, n);
}

bool uud__log_is_tty(uud_i32 fd)
{
    return isatty(fd);
}
