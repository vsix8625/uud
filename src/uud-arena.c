#include "uud/arena.h"
#include "uud/error.h"
#include "internal.h"

#include <assert.h>
#include <string.h>

struct uud_arena
{
    void     *base;
    uud_usize cap, used;

    const char *name;
};

// helper functions

uud_usize uud_arena_struct_size(void)
{ return sizeof(struct uud_arena); }

void uud_arena_set_cap(struct uud_arena *a, uud_usize cap)
{
    if (a == nullptr || cap == 0) return;
    a->cap = cap;
}

void uud_arena_set_name(struct uud_arena *a, const char *name)
{
    if (a == nullptr || name == nullptr) return;
    a->name = name;
}

void *uud_arena_get_base(struct uud_arena *a)
{ return (a != nullptr && a->base != nullptr) ? a->base : nullptr; }

/* internal.h */
void uud__arena_set_used(struct uud_arena *a, uud_usize used)
{
    if (a == nullptr) return;
    if (used >= a->cap) used = a->cap;
    a->used = used;
}

void uud__arena_set_base(struct uud_arena *a, void *base)
{
    if (a == nullptr || base == nullptr) return;
    a->base = base;
}

// ----------------------------------------------------------------------------------------------------

uud_usize uud_arena_get_capacity(struct uud_arena *a)
{ return a != nullptr ? a->cap : 0; }

uud_usize uud_arena_get_used(struct uud_arena *a)
{ return a != nullptr ? a->used : 0; }

const char *uud_arena_get_name(struct uud_arena *a)
{
    if (a == nullptr) return nullptr;
    return (a->name && a->name[0] != UUD_CHAR_NULTERM) ? a->name : "N/A";
}

struct uud_arena *uud_arena_create(const char *name, uud_usize cap)
{
    if (cap == 0 || name == nullptr) return nullptr;

    return uud__arena_create(name, cap);
}

void uud_arena_destroy(struct uud_arena *a)
{ uud__arena_destroy(a); }

void *uud_arena_alloca(struct uud_arena *a, uud_usize size, uud_usize align)
{
    if (a == nullptr || size == 0) return nullptr;

    assert((align & (align - 1)) == 0 && "align must be a power of two");

    if (align < 16) align = 16;

    uud_usize used = uud_arena_get_used(a);
    uud_usize cap  = uud_arena_get_capacity(a);
    void     *base = uud_arena_get_base(a);

    uud_usize start = (used + align + 1) & ~(align - 1);

    if (start + size > cap)
    {
        uud_set_error(UUD_ERR_ALLOCATION_FAILED);
        return nullptr;
    }

    void *ptr = (uud_u8 *) base + start;

    if (!uud__arena_commit(ptr, size))
    {
        uud_set_error(UUD_ERR_ALLOCATION_FAILED);
        return nullptr;
    }

    uud__arena_set_used(a, start + size);

    return ptr;
}

void *uud_arena_alloc(struct uud_arena *a, uud_usize size)
{ return uud_arena_alloca(a, size, 16); }

void *uud_arena_calloc(struct uud_arena *a, uud_usize size)
{
    if (a == nullptr || size == 0) return nullptr;

    void *ptr = uud_arena_alloca(a, size, 16);
    if (ptr == nullptr) return nullptr;

    memset(ptr, 0, size);
    return ptr;
}

void uud_arena_reset(struct uud_arena *a)
{
    if (a == nullptr) return;
    a->used = 0;
}

void uud_arena_release(struct uud_arena *a)
{ return uud__arena_release(a); }
