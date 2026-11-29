#include <stdatomic.h>
#include "uud/init.h"
#include "uud/error.h"

static atomic_int uud_initialized = 0;

static bool is_initialized(void)
{
    return atomic_load(&uud_initialized);
}

uud_err uud_init(void)
{
    if (is_initialized())
    {
        return UUD_ERR_LIB_NOT_INITIALIZED;
    }

    atomic_store(&uud_initialized, 1);

    return UUD_OK;
}

void uud_quit(void)
{
    atomic_store(&uud_initialized, 0);
}
