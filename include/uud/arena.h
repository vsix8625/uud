#pragma once

#include "types.h"

UUD_BEGIN_DECLS

static inline uud_usize uud_nxtpow2(uud_usize v)
{
    if (v == 0) return 1;
    v--;
    v |= v >> 1;
    v |= v >> 2;
    v |= v >> 4;
    v |= v >> 8;
    v |= v >> 16;
    v |= v >> 32;
    v++;
    return v;
}

static inline uud_usize uud_align_up(uud_usize v, uud_usize align)
{ return (v + align - 1) & ~(align - 1); }

struct uud_arena;

UUD_API void uud_arena_set_cap(struct uud_arena *a, uud_usize cap);
UUD_API void uud_arena_set_name(struct uud_arena *a, const char *name);

UUD_API UUD_NODISCARD void       *uud_arena_get_base(struct uud_arena *a);
UUD_API UUD_NODISCARD uud_usize   uud_arena_get_capacity(struct uud_arena *a);
UUD_API UUD_NODISCARD uud_usize   uud_arena_get_used(struct uud_arena *a);
UUD_API UUD_NODISCARD const char *uud_arena_get_name(struct uud_arena *a);

UUD_API UUD_NODISCARD uud_usize uud_arena_struct_size(void);

UUD_API UUD_NODISCARD struct uud_arena *uud_arena_create(const char *name, uud_usize cap);

UUD_API void uud_arena_destroy(struct uud_arena *a);

UUD_API UUD_NODISCARD void *uud_arena_alloca(struct uud_arena *a, uud_usize size, uud_usize align);
UUD_API UUD_NODISCARD void *uud_arena_alloc(struct uud_arena *a, uud_usize size);
UUD_API UUD_NODISCARD void *uud_arena_calloc(struct uud_arena *a, uud_usize size);
UUD_API void                uud_arena_reset(struct uud_arena *a);
UUD_API void                uud_arena_release(struct uud_arena *a);

UUD_END_DECLS
