#include "uud/array.h"
#include "uud/alloc.h"
#include "uud/error.h"

#include <stdlib.h>
#include <string.h>

struct uud_array *uud_array_create(uud_usize size, struct uud_alloc *alloc)
{
    if (size >= UUD_ARRAY_MAX) return nullptr;
    if (size == 0) size = 32;  // default size

    struct uud_array *a;

    if (alloc != nullptr) { a = alloc->calloc(nullptr, 1, sizeof(struct uud_array)); }
    else
        a = calloc(1, sizeof(struct uud_array));

    if (a == nullptr) return nullptr;

    if (alloc != nullptr) { a->items = alloc->calloc(nullptr, size, sizeof(void *)); }
    else
        a->items = calloc(size, sizeof(void *));

    if (a->items == nullptr)
    {
        if (alloc != nullptr) { alloc->free(nullptr, a); }
        else
            free(a);

        return nullptr;
    }

    a->cap   = size;
    a->alloc = alloc;

    return a;
}

void uud_array_destroy(struct uud_array *a)
{
    if (a == nullptr) return;

    struct uud_alloc *alloc = a->alloc;

    if (alloc != nullptr)
    {
        alloc->free(nullptr, a->items);
        alloc->free(nullptr, a);
    }
    else
    {
        free(a->items);
        free(a);
    }
}

uud_err uud_array_push(struct uud_array *a, void *item)
{
    if (a == nullptr) return UUD_ERR_NULLPTR;

    if (a->count >= a->cap)
    {
        if (a->cap >= UUD_ARRAY_MAX) return UUD_ERR_OUT_OF_BOUNDS;

        uud_usize new_cap  = a->cap << 1;
        uud_usize new_size = sizeof(void *) * new_cap;

        void **tmp = nullptr;

        if (a->alloc != nullptr) { tmp = a->alloc->realloc(nullptr, a->items, new_size); }
        else
        {
            tmp = realloc(a->items, new_size);
        }
        if (tmp == nullptr) return UUD_ERR_ALLOCATION_FAILED;

        a->items = tmp;
        a->cap   = new_cap;
    }

    a->items[a->count++] = item;

    return UUD_OK;
}

void *uud_array_pop_at(struct uud_array *a, uud_usize idx)
{
    if (a == nullptr || idx >= a->count || a->count == 0) return nullptr;

    void *item = a->items[idx];

    // swap with last
    a->items[idx] = a->items[a->count - 1];

    a->items[a->count - 1] = nullptr;
    a->count--;

    return item;
}

void *uud_array_pop(struct uud_array *a)
{ return uud_array_pop_at(a, a->count - 1); }

bool uud_array_has(const struct uud_array *a, void *item)
{
    if (a == nullptr || a->count == 0 || item == nullptr) return false;

    for (uud_usize i = 0; i < a->count; ++i)
    {
        if (a->items[i] == item) return true;
    }

    return false;
}

static bool str_eq(const char *a, uud_usize a_len, const char *b)
{
    if (a == nullptr || b == nullptr) return false;

    uud_usize b_len = strlen(b);

    if (a_len != b_len) return false;
    if (a_len == 0) return true; /* both are empty */

    if (a[0] != b[0]) return false;
    if (a[a_len - 1] != b[b_len - 1]) return false;

    if (a_len <= 2) return true;

    return memcmp(a + 1, b + 1, a_len - 2) == 0;
}

bool uud_array_has_str(const struct uud_array *a, const char *target)
{
    if (a == nullptr || a->count == 0 || target == nullptr) return false;

    uud_usize t_len = strlen(target);

    for (uud_usize i = 0; i < a->count; ++i)
    {
        const char *entry = (const char *) a->items[i];
        if (str_eq(target, t_len, entry)) return true;
    }

    return false;
}
