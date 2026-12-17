#pragma once

#include "uud/error.h"

UUD_BEGIN_DECLS

#if defined(_WIN32)
    #include <windows.h>
typedef CRITICAL_SECTION   uud_mutex;
typedef CONDITION_VARIABLE uud_cond;
#else
    #include <pthread.h>
typedef pthread_mutex_t uud_mutex;
typedef pthread_cond_t  uud_cond;
#endif

// can ignore the return

UUD_API uud_err uud_mutex_init(uud_mutex *m);
UUD_API uud_err uud_mutex_destroy(uud_mutex *m);
UUD_API uud_err uud_mutex_lock(uud_mutex *m);
UUD_API uud_err uud_mutex_unlock(uud_mutex *m);
UUD_API uud_err uud_mutex_trylock(uud_mutex *m);

UUD_END_DECLS
