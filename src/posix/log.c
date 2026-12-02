#include "uud/log.h"
#include "uud/error.h"
#include "uud/string.h"
#include "uud/time.h"
#include "uud/alloc.h"
#include "../internal.h"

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

void uud_log(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, ...)
{
    if (ctx == nullptr || level == UUD_LOG_LEVEL_SILENT || fmt == nullptr ||
        fmt[0] == UUD_CHAR_NULTERM || level > uud_log_ctx_get_level(ctx))
        return;

    va_list args;
    va_start(args, fmt);
    uud_err e = uud__vlog(ctx, level, fmt, args);

    if (e != UUD_OK && e != UUD_ERR_LOG_LEVEL_MISMATCH)
        fprintf(stderr, "%s: %s\n", __func__, uud_strerror(e));

    va_end(args);
}
