#include "uud/arena.h"
#include "uud/sys.h"
#include "uud/error.h"
#include "../internal.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <sys/mman.h>

#define PAGE_SIZE_HUGE 0x00200000 /* 2MB huge pages */

static atomic_long g_pagesize = 0;

struct uud_arena *uud__arena_create(const char *name, uud_usize cap)
{
    uud_u64 page_size = (uud_u64) atomic_load_explicit(&g_pagesize, memory_order_acquire);

    if (page_size == 0)
    {
        uud_u64 page_size_sys = uud_sysconf(UUD_SYSCONF_PAGESIZE);
        if (page_size_sys > 0)
        {
            atomic_store_explicit(&g_pagesize, (long) page_size_sys, memory_order_release);
            page_size = page_size_sys;
        }
    }

    cap = uud_nxtpow2(cap);

    uud_usize alignment = (uud_usize) page_size;

    if (cap >= PAGE_SIZE_HUGE) alignment = PAGE_SIZE_HUGE;

    cap = uud_align_up(cap, alignment);

    struct uud_arena *a = calloc(1, uud_arena_struct_size());
    if (a == nullptr)
    {
        uud_set_error(UUD_ERR_ALLOCATION_FAILED);
        return nullptr;
    }

    // zero hint
    void *ptr = mmap(0, cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (ptr == MAP_FAILED)
    {
        free(a);
        uud_set_error(UUD_ERR_MAP_FAILED);
        return nullptr;
    }

    if (alignment == PAGE_SIZE_HUGE) madvise(ptr, cap, MADV_HUGEPAGE);

    uud__arena_set_base(a, ptr);
    uud__arena_set_used(a, 0);
    uud_arena_set_name(a, name);
    uud_arena_set_cap(a, cap);

    return a;
}

void uud__arena_destroy(struct uud_arena *a)
{
    if (a == nullptr) return;

    void     *base = uud_arena_get_base(a);
    uud_usize cap  = uud_arena_get_capacity(a);

    if (base != nullptr)
    {
        if (munmap(base, cap) != 0) return;

        uud__arena_set_base(a, nullptr);
    }

    free(a);
}

void uud__arena_release(struct uud_arena *a)
{
    if (a == nullptr) return;

    uud_usize used = uud_arena_get_used(a);
    void     *base = uud_arena_get_base(a);

    if (used == 0) return;

    madvise(base, used, MADV_DONTNEED);

    uud__arena_set_used(a, 0);
}

bool uud__arena_commit(void *base, uud_usize size)
{
    UUD_UNUSED(base);
    UUD_UNUSED(size);
    return true;
}
