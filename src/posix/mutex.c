#include "../thread-sync-internal.h"
#include "uud/mutex.h"

// callers nullcheck

uud_err uud__mutex_init(uud_mutex *m)
{ return (uud_err) pthread_mutex_init(m, nullptr); }

uud_err uud__mutex_destroy(uud_mutex *m)
{ return (uud_err) pthread_mutex_destroy(m); }

uud_err uud__mutex_lock(uud_mutex *m)
{ return (uud_err) pthread_mutex_lock(m); }

uud_err uud__mutex_trylock(uud_mutex *m)
{ return (uud_err) pthread_mutex_trylock(m); }

uud_err uud__mutex_unlock(uud_mutex *m)
{ return (uud_err) pthread_mutex_unlock(m); }
