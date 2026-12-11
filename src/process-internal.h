#pragma once

#include "uud/string.h"

#if defined(_WIN32)
    #include <windows.h>
typedef HANDLE uud_handle;
typedef DWORD  uud_pid;
typedef HANDLE uud_pipe;
#else
    #include <spawn.h>
typedef pid_t   uud_handle;
typedef pid_t   uud_pid;
typedef uud_int uud_pipe;
#endif

struct uud_alloc;
struct uud_process_config;

struct uud_process
{
    uud_handle handle;
    uud_pid    pid;
    uud_pipe   read_pipe;
    uud_int    exit_code;
    bool       running;

    struct uud_alloc *alloc;
};

uud_err uud__process_spawn(struct uud_process        *proc,
                           const char                *cmd,
                           char                     **args,
                           struct uud_process_config *cfg);

uud_err uud__process_wait(struct uud_process *proc);

uud_err uud__process_kill(struct uud_process *proc);

uud_err uud__process_output_consume(struct uud_process *proc, uud_sbuf *out);
