#include "uud/arena.h"
#include "uud/error.h"
#include "uud/sys.h"
#include "../internal.h"

#include <windows.h>
#include <stdatomic.h>

#define PAGE_SIZE_HUGE 0x00200000 /* 2MB huge pages */

static atomic_long g_pagesize = 0;

bool uud__arena_commit(void *base, uud_usize size)
{ return VirtualAlloc(base, size, MEM_COMMIT, PAGE_READWRITE) != nullptr; }

struct uud_arena *uud__arena_create(const char *name, uud_usize cap)
{
    if (name == nullptr || name[0] == UUD_CHAR_NULTERM) name = "uud-arena";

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

    void *ptr = VirtualAlloc(nullptr, cap, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

    if (ptr == nullptr)
    {
        free(a);
        uud_set_error(UUD_ERR_MAP_FAILED);
        return nullptr;
    }

    uud__arena_set_base(a, ptr);
    uud_arena_set_name(a, name);
    uud_arena_set_cap(a, cap);
    uud__arena_set_used(a, 0);

    return a;
}

void uud__arena_destroy(struct uud_arena *a)
{
    if (a == nullptr) return;

    void *base = uud_arena_get_base(a);

    if (base != nullptr)
    {
        if (!VirtualFree(base, 0, MEM_RELEASE))
        {
            uud_set_error(UUD_ERR_MAP_FAILED);
            return;
        }

        uud__arena_set_base(a, nullptr);
    }

    free(a);
}

void uud__arena_release(struct uud_arena *a)
{
    if (a == nullptr) return;

    void     *base = uud_arena_get_base(a);
    uud_usize cap  = uud_arena_get_capacity(a);

    if (!VirtualFree(base, cap, MEM_DECOMMIT)) return;

    uud__arena_set_used(a, 0);
}
