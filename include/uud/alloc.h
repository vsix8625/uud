#pragma once

#include "uud/types.h"

UUD_BEGIN_DECLS

struct uud_alloc
{
    void *(*alloc)(void *ctx, uud_usize size);
    void *(*calloc)(void *ctx, uud_usize n, uud_usize size);
    void *(*realloc)(void *ctx, void *ptr, uud_usize size);
    void (*free)(void *ctx, void *p);
    void *ctx;
};

UUD_API UUD_NODISCARD const struct uud_alloc *uud_default_alloc(void);

UUD_END_DECLS
