#include "uud/init.h"
#include "uud/error.h"
#include "internal.h"

#include <stdatomic.h>

static atomic_int uud_initialized = 0;

static_assert(sizeof(void *) == 8);  // std=c23

uud_err uud_init(void)
{
    uud_i32 expected = 0;
    if (!atomic_compare_exchange_strong(&uud_initialized, &expected, 1)) return UUD_OK;

    uud__time_init();

    atomic_store(&uud_initialized, 1);
    return UUD_OK;
}

void uud_quit(void)
{
    atomic_store(&uud_initialized, 0);
}
