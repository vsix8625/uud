#include "process-internal.h"
#include "uud/error.h"
#include "uud/alloc.h"

#include <stdio.h>
#include <stdlib.h>

struct uud_process_args
{
    char      cmd[UUD_PATH_MAX];
    char    **args;
    uud_usize cap, index;
};

#define UUD_MAX_ARGS 2048

struct uud_process_args *uud_process_args_create(uud_usize cap)
{
    if (cap == 0 || cap >= UUD_MAX_ARGS)
    {
        uud_set_error(UUD_ERR_INVALID_ARG);
        return nullptr;
    }

    struct uud_process_args *argv = calloc(1, sizeof(struct uud_process_args));

    if (argv == nullptr)
    {
        uud_set_error(UUD_ERR_ALLOCATION_FAILED);
        return argv;
    }

    uud_usize nullcap = cap + 1;
    char    **args    = calloc(nullcap, sizeof(char *));

    if (args == nullptr)
    {
        free(argv);
        uud_set_error(UUD_ERR_ALLOCATION_FAILED);
        return nullptr;
    }

    argv->args  = args;
    argv->cap   = nullcap;
    argv->index = 0;

    return argv;
}

void uud_process_args_destroy(struct uud_process_args *argv)
{
    if (argv == nullptr) return;

    if (argv->args)
    {
        free(argv->args);
        argv->args  = nullptr;
        argv->cap   = 0;
        argv->index = 0;
    }

    free(argv);
}

void uud_process_args_push(struct uud_process_args *argv, char *arg)
{
    if (argv == nullptr || arg == nullptr) return;

    // cannot push more than capacity
    if (argv->index + 1 >= argv->cap) return;

    argv->args[argv->index++] = arg;
    argv->args[argv->index]   = nullptr;
}

void uud_process_args_set_cmd(struct uud_process_args *argv, const char *cmd)
{
    if (argv == nullptr || cmd == nullptr) return;

    if (cmd[0] == UUD_CHAR_NULTERM)
    {
        uud_set_error(UUD_ERR_STRING_EMPTY);
        return;
    }

    uud_int written = snprintf(argv->cmd, sizeof(argv->cmd), "%s", cmd);

    if (written < 0 || (uud_usize) written >= sizeof(argv->cmd))
    {
        uud_set_error(UUD_ERR_TRUNCATED);
        return;
    }

    argv->args[0]           = argv->cmd;
    argv->index             = 1;
    argv->args[argv->index] = nullptr;
}

const char *uud_process_args_get_cmd(struct uud_process_args *argv)
{ return argv != nullptr ? argv->cmd : nullptr; }

char **uud_process_args_get(struct uud_process_args *argv)
{ return argv != nullptr && argv->args != nullptr ? argv->args : nullptr; }

uud_usize uud_process_args_get_cap(struct uud_process_args *argv)
{ return argv != nullptr ? argv->cap : 0; }

void uud_process_args_debug(struct uud_process_args *argv)
{
    if (argv == nullptr) return;

    fprintf(stderr, "address: %p\n", argv);
    for (uud_usize i = 0; i < argv->cap; i++)
    {
        char *arg = argv->args[i] != nullptr ? argv->args[i] : "nullptr";

        fprintf(stderr, "         %s: %llu) %s\n", __func__, (unsigned long long) i, arg);
    }
}

//----------------------------------------------------------------------------------------------------

uud_err uud_process_create(struct uud_process **proc, struct uud_alloc *alloc)
{
    if (proc == nullptr) return UUD_ERR_NULLPTR;

    struct uud_process *p = nullptr;

    if (alloc != nullptr && alloc->calloc != nullptr) { p = alloc->calloc(nullptr, 1, sizeof(*p)); }
    else
    {
        p = calloc(1, sizeof(*p));
    }
    if (p == nullptr) return UUD_ERR_ALLOCATION_FAILED;

    p->alloc     = alloc;
    p->read_pipe = (uud_pipe) -1;
    p->running   = false;
    *proc        = p;

    return UUD_OK;
}

void uud_process_destroy(struct uud_process **proc)
{
    if (proc == nullptr || *proc == nullptr) return;

    struct uud_process *p     = *proc;
    struct uud_alloc   *alloc = p->alloc;

    if (alloc != nullptr && alloc->free != nullptr) { alloc->free(nullptr, p); }
    else
    {
        free(p);
    }

    *proc = nullptr;
}

uud_err uud_process_spawn(struct uud_process        *proc,
                          const char                *cmd,
                          char                     **args,
                          struct uud_process_config *cfg)
{
    if (proc == nullptr || cmd == nullptr) return UUD_ERR_NULLPTR;

    return uud__process_spawn(proc, cmd, args, cfg);
}

uud_err uud_process_wait(struct uud_process *proc)
{
    if (proc == nullptr) return UUD_ERR_NULLPTR;

    return uud__process_wait(proc);
}

uud_err uud_process_kill(struct uud_process *proc)
{
    if (proc == nullptr) return UUD_ERR_NULLPTR;

    return uud__process_kill(proc);
}

uud_err uud_process_output_consume(struct uud_process *proc, uud_sbuf *out)
{
    if (proc == nullptr || out == nullptr || out->data == nullptr) return UUD_ERR_NULLPTR;

    return uud__process_output_consume(proc, out);
}

struct uud_process
{
    uud_handle handle;
    uud_pid    pid;
    uud_pipe   read_pipe;
    uud_int    exit_code;
    bool       running;

    struct uud_alloc *alloc;
};

uud_pid uud_process_get_pid(struct uud_process *proc)
{ return proc != nullptr ? proc->pid : 0; }

uud_int uud_process_get_exit_code(struct uud_process *proc)
{ return proc != nullptr ? proc->exit_code : -1; }

bool uud_process_is_running(const struct uud_process *proc)
{ return proc != nullptr && proc->running; }
