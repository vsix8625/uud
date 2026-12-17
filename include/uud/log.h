#pragma once

#include "uud/types.h"

typedef enum
{
    UUD_LOG_LEVEL_SILENT = 0,
    UUD_LOG_LEVEL_RAW,
    UUD_LOG_LEVEL_ERROR,
    UUD_LOG_LEVEL_WARN,
    UUD_LOG_LEVEL_INFO,
    UUD_LOG_LEVEL_DEBUG,

    UUD_LOG_LEVEL_LAST,
} uud_log_level;

typedef enum
{
    UUD_LOG_NO_TIME = 0,
    UUD_LOG_TIME
} uud_log_time;

UUD_BEGIN_DECLS

/* ctx is not thread safe */
struct uud_log_ctx;

UUD_API void uud_log_ctx_set_level(struct uud_log_ctx *ctx, uud_log_level level);
UUD_API void uud_log_ctx_set_logtime(struct uud_log_ctx *ctx, uud_log_time log_time);

UUD_API UUD_NODISCARD bool          uud_log_ctx_active(struct uud_log_ctx *ctx);
UUD_API UUD_NODISCARD uud_log_level uud_log_ctx_get_level(struct uud_log_ctx *ctx);
UUD_API UUD_NODISCARD uud_log_time  uud_log_ctx_get_logtime(struct uud_log_ctx *ctx);

UUD_API UUD_NODISCARD const struct uud_alloc *uud_log_ctx_get_allocptr(struct uud_log_ctx *ctx);

UUD_API UUD_NODISCARD struct uud_log_ctx *uud_log_ctx_create(void);

UUD_API void uud_log_ctx_destroy(struct uud_log_ctx **pctx);

UUD_API void uud_log(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, ...)
    UUD_PRINTF(3, 4);

UUD_API uud_err uud_puts(const char *s);

UUD_END_DECLS
