#include "../thread-sync-internal.h"
#include "uud/mutex.h"

uud_err uud__mutex_init(uud_mutex *m)
{
    InitializeCriticalSection(m);
    return UUD_OK;
}

uud_err uud__mutex_destroy(uud_mutex *m)
{
    DeleteCriticalSection(m);
    return UUD_OK;
}

uud_err uud__mutex_lock(uud_mutex *m)
{
    EnterCriticalSection(m);
    return UUD_OK;
}

uud_err uud__mutex_trylock(uud_mutex *m)
{
    TryEnterCriticalSection(m);
    return UUD_OK;
}

uud_err uud__mutex_unlock(uud_mutex *m)
{
    LeaveCriticalSection(m);
    return UUD_OK;
}
