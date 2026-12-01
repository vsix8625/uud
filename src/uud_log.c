#include "uud/log.h"
#include "uud/alloc.h"
#include "uud/error.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

struct uud_log_ctx
{
    const struct uud_alloc *alloc;

    uud_log_level level;
    uud_log_time  logtime;
    atomic_int    active;
};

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
