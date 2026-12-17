#include "internal.h"
#include "uud/alloc.h"
#include "uud/string.h"
#include "uud/error.h"
#include "uud/time.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

struct uud_log_ctx
{
    const struct uud_alloc *alloc;

    uud_log_level level;
    uud_log_time  logtime;
    atomic_int    active;
};

static uud_string plain_prefixes_s[] = {
    [UUD_LOG_LEVEL_SILENT] = UUD_STRING_INIT(""),
    [UUD_LOG_LEVEL_RAW]    = UUD_STRING_INIT(""),
    [UUD_LOG_LEVEL_ERROR]  = UUD_STRING_INIT("[error]: "),
    [UUD_LOG_LEVEL_WARN]   = UUD_STRING_INIT("[warn]: "),
    [UUD_LOG_LEVEL_INFO]   = UUD_STRING_INIT("[info]: "),
    [UUD_LOG_LEVEL_DEBUG]  = UUD_STRING_INIT("[debug]: "),
};

static uud_string color_prefixes_s[] = {
    [UUD_LOG_LEVEL_SILENT] = UUD_STRING_INIT(""),
    [UUD_LOG_LEVEL_RAW]    = UUD_STRING_INIT(""),
    [UUD_LOG_LEVEL_ERROR]  = UUD_STRING_INIT("\x1B[38;5;160m[error]: \x1B[0m"),
    [UUD_LOG_LEVEL_WARN]   = UUD_STRING_INIT("\x1B[38;5;202m[warn]: \x1B[0m"),
    [UUD_LOG_LEVEL_INFO]   = UUD_STRING_INIT("\x1B[38;5;40m[info]: \x1B[0m"),
    [UUD_LOG_LEVEL_DEBUG]  = UUD_STRING_INIT("\x1B[38;5;167m[debug]: \x1B[0m"),
};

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

#define UUD_LOG_BUF_SIZE 4096
#define UUD_LOG_HEAP_MAX (1u << 20)

static const char trunc_marker_s[] = "...[truncated]\n";
#define TRUNC_MARKER_LEN (sizeof(trunc_marker_s) - 1)

// setters

void uud_log_ctx_set_logtime(struct uud_log_ctx *ctx, uud_log_time log_time)
{
    if (ctx != nullptr) ctx->logtime = log_time;
}

void uud_log_ctx_set_level(struct uud_log_ctx *ctx, uud_log_level level)
{
    if (ctx == nullptr || ctx->level == level) return;

    if (level < UUD_LOG_LEVEL_LAST) ctx->level = level;
}

// getters

bool uud_log_ctx_active(struct uud_log_ctx *ctx)
{
    if (ctx == nullptr) return false;

    return atomic_load(&ctx->active);
}

uud_log_time uud_log_ctx_get_logtime(struct uud_log_ctx *ctx)
{
    if (ctx == nullptr) return UUD_LOG_NO_TIME;

    return ctx->logtime;
}

const struct uud_alloc *uud_log_ctx_get_allocptr(struct uud_log_ctx *ctx)
{
    if (ctx == nullptr || ctx->alloc == nullptr) return nullptr;

    return ctx->alloc;
}

uud_log_level uud_log_ctx_get_level(struct uud_log_ctx *ctx)
{
    if (ctx == nullptr) return UUD_LOG_LEVEL_SILENT;

    return ctx->level;
}

// ----------------------------------------------------------------------------------------------------

struct uud_log_ctx *uud_log_ctx_create(void)
{
    const struct uud_alloc *a = uud_default_alloc();

    struct uud_log_ctx *ctx = a->alloc(nullptr, sizeof(struct uud_log_ctx));

    if (ctx == nullptr)
    {
        fprintf(stderr,
                "%s: failed to allocate for log ctx: %s\n",
                __func__,
                uud_strerror(UUD_ERR_NULLPTR));
        return nullptr;
    }

    atomic_store(&ctx->active, 0);

    ctx->level   = UUD_LOG_LEVEL_ERROR;
    ctx->logtime = UUD_LOG_NO_TIME;
    ctx->alloc   = a;

    uud_log_ctx_set_level(ctx, ctx->level);
    atomic_store(&ctx->active, 1);
    return ctx;
}

void uud_log_ctx_destroy(struct uud_log_ctx **pctx)
{
    if (pctx == nullptr || *pctx == nullptr) return;

    struct uud_log_ctx *ctx = *pctx;

    *pctx = nullptr;

    atomic_store(&ctx->active, 0);
    ctx->alloc->free(nullptr, ctx);
}

static char *put(char *p, const char *end, const char *src, uud_usize n)
{
    uud_usize room = (uud_usize) (end - p);
    if (n > room) n = room;
    if (n > 0) memcpy(p, src, n);
    return p + n;
}

uud_err uud__vlog(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, va_list args)
{
    if (ctx == nullptr || fmt == nullptr) return UUD_ERR_NULLPTR;
    if (!uud_log_ctx_active(ctx)) return UUD_ERR_LOG_CTX_NOT_ACTIVE;
    if (level > uud_log_ctx_get_level(ctx)) return UUD_ERR_LOG_LEVEL_MISMATCH;
    if (fmt[0] == UUD_CHAR_NULTERM) return UUD_OK;  // nothing to print

    const struct uud_alloc *a = uud_log_ctx_get_allocptr(ctx);
    if (a == nullptr) return UUD_ERR_NULLPTR;

    uud_int fd = (level == UUD_LOG_LEVEL_WARN || level == UUD_LOG_LEVEL_ERROR) ? UUD_LOG_FD_STDERR
                                                                               : UUD_LOG_FD_STDOUT;
    const uud_string prefix =
        uud__log_is_tty(fd) ? color_prefixes_s[level] : plain_prefixes_s[level];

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
    uud_int n = vsnprintf(stack_buf + hdr_len, sizeof(stack_buf) - hdr_len, fmt, aq);
    va_end(aq);

    if (n < 0) return UUD_ERR_PARSE;

    uud_usize total     = hdr_len + (uud_usize) n; /* length wanted */
    bool      truncated = false;
    char     *heap      = nullptr;

    /* retry on heap */
    if (total > limit)
    {
        uud_usize alloc = total >= UUD_LOG_HEAP_MAX ? UUD_LOG_HEAP_MAX : total + 1;

        if (alloc > hdr_len)
        {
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
    else if (level != UUD_LOG_LEVEL_RAW) { buf[total++] = UUD_CHAR_NEWLINE; }

    uud_err e = uud__log_write(fd, buf, total);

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
    uud_err e = uud__vlog(ctx, level, fmt, args);

    if (e != UUD_OK && e != UUD_ERR_LOG_LEVEL_MISMATCH)
        fprintf(stderr, "%s: %s\n", __func__, uud_strerror(e));

    va_end(args);
}

uud_err uud_puts(const char *s)
{
    if (s == nullptr) return UUD_ERR_NULLPTR;
    uud_int e = puts(s);
    return e != EOF ? UUD_OK : (uud_err) e;
}
