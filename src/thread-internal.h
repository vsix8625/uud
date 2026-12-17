#pragma once

#include <stdatomic.h>

#if defined(_WIN32)
    #include <windows.h>
typedef HANDLE uud__thread_handle;
typedef DWORD  uud__thread_id;
#else
    #include <pthread.h>
typedef pthread_t uud__thread_handle;
typedef pthread_t uud__thread_id;
#endif

typedef void *(*uud_thread_fn)(void *arg);

typedef enum uud_thread_state
{
    UUD_THREAD_CREATED,
    UUD_THREAD_RUNNING,
    UUD_THREAD_FINISHED,
} uud_thread_state;

// initial struct
struct uud_thread
{
    uud_thread_fn fn;

    uud__thread_handle handle;
    uud__thread_id     id;
    atomic_int         state;
    atomic_bool        detached;
};
