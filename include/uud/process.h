#pragma once

#include "uud/string.h"

UUD_BEGIN_DECLS

typedef enum uud_process_flags
{
    UUD_PROCESS_ZERO = 0,

    UUD_PROCESS_ASYNC   = (1 << 0),
    UUD_PROCESS_SILENT  = (1 << 1),
    UUD_PROCESS_CAPTURE = (1 << 2)
} uud_process_flags;

struct uud_process_config
{
    char **envp;

    const char *working_dir;
    const char *stdout_path;

    uud_process_flags flags;
};

struct uud_process;
struct uud_alloc;
struct uud_process_config;

UUD_API UUD_NODISCARD uud_err uud_process_create(struct uud_process **proc,
                                                 struct uud_alloc    *alloc);

UUD_API void uud_process_destroy(struct uud_process **proc);

UUD_API UUD_NODISCARD uud_err uud_process_spawn(struct uud_process        *proc,
                                                const char                *cmd,
                                                char                     **args,
                                                struct uud_process_config *cfg);

UUD_API UUD_NODISCARD uud_err uud_process_wait(struct uud_process *proc);

UUD_API UUD_NODISCARD uud_err uud_process_output_consume(struct uud_process *proc, uud_sbuf *out);

UUD_API UUD_NODISCARD uud_err uud_process_kill(struct uud_process *proc);

UUD_API UUD_NODISCARD struct uud_process_args *uud_process_args_create(uud_usize cap);
UUD_API void uud_process_args_destroy(struct uud_process_args *argv);
UUD_API void uud_process_args_push(struct uud_process_args *argv, const char *arg);
UUD_API void uud_process_args_set_cmd(struct uud_process_args *argv, const char *cmd);
UUD_API UUD_NODISCARD const char *uud_process_args_get_cmd(struct uud_process_args *argv);
UUD_API UUD_NODISCARD char      **uud_process_args_get(struct uud_process_args *argv);
UUD_API UUD_NODISCARD uud_usize   uud_process_args_get_cap(struct uud_process_args *argv);
UUD_API void                      uud_process_args_debug(struct uud_process_args *argv);

UUD_API UUD_NODISCARD uud_u32 uud_process_get_pid(const struct uud_process *proc);
UUD_API UUD_NODISCARD uud_int uud_process_get_exit_code(const struct uud_process *proc);
UUD_API UUD_NODISCARD bool    uud_process_is_running(const struct uud_process *proc);

UUD_END_DECLS
