#include "uud/linux/memstat.h"

#include <stdlib.h>
#include <malloc.h>

static uud_usize size_of(void *p)
{
    return p != nullptr ? malloc_usable_size(p) : 0;
}

static void account(struct uud_memstat *m, uud_usize old_sz, uud_usize new_sz)
{
    m->live_bytes = m->live_bytes - old_sz + new_sz;
    if (m->live_bytes > m->peak_bytes) m->peak_bytes = m->live_bytes;
}

static void *ms_alloc(void *ctx, uud_usize n)
{
    struct uud_memstat *m = ctx;

    void *p = malloc(n);
    if (p == nullptr) return nullptr;

    m->live++;
    m->total_allocs++;
    account(m, 0, size_of(p));
    return p;
}

static void *ms_calloc(void *ctx, uud_usize n, uud_usize sz)
{
    struct uud_memstat *m = ctx;

    void *p = calloc(n, sz);
    if (p == nullptr) return nullptr;

    m->live++;
    m->total_allocs++;
    account(m, 0, size_of(p));
    return p;
}

static void *ms_realloc(void *ctx, void *p, uud_usize n)
{
    struct uud_memstat *m = ctx;

    uud_usize old = size_of(p);

    void *q = realloc(p, n);
    if (q == nullptr) return nullptr;

    /* count q as new allocation */
    if (p == nullptr)
    {
        m->live++;
        m->total_allocs++;
    }

    account(m, old, size_of(q));
    return q;
}

static void ms_free(void *ctx, void *p)
{
    struct uud_memstat *m = ctx;
    if (p == nullptr) return;

    uud_usize old = size_of(p); /* read before free */
    m->live--;
    account(m, old, 0);
    free(p);
}

struct uud_alloc uud_memstat_alloc(struct uud_memstat *m)
{
    if (m == nullptr)
    {
        return *uud_default_alloc();
    }

    return (struct uud_alloc) {ms_alloc, ms_calloc, ms_realloc, ms_free, m};
}
