#pragma once

#include "uud/types.h"

UUD_BEGIN_DECLS

struct uud_alloc;

struct uud_array
{
    void    **items;
    uud_usize cap, count;

    struct uud_alloc *alloc;
};

UUD_API UUD_NODISCARD struct uud_array *uud_array_create(uud_usize size, struct uud_alloc *alloc);
UUD_API void                            uud_array_destroy(struct uud_array *arr);
UUD_API UUD_NODISCARD uud_err           uud_array_push(struct uud_array *ar, void *item);
UUD_API UUD_NODISCARD void             *uud_array_pop_at(struct uud_array *a, uud_usize idx);
UUD_API UUD_NODISCARD void             *uud_array_pop(struct uud_array *a);

/* address based search */
UUD_API UUD_NODISCARD bool uud_array_has(const struct uud_array *a, void *item);

/* (char *) based search */
UUD_API UUD_NODISCARD bool uud_array_has_str(const struct uud_array *a, const char *target);

UUD_END_DECLS
