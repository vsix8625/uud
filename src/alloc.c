#include "uud/alloc.h"

#include <stdlib.h>

#if (defined(UUD_MALLOC) + defined(UUD_CALLOC) + defined(UUD_REALLOC) + defined(UUD_FREE)) % 4 != 0
    #error "define all of UUD_MALLOC, UUD_CALLOC, UUD_REALLOC, UUD_FREE, or none of them"
#endif

#ifndef UUD_MALLOC
    #define UUD_MALLOC(sz)     malloc(sz)
    #define UUD_CALLOC(n, sz)  calloc(n, sz)
    #define UUD_REALLOC(p, sz) realloc(p, sz)
    #define UUD_FREE(p)        free(p)
#endif

static void *def_alloc(void *ctx, uud_usize sz)
{
    UUD_UNUSED(ctx);
    return UUD_MALLOC(sz);
}

static void *def_calloc(void *ctx, uud_usize n, uud_usize sz)
{
    UUD_UNUSED(ctx);
    return UUD_CALLOC(n, sz);
}

static void *def_realloc(void *ctx, void *p, uud_usize sz)
{
    UUD_UNUSED(ctx);
    return UUD_REALLOC(p, sz);
}

static void def_free(void *ctx, void *p)
{
    UUD_UNUSED(ctx);
    if (p)
    {
        UUD_FREE(p);
    }
}

static const struct uud_alloc default_alloc = {def_alloc,
                                               def_calloc,
                                               def_realloc,
                                               def_free,
                                               nullptr};

const struct uud_alloc *uud_default_alloc(void)
{
    return &default_alloc;
}
