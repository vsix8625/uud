#include "uud/log.h"
#include "uud/error.h"
#include "uud/string.h"
#include "uud/time.h"
#include "uud/alloc.h"

#include <stdio.h>
#include <unistd.h>
#include <stdarg.h>
#include <errno.h>
#include <string.h>

#define UUD_LOG_BUF_SIZE 4096
#define UUD_LOG_HEAP_MAX (1u << 20)

static const char trunc_marker_s[] = "...[truncated]\n";
#define TRUNC_MARKER_LEN (sizeof(trunc_marker_s) - 1)

static uud_err
_uud_vlog(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, va_list args)
    UUD_PRINTF(3, 0);

#ifdef LOG_LEVEL_TO_STRING_IS_NOT_NEEDED_ATM
static const char *log_level_to_str_s[] = {
    [UUD_LOG_LEVEL_SILENT] = "[silent]",
    [UUD_LOG_LEVEL_RAW]    = "[raw]",
    [UUD_LOG_LEVEL_ERROR]  = "[error]",
    [UUD_LOG_LEVEL_WARN]   = "[warn]",
    [UUD_LOG_LEVEL_INFO]   = "[info]",
    [UUD_LOG_LEVEL_DEBUG]  = "[debug]",
};
#endif

static uud_string plain_prefixes_s[] = {
    [UUD_LOG_LEVEL_SILENT] = UUD_STRING(""),
    [UUD_LOG_LEVEL_RAW]    = UUD_STRING(""),
    [UUD_LOG_LEVEL_ERROR]  = UUD_STRING("[error]: "),
    [UUD_LOG_LEVEL_WARN]   = UUD_STRING("[warn]: "),
    [UUD_LOG_LEVEL_INFO]   = UUD_STRING("[info]: "),
    [UUD_LOG_LEVEL_DEBUG]  = UUD_STRING("[debug]: "),
};

static uud_string color_prefixes_s[] = {
    [UUD_LOG_LEVEL_SILENT] = UUD_STRING(""),
    [UUD_LOG_LEVEL_RAW]    = UUD_STRING(""),
    [UUD_LOG_LEVEL_ERROR]  = UUD_STRING("\x1B[38;5;160m[error]: \x1B[0m"),
    [UUD_LOG_LEVEL_WARN]   = UUD_STRING("\x1B[38;5;202m[warn]: \x1B[0m"),
    [UUD_LOG_LEVEL_INFO]   = UUD_STRING("\x1B[38;5;40m[info]: \x1B[0m"),
    [UUD_LOG_LEVEL_DEBUG]  = UUD_STRING("\x1B[38;5;167m[debug]: \x1B[0m"),
};

static uud_i32 write_all(uud_i32 fd, const char *p, uud_usize n)
{
    while (n > 0)
    {
        uud_isize w = write(fd, p, n);

        if (w < 0)
        {
            if (errno == EINTR) continue;
            return -1;
        }

        p += w;
        n -= (uud_usize) w;
    }
    return 0;
}

static char *put(char *p, const char *end, const char *src, uud_usize n)
{
    uud_usize room = (uud_usize) (end - p);
    if (n > room) n = room;
    if (n > 0) memcpy(p, src, n);
    return p + n;
}

static uud_err
_uud_vlog(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, va_list args)
{
    if (ctx == nullptr || fmt == nullptr) return UUD_ERR_NULLPTR;
    if (!uud_log_ctx_active(ctx)) return UUD_ERR_LOG_CTX_NOT_ACTIVE;
    if (level > uud_log_ctx_get_level(ctx)) return UUD_ERR_LOG_LEVEL_MISMATCH;
    if (fmt[0] == UUD_CHAR_NULTERM) return UUD_OK;  // nothing to print

    uud_i32 fd = (level == UUD_LOG_LEVEL_WARN || level == UUD_LOG_LEVEL_ERROR) ? STDERR_FILENO
                                                                               : STDOUT_FILENO;
    const uud_string prefix = isatty(fd) ? color_prefixes_s[level] : plain_prefixes_s[level];

    char      stack_buf[UUD_SIZE_4096];
    char     *buf   = stack_buf;
    uud_usize limit = sizeof(stack_buf) - 1;

    char       *p   = stack_buf;
    const char *end = stack_buf + limit;

    // header time prefix
    if (uud_log_ctx_get_logtime(ctx) == UUD_LOG_TIME)
    {
        char       time_buf[UUD_SIZE_32];
        uud_string t = uud_time_local_str(time_buf, sizeof(time_buf), UUD_TIME_FMT_HMS);

        if (t.len > 0)
        {
            p = put(p, end, t.data, t.len);
            p = put(p, end, " ", 1);
        }
    }
    p = put(p, end, prefix.data, prefix.len);

    const uud_usize hdr_len = (uud_usize) (p - stack_buf);

    va_list aq;
    va_copy(aq, args);
    uud_i32 n = vsnprintf(stack_buf + hdr_len, sizeof(stack_buf) - hdr_len, fmt, aq);
    va_end(aq);

    if (n < 0) return UUD_ERR_PARSE;

    uud_usize total     = hdr_len + (uud_usize) n; /* length wanted */
    bool      truncated = false;
    char     *heap      = nullptr;

    /* retry on heap */
    if (total > limit)
    {
        uud_usize alloc = total + 1;
        if (alloc > UUD_LOG_HEAP_MAX) alloc = UUD_LOG_HEAP_MAX;

        const struct uud_alloc *a = uud_log_ctx_get_allocptr(ctx);
        if (a == nullptr)
        {
            return UUD_ERR_NULLPTR;
        }

        heap = a->alloc(nullptr, alloc);
        if (heap != nullptr)
        {
            memcpy(heap, stack_buf, hdr_len);

            va_copy(aq, args);
            vsnprintf(heap + hdr_len, alloc - hdr_len, fmt, aq);
            va_end(aq);

            buf   = heap;
            limit = alloc - 1;
        }

        if (total > limit)
        {
            truncated = true;
            total     = limit;
        }
    }

    if (truncated)
    {
        if (total >= TRUNC_MARKER_LEN)
            memcpy(buf + total - TRUNC_MARKER_LEN, trunc_marker_s, TRUNC_MARKER_LEN);
    }
    else if (level != UUD_LOG_LEVEL_RAW)
    {
        buf[total++] = UUD_CHAR_NEWLINE;
    }

    uud_err e = write_all(fd, buf, total);

    const struct uud_alloc *a = uud_log_ctx_get_allocptr(ctx);

    if (a == nullptr)
    {
        return UUD_ERR_NULLPTR;
    }

    if (heap != nullptr) a->free(nullptr, heap);
    return e;
}

void uud_log(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, ...)
{
    if (ctx == nullptr || level == UUD_LOG_LEVEL_SILENT || fmt == nullptr ||
        fmt[0] == UUD_CHAR_NULTERM || level > uud_log_ctx_get_level(ctx))
        return;

    va_list args;
    va_start(args, fmt);
    uud_err e = _uud_vlog(ctx, level, fmt, args);

    if (e != UUD_OK && e != UUD_ERR_LOG_LEVEL_MISMATCH)
        fprintf(stderr, "%s: %s\n", __func__, uud_strerror(e));

    va_end(args);
}
