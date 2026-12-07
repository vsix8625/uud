#pragma once

#include "uud/cpu.h"

struct uud__spinlock
{
    atomic_flag flag;
};

#define UUD__SPINLOCK_INIT {ATOMIC_FLAG_INIT}

static inline void uud__spin_lock(struct uud__spinlock *l)
{
    while (atomic_flag_test_and_set_explicit(&l->flag, memory_order_acquire))
        uud_cpu_relax();
}

static inline void uud__spin_unlock(struct uud__spinlock *l)
{
    atomic_flag_clear_explicit(&l->flag, memory_order_release);
}
