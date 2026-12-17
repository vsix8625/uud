#include "thread-sync-internal.h"
#include "uud/mutex.h"

uud_err uud_mutex_init(uud_mutex *m)
{
    if (m == nullptr) return UUD_ERR_NULLPTR;
    uud_err e = uud__mutex_init(m);
    return (e != 0) ? e : UUD_OK;
}

uud_err uud_mutex_destroy(uud_mutex *m)
{
    if (m == nullptr) return UUD_ERR_NULLPTR;
    uud_err e = uud__mutex_destroy(m);
    return (e != 0) ? e : UUD_OK;
}

uud_err uud_mutex_lock(uud_mutex *m)
{
    if (m == nullptr) return UUD_ERR_NULLPTR;
    uud_err e = uud__mutex_lock(m);
    return (e != 0) ? e : UUD_OK;
}

uud_err uud_mutex_trylock(uud_mutex *m)
{
    if (m == nullptr) return UUD_ERR_NULLPTR;
    uud_err e = uud__mutex_trylock(m);
    return (e != 0) ? e : UUD_OK;
}

uud_err uud_mutex_unlock(uud_mutex *m)
{
    if (m == nullptr) return UUD_ERR_NULLPTR;
    uud_err e = uud__mutex_unlock(m);
    return (e != 0) ? e : UUD_OK;
}
