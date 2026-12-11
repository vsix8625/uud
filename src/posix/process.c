#include "uud/process.h"
#include "../process-internal.h"
#include "uud/error.h"

#include <errno.h>

#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

uud_err uud__process_spawn(struct uud_process        *proc,
                           const char                *cmd,
                           char                     **args,
                           struct uud_process_config *cfg)
{
    posix_spawn_file_actions_t actions;
    posix_spawnattr_t          attr;

    posix_spawn_file_actions_init(&actions);
    posix_spawnattr_init(&attr);

    proc->handle    = 0;
    proc->pid       = 0;
    proc->read_pipe = -1;
    proc->exit_code = 0;
    proc->running   = false;

    pid_t   pid       = -1;
    uud_int err       = 0;
    uud_int pipe_read = -1;

    if (cfg != nullptr)
    {
        if (cfg->working_dir != nullptr)
        {
            err = posix_spawn_file_actions_addchdir_np(&actions, cfg->working_dir);

            if (err != 0) goto cleanup;
        }

        if (cfg->flags & UUD_PROCESS_CAPTURE)
        {
            uud_int pipefds[2] = {-1, -1};
            if (pipe(pipefds) != 0)
            {
                err = errno;
                goto cleanup;
            }

            pid = fork();

            if (pid < 0)
            {
                err = errno;
                close(pipefds[0]);
                close(pipefds[1]);
                goto cleanup;
            }

            if (pid == 0)
            {
                close(pipefds[0]);
                if (dup2(pipefds[1], STDOUT_FILENO) < 0 || dup2(pipefds[1], STDERR_FILENO) < 0)
                {
                    close(pipefds[1]);
                    _exit(127);
                }
                close(pipefds[1]);

                execvp(cmd, args);
                _exit(errno == ENOENT ? 127 : 126);  // error exit
            }

            close(pipefds[1]);
            pipe_read = pipefds[0];
            goto done;
        }

        else if (cfg->stdout_path != nullptr)
        {
            err = posix_spawn_file_actions_addopen(
                &actions, STDOUT_FILENO, cfg->stdout_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);

            if (err != 0) goto cleanup;
        }

        if (cfg->flags & UUD_PROCESS_SILENT)
        {
            if (cfg->stdout_path == nullptr)
            {
                err = posix_spawn_file_actions_addopen(
                    &actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0644);

                if (err != 0) goto cleanup;
            }

            err = posix_spawn_file_actions_addopen(
                &actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0644);
            if (err != 0) goto cleanup;
        }

        if (cfg->flags & UUD_PROCESS_ASYNC)
        {
            err = posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSID);
            if (err != 0) goto cleanup;
        }
    }

    char *const *envp = (cfg != nullptr && cfg->envp != nullptr) ? cfg->envp : environ;

    err = posix_spawn(&proc->pid, cmd, &actions, &attr, args, envp);
    if (err != 0) goto cleanup;

done:
    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attr);

    proc->handle    = (uud_handle) pid;
    proc->pid       = (uud_pid) pid;
    proc->read_pipe = (uud_pipe) pipe_read;
    proc->running   = true;
    return UUD_OK;

cleanup:
    if (pipe_read != -1) close(pipe_read);
    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attr);
    return (uud_err) err;
}

uud_err uud__process_wait(struct uud_process *proc)
{
    if (!proc->running || proc->pid <= 0)
    {
        proc->running = false;
        return UUD_OK;
    }

    uud_int status = 0;
    pid_t   res;

    do { res = waitpid(proc->pid, &status, 0); } while (res < 0 && errno == EINTR);

    if (res < 0) return (uud_err) errno;

    if (WIFEXITED(status)) { proc->exit_code = WEXITSTATUS(status); }
    else if (WIFSIGNALED(status)) { proc->exit_code = (128 + WTERMSIG(status)); }
    else
        proc->exit_code = -1;

    proc->running = false;
    return UUD_OK;
}

uud_err uud__process_kill(struct uud_process *proc)
{
    if (!proc->running) return UUD_OK;

    if (proc->pid <= 0)
    {
        proc->running = false;
        return UUD_ERR_INVALID_ARG;
    }

    if (kill(proc->pid, SIGKILL) != 0)
    {
        uud_int err = errno;
        if (err == ESRCH)
        {
            proc->running = false;
            return UUD_OK;
        }
        return (uud_err) err;
    }

    proc->running = false;
    return UUD_OK;
}

uud_err uud__process_output_consume(struct uud_process *proc, uud_sbuf *out)
{
    char     tmp[UUD_SIZE_4096];
    uud_long bytes_read;

    while ((bytes_read = read(proc->read_pipe, tmp, sizeof(tmp) - 1)) > 0)
    {
        tmp[bytes_read] = UUD_CHAR_NULTERM;
        uud_string_buf_push(out, "%s", tmp);
    }

    uud_err read_err = (bytes_read < 0) ? (uud_err) errno : UUD_OK;

    close(proc->read_pipe);
    proc->read_pipe = -1;

    return read_err;
}
