#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#include <errno.h>
#include <limits.h>

#include "../internal.h"
#include "uud/error.h"

static_assert(UUD_LOG_FD_STDOUT == 1 && UUD_LOG_FD_STDERR == 2);

uud_err uud__log_write(uud_i32 fd, const char *p, uud_usize n)
{
    if (p == nullptr) return UUD_ERR_NULLPTR;

    while (n > 0)
    {
        unsigned int chunk = (n > INT_MAX) ? INT_MAX : (unsigned int) n;

        int w = _write(fd, p, chunk);

        if (w < 0) return (uud_err) errno;
        if (w == 0) return (uud_err) EIO;

        p += w;
        n -= (uud_usize) w;
    }
    return UUD_OK;
}

bool uud__log_is_tty(uud_i32 fd)
{
    HANDLE h    = (HANDLE) _get_osfhandle(fd);
    DWORD  mode = 0;

    if (h == INVALID_HANDLE_VALUE || !GetConsoleMode(h, &mode)) return false;

    return SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
}
