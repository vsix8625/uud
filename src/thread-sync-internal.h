#pragma once

#include "uud/mutex.h"

uud_err uud__mutex_init(uud_mutex *m);
uud_err uud__mutex_destroy(uud_mutex *m);
uud_err uud__mutex_lock(uud_mutex *m);
uud_err uud__mutex_trylock(uud_mutex *m);
uud_err uud__mutex_unlock(uud_mutex *m);
