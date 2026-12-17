#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "uud/process.h"
#include "../process-internal.h"
#include "uud/error.h"
#include "internal-win32.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define UUD__WIN_CMDLINE_MAX 32767 /* CreateProcessW limit, wide characters */

/* same value posix reports for a child ended by SIGKILL (128 + 9) */
#define UUD__WIN_KILL_EXIT_CODE 137

static uud_err map_error(DWORD e)
{
    switch (e)
    {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_INVALID_NAME: return (uud_err) ENOENT;
        case ERROR_ACCESS_DENIED: return (uud_err) EACCES;
        case ERROR_DIRECTORY: return (uud_err) ENOTDIR;
        case ERROR_BAD_EXE_FORMAT: return (uud_err) ENOEXEC;
        case ERROR_NOT_ENOUGH_MEMORY:
        case ERROR_OUTOFMEMORY: return (uud_err) ENOMEM;
        case ERROR_FILENAME_EXCED_RANGE: return (uud_err) ENAMETOOLONG;
        case ERROR_INVALID_HANDLE: return (uud_err) EBADF;
        default: return (uud_err) EIO;
    }
}

uud_err uud__utf8_to_wide_alloc(const char *s, wchar_t **out)
{
    uud_int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, nullptr, 0);
    if (len <= 0) return (uud_err) EILSEQ;

    wchar_t *w = malloc((uud_usize) len * sizeof(*w));
    if (w == nullptr) return UUD_ERR_ALLOCATION_FAILED;

    uud_err e = uud__to_wide(s, w, len);
    if (e != UUD_OK)
    {
        free(w);
        return e;
    }

    *out = w;
    return UUD_OK;
}

static bool put_wchar(wchar_t *buf, uud_usize *len, wchar_t c)
{
    if (*len + 1 >= UUD__WIN_CMDLINE_MAX) return false;
    buf[(*len)++] = c;
    return true;
}

static bool put_arg(wchar_t *buf, uud_usize *len, const wchar_t *arg)
{
    bool quote = arg[0] == L'\0' || wcspbrk(arg, L" \t\n\v\"") != nullptr;

    if (!quote)
    {
        while (*arg != L'\0')
            if (!put_wchar(buf, len, *arg++)) return false;

        return true;
    }

    if (!put_wchar(buf, len, L'"')) return false;

    uud_usize slashes = 0;

    for (; *arg != L'\0'; arg++)
    {
        if (*arg == L'\\') { slashes++; }
        else
        {
            if (*arg == L'"')
            {
                for (uud_usize i = 0; i <= slashes; i++)
                    if (!put_wchar(buf, len, L'\\')) return false;
            }
            slashes = 0;
        }

        if (!put_wchar(buf, len, *arg)) return false;
    }

    for (uud_usize i = 0; i < slashes; i++)
        if (!put_wchar(buf, len, L'\\')) return false;

    return put_wchar(buf, len, L'"');
}

static uud_err build_cmdline(const char *cmd, char **args, wchar_t **out)
{
    wchar_t *line = malloc(UUD__WIN_CMDLINE_MAX * sizeof(*line));
    if (line == nullptr) return UUD_ERR_ALLOCATION_FAILED;

    char *fallback[] = {(char *) cmd, nullptr};
    if (args == nullptr || args[0] == nullptr) args = fallback;

    uud_usize len = 0;
    uud_err   e   = UUD_OK;

    for (uud_usize i = 0; args[i] != nullptr && e == UUD_OK; i++)
    {
        wchar_t *warg = nullptr;

        e = uud__utf8_to_wide_alloc(args[i], &warg);
        if (e != UUD_OK) break;

        if ((i > 0 && !put_wchar(line, &len, L' ')) || !put_arg(line, &len, warg))
            e = (uud_err) E2BIG;

        free(warg);
    }

    if (e != UUD_OK)
    {
        free(line);
        return e;
    }

    line[len] = L'\0';
    *out      = line;
    return UUD_OK;
}

static uud_err resolve_program(const char *cmd, wchar_t *out, DWORD cap)
{
    wchar_t *wcmd = nullptr;

    uud_err e = uud__utf8_to_wide_alloc(cmd, &wcmd);
    if (e != UUD_OK) return e;

    wchar_t *path = nullptr;
    DWORD    n    = 0;

    if (wcspbrk(wcmd, L"\\/:") == nullptr)
    {
        DWORD need = GetEnvironmentVariableW(L"PATH", nullptr, 0);

        path = calloc((uud_usize) need + 1, sizeof(*path));
        if (path == nullptr)
        {
            free(wcmd);
            return UUD_ERR_ALLOCATION_FAILED;
        }

        if (need != 0) GetEnvironmentVariableW(L"PATH", path, need);

        n = SearchPathW(path, wcmd, L".exe", cap, out, nullptr);
    }
    else
    {
        n = GetFullPathNameW(wcmd, cap, out, nullptr);

        /* append .exe when the name as given does not exist */
        if (n != 0 && n + 4 < cap && GetFileAttributesW(out) == INVALID_FILE_ATTRIBUTES)
        {
            wmemcpy(out + n, L".exe", 5);
            n += 4;
        }
    }

    free(path);
    free(wcmd);

    if (n == 0) return (uud_err) ENOENT;
    if (n >= cap) return (uud_err) ENAMETOOLONG;

    /* batch files run through cmd.exe, which has different quoting rules, so
     * arguments could be executed as commands. Refuse them. */
    const wchar_t *dot = wcsrchr(out, L'.');
    if (dot != nullptr && (_wcsicmp(dot, L".bat") == 0 || _wcsicmp(dot, L".cmd") == 0))
        return UUD_ERR_INVALID_ARG;

    return UUD_OK;
}

static uud_err build_env_block(char **envp, wchar_t **out)
{
    uud_usize total = 0;

    for (uud_usize i = 0; envp[i] != nullptr; i++)
    {
        uud_int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, envp[i], -1, nullptr, 0);
        if (len <= 0) return (uud_err) EILSEQ;
        total += (uud_usize) len;
    }

    wchar_t *block = calloc(total + 2, sizeof(*block));
    if (block == nullptr) return UUD_ERR_ALLOCATION_FAILED;

    uud_usize off = 0;

    for (uud_usize i = 0; envp[i] != nullptr; i++)
    {
        uud_int len = MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, envp[i], -1, block + off, (uud_int) (total - off));
        if (len <= 0)
        {
            free(block);
            return (uud_err) EILSEQ;
        }
        off += (uud_usize) len;
    }

    *out = block;
    return UUD_OK;
}

static uud_err open_output(const wchar_t *path, DWORD disposition, HANDLE *out)
{
    SECURITY_ATTRIBUTES sa = {.nLength = sizeof(sa), .bInheritHandle = TRUE};

    HANDLE h = CreateFileW(path,
                           GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE,
                           &sa,
                           disposition,
                           FILE_ATTRIBUTE_NORMAL,
                           nullptr);
    if (h == INVALID_HANDLE_VALUE) return map_error(GetLastError());

    *out = h;
    return UUD_OK;
}

static uud_err open_stdout_file(const char *path, const char *working_dir, HANDLE *out)
{
    wchar_t *wpath = nullptr;

    uud_err e = uud__utf8_to_wide_alloc(path, &wpath);
    if (e != UUD_OK) return e;

    bool absolute =
        wpath[0] == L'\\' || wpath[0] == L'/' || (wpath[0] != L'\0' && wpath[1] == L':');

    if (!absolute && working_dir != nullptr)
    {
        wchar_t *wdir = nullptr;

        e = uud__utf8_to_wide_alloc(working_dir, &wdir);
        if (e == UUD_OK)
        {
            uud_usize dlen = wcslen(wdir);
            uud_usize plen = wcslen(wpath);
            wchar_t  *full = malloc((dlen + plen + 2) * sizeof(*full));

            if (full == nullptr) { e = UUD_ERR_ALLOCATION_FAILED; }
            else
            {
                wmemcpy(full, wdir, dlen);
                full[dlen] = L'\\';
                wmemcpy(full + dlen + 1, wpath, plen + 1);
                free(wpath);
                wpath = full;
            }

            free(wdir);
        }
    }

    if (e == UUD_OK) e = open_output(wpath, CREATE_ALWAYS, out);

    free(wpath);
    return e;
}

static HANDLE dup_std_handle(DWORD which)
{
    HANDLE src = GetStdHandle(which);
    HANDLE dup = nullptr;

    if (src == nullptr || src == INVALID_HANDLE_VALUE) return nullptr;

    if (!DuplicateHandle(
            GetCurrentProcess(), src, GetCurrentProcess(), &dup, 0, TRUE, DUPLICATE_SAME_ACCESS))
        return nullptr;

    return dup;
}

static void close_handle(HANDLE h)
{
    if (h != nullptr && h != INVALID_HANDLE_VALUE) CloseHandle(h);
}

static uud_err create_child(const wchar_t       *program,
                            wchar_t             *cmdline,
                            wchar_t             *env,
                            const wchar_t       *dir,
                            DWORD                flags,
                            HANDLE               std[3],
                            PROCESS_INFORMATION *pi)
{
    HANDLE inherit[3];
    DWORD  count = 0;

    for (uud_int i = 0; i < 3; i++)
    {
        bool seen = std[i] == nullptr;
        for (DWORD j = 0; j < count; j++) seen = seen || inherit[j] == std[i];
        if (!seen) inherit[count++] = std[i];
    }

    STARTUPINFOEXW si = {0};

    si.StartupInfo.cb         = sizeof(si);
    si.StartupInfo.dwFlags    = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput  = std[0];
    si.StartupInfo.hStdOutput = std[1];
    si.StartupInfo.hStdError  = std[2];

    SIZE_T size = 0;

    if (count > 0)
    {
        InitializeProcThreadAttributeList(nullptr, 1, 0, &size);

        si.lpAttributeList = malloc(size);
        if (si.lpAttributeList == nullptr) return UUD_ERR_ALLOCATION_FAILED;

        if (!InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &size))
        {
            uud_err e = map_error(GetLastError());
            free(si.lpAttributeList);
            return e;
        }

        if (!UpdateProcThreadAttribute(si.lpAttributeList,
                                       0,
                                       PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                       inherit,
                                       count * sizeof(inherit[0]),
                                       nullptr,
                                       nullptr))
        {
            uud_err e = map_error(GetLastError());
            DeleteProcThreadAttributeList(si.lpAttributeList);
            free(si.lpAttributeList);
            return e;
        }

        flags |= EXTENDED_STARTUPINFO_PRESENT;
    }

    uud_err e = UUD_OK;

    if (!CreateProcessW(program,
                        cmdline,
                        nullptr,
                        nullptr,
                        count > 0 ? TRUE : FALSE,
                        flags,
                        env,
                        dir,
                        &si.StartupInfo,
                        pi))
        e = map_error(GetLastError());

    if (si.lpAttributeList != nullptr)
    {
        DeleteProcThreadAttributeList(si.lpAttributeList);
        free(si.lpAttributeList);
    }

    return e;
}

uud_err uud__process_spawn(struct uud_process        *proc,
                           const char                *cmd,
                           char                     **args,
                           struct uud_process_config *cfg)
{
    proc->handle    = nullptr;
    proc->pid       = 0;
    proc->read_pipe = INVALID_HANDLE_VALUE;
    proc->exit_code = 0;
    proc->running   = false;

    wchar_t  program[UUD_PATH_MAX];
    wchar_t *cmdline   = nullptr;
    wchar_t *env       = nullptr;
    wchar_t *dir       = nullptr;
    HANDLE   std[3]    = {nullptr, nullptr, nullptr};
    HANDLE   read_pipe = INVALID_HANDLE_VALUE;
    DWORD    flags     = CREATE_UNICODE_ENVIRONMENT;
    uud_u32  opts      = cfg != nullptr ? (uud_u32) cfg->flags : 0;

    uud_err e = resolve_program(cmd, program, UUD_PATH_MAX);
    if (e != UUD_OK) goto cleanup;

    e = build_cmdline(cmd, args, &cmdline);
    if (e != UUD_OK) goto cleanup;

    if (cfg != nullptr && cfg->envp != nullptr)
    {
        e = build_env_block(cfg->envp, &env);
        if (e != UUD_OK) goto cleanup;
    }

    if (cfg != nullptr && cfg->working_dir != nullptr)
    {
        e = uud__utf8_to_wide_alloc(cfg->working_dir, &dir);
        if (e != UUD_OK) goto cleanup;
    }

    std[0] = dup_std_handle(STD_INPUT_HANDLE);

    if (opts & UUD_PROCESS_CAPTURE)
    {
        SECURITY_ATTRIBUTES sa        = {.nLength = sizeof(sa), .bInheritHandle = TRUE};
        HANDLE              write_end = nullptr;

        if (!CreatePipe(&read_pipe, &write_end, &sa, UUD_SIZE_64K))
        {
            e         = map_error(GetLastError());
            read_pipe = INVALID_HANDLE_VALUE;
            goto cleanup;
        }

        std[1] = write_end;
        std[2] = write_end;

        if (!SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0))
        {
            e = map_error(GetLastError());
            goto cleanup;
        }
    }
    else
    {
        if (cfg != nullptr && cfg->stdout_path != nullptr)
        {
            e = open_stdout_file(cfg->stdout_path, cfg->working_dir, &std[1]);
        }
        else if (opts & UUD_PROCESS_SILENT) { e = open_output(L"NUL", OPEN_EXISTING, &std[1]); }
        else
        {
            std[1] = dup_std_handle(STD_OUTPUT_HANDLE);
        }
        if (e != UUD_OK) goto cleanup;

        if (opts & UUD_PROCESS_SILENT)
        {
            e = open_output(L"NUL", OPEN_EXISTING, &std[2]);
            if (e != UUD_OK) goto cleanup;
        }
        else
        {
            std[2] = dup_std_handle(STD_ERROR_HANDLE);
        }
    }

    if (opts & UUD_PROCESS_ASYNC) flags |= CREATE_NEW_PROCESS_GROUP;

    PROCESS_INFORMATION pi = {0};

    e = create_child(program, cmdline, env, dir, flags, std, &pi);
    if (e != UUD_OK) goto cleanup;

    CloseHandle(pi.hThread);

    proc->handle    = pi.hProcess;
    proc->pid       = pi.dwProcessId;
    proc->read_pipe = read_pipe;
    proc->running   = true;
    read_pipe       = INVALID_HANDLE_VALUE;

cleanup:
    close_handle(std[0]);
    close_handle(std[1]);
    if (std[2] != std[1]) close_handle(std[2]);
    close_handle(read_pipe);

    free(cmdline);
    free(env);
    free(dir);
    return e;
}

uud_err uud__process_wait(struct uud_process *proc)
{
    if (!proc->running || proc->handle == nullptr)
    {
        proc->running = false;
        return UUD_OK;
    }

    if (WaitForSingleObject(proc->handle, INFINITE) != WAIT_OBJECT_0)
        return map_error(GetLastError());

    DWORD code = 0;
    if (!GetExitCodeProcess(proc->handle, &code)) return map_error(GetLastError());

    CloseHandle(proc->handle);

    proc->handle    = nullptr;
    proc->exit_code = (uud_int) code;
    proc->running   = false;
    return UUD_OK;
}

uud_err uud__process_kill(struct uud_process *proc)
{
    if (!proc->running) return UUD_OK;

    if (proc->handle == nullptr)
    {
        proc->running = false;
        return UUD_ERR_INVALID_ARG;
    }

    if (!TerminateProcess(proc->handle, UUD__WIN_KILL_EXIT_CODE))
    {
        DWORD err = GetLastError();

        if (WaitForSingleObject(proc->handle, 0) != WAIT_OBJECT_0) return map_error(err);
    }

    return uud__process_wait(proc);
}

uud_err uud__process_output_consume(struct uud_process *proc, uud_sbuf *out)
{
    if (proc->read_pipe == INVALID_HANDLE_VALUE) return (uud_err) EBADF;

    char    tmp[UUD_SIZE_4096];
    DWORD   bytes_read = 0;
    uud_err read_err   = UUD_OK;

    for (;;)
    {
        if (!ReadFile(proc->read_pipe, tmp, sizeof(tmp) - 1, &bytes_read, nullptr))
        {
            DWORD err = GetLastError();

            if (err != ERROR_BROKEN_PIPE) read_err = map_error(err);
            break;
        }

        tmp[bytes_read] = UUD_CHAR_NULTERM;
        uud_string_buf_push(out, "%s", tmp);
    }

    CloseHandle(proc->read_pipe);
    proc->read_pipe = INVALID_HANDLE_VALUE;

    return read_err;
}
