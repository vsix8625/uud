#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>

#include "uud/fs.h"
#include "uud/error.h"
#include "internal-win32.h"

#include <stdio.h>

static uud_err map_error(DWORD e)
{
    switch (e)
    {
        case ERROR_ALREADY_EXISTS:
        case ERROR_FILE_EXISTS: return (uud_err) EEXIST;
        case ERROR_PATH_NOT_FOUND:
        case ERROR_FILE_NOT_FOUND: return (uud_err) ENOENT;
        case ERROR_ACCESS_DENIED: return (uud_err) EACCES;
        case ERROR_NOT_SAME_DEVICE: return (uud_err) EXDEV;
        case ERROR_SHARING_VIOLATION: return (uud_err) EBUSY;
        default: return (uud_err) EIO;
    }
}

static DWORD get_attrs(const char *path)
{
    wchar_t wpath[UUD_SIZE_256];
    if (!uud__utf8_to_wide(path, wpath, UUD_SIZE_256)) return INVALID_FILE_ATTRIBUTES;

    return GetFileAttributesW(wpath);
}

bool uud__fs_isdir(const char *path)
{
    DWORD a = get_attrs(path);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool uud__fs_isfile(const char *path)
{
    DWORD a = get_attrs(path);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

uud_err uud__fs_mkdir(const char *path)
{
    if (path == nullptr) return UUD_ERR_NULLPTR;
    if (path[0] == UUD_CHAR_NULTERM) return UUD_ERR_STRING_EMPTY;

    wchar_t wpath[UUD_SIZE_256];
    if (!uud__utf8_to_wide(path, wpath, UUD_SIZE_256))
        return (uud_err) (GetLastError() == ERROR_INSUFFICIENT_BUFFER ? ENAMETOOLONG : EINVAL);

    return CreateDirectoryW(wpath, nullptr) ? UUD_OK : (uud_err) map_error(GetLastError());
}

static bool has_exec_ext(const char *path)
{
    const char *dot = strrchr(path, UUD_CHAR_DOT);
    const char *sep = strrchr(path, UUD_CHAR_BACKSLASH);
    const char *fwd = strrchr(path, UUD_CHAR_SLASH);
    if (fwd != nullptr && (sep == nullptr || fwd > sep)) sep = fwd;

    if (dot == nullptr || (sep != nullptr && dot < sep)) return false;

    return _stricmp(dot, ".exe") == 0 || _stricmp(dot, ".com") == 0 || _stricmp(dot, ".bat") == 0 ||
           _stricmp(dot, ".cmd") == 0;
}

bool uud__fs_isexec(const char *path)
{ return uud__fs_isfile(path) && has_exec_ext(path); }
bool uud__fs_exist(const char *path)
{ return get_attrs(path) != INVALID_FILE_ATTRIBUTES; }

// ----------------------------------------------------------------------------------------------------

static uud_err rm_entry(wchar_t *buf, size_t len, DWORD attrs)
{
    SetFileAttributesW(buf, FILE_ATTRIBUTE_NORMAL); /* read-only blocks deletion */

    if (!(attrs & FILE_ATTRIBUTE_DIRECTORY))
        return DeleteFileW(buf) ? UUD_OK : map_error(GetLastError());

    /* directory symlink or junction: remove the link, never walk into it */
    if (attrs & FILE_ATTRIBUTE_REPARSE_POINT)
        return RemoveDirectoryW(buf) ? UUD_OK : map_error(GetLastError());

    if (len + 2 >= UUD__WIN_PATH_MAX) return (uud_err) ENAMETOOLONG;

    buf[len]     = L'\\';
    buf[len + 1] = L'*';
    buf[len + 2] = L'\0';

    WIN32_FIND_DATAW fd;
    HANDLE           h = FindFirstFileW(buf, &fd);
    uud_err          e = UUD_OK;

    if (h == INVALID_HANDLE_VALUE) { e = map_error(GetLastError()); }
    else
    {
        do
        {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;

            size_t nlen = wcslen(fd.cFileName);
            if (len + 1 + nlen >= UUD__WIN_PATH_MAX)
            {
                e = (uud_err) ENAMETOOLONG;
                break;
            }

            buf[len] = L'\\';
            memcpy(buf + len + 1, fd.cFileName, (nlen + 1) * sizeof(wchar_t));

            e = rm_entry(buf, len + 1 + nlen, fd.dwFileAttributes);
            if (e != UUD_OK) break;
        } while (FindNextFileW(h, &fd));

        FindClose(h);
    }

    buf[len] = L'\0';
    if (e != UUD_OK) return e;

    return RemoveDirectoryW(buf) ? UUD_OK : map_error(GetLastError());
}

uud_err uud__fs_rmrf(const char *path)
{
    if (path == nullptr) return UUD_ERR_NULLPTR;

    wchar_t in[UUD__WIN_PATH_MAX];
    wchar_t full[UUD__WIN_PATH_MAX];
    wchar_t cwd[UUD__WIN_PATH_MAX];

    uud_err e = uud__to_wide(path, in, UUD__WIN_PATH_MAX);
    if (e != UUD_OK) return e;

    DWORD n = GetFullPathNameW(in, UUD__WIN_PATH_MAX, full, nullptr);
    if (n == 0 || n >= UUD__WIN_PATH_MAX) return (uud_err) ENAMETOOLONG;

    DWORD attrs = GetFileAttributesW(full);
    if (attrs == INVALID_FILE_ATTRIBUTES)
    {
        DWORD err = GetLastError();
        return (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) ? UUD_OK
                                                                            : map_error(err);
    }

    if (n > 3 && full[n - 1] == L'\\') full[--n] = L'\0';

    DWORD c = GetCurrentDirectoryW(UUD__WIN_PATH_MAX, cwd);
    if (c == 0 || c >= UUD__WIN_PATH_MAX) return (uud_err) EIO;

    if (_wcsnicmp(cwd, full, n) == 0 &&
        (full[n - 1] == L'\\' || cwd[n] == L'\\' || cwd[n] == L'\0'))
        return (uud_err) EPERM;

    return rm_entry(full, n, attrs);
}

// ----------------------------------------------------------------------------------------------------

uud_err uud__fs_mv(const char *src, const char *dst)
{
    if (src == nullptr || dst == nullptr) return UUD_ERR_NULLPTR;

    wchar_t wsrc[UUD_SIZE_256];
    wchar_t wdst[UUD_SIZE_256];

    uud_err e;
    if ((e = uud__to_wide(src, wsrc, UUD_SIZE_256)) != UUD_OK) return e;
    if ((e = uud__to_wide(dst, wdst, UUD_SIZE_256)) != UUD_OK) return e;

    return MoveFileExW(wsrc, wdst, MOVEFILE_REPLACE_EXISTING) ? UUD_OK : map_error(GetLastError());
}

uud_err uud__fs_getcwd(char *buf, uud_usize cap)
{
    if (buf == nullptr || cap == 0) return UUD_ERR_NULLPTR;

    buf[0] = UUD_CHAR_NULTERM;

    wchar_t w[UUD__WIN_PATH_MAX];

    if (_wgetcwd(w, UUD__WIN_PATH_MAX) == nullptr) return (uud_err) errno;

    uud_int n = (cap > INT32_MAX) ? INT32_MAX : (uud_int) cap;

    if (!uud__wide_to_utf8(w, buf, n))
    {
        DWORD e = GetLastError();
        buf[0]  = UUD_CHAR_NULTERM;
        return (uud_err) (e == ERROR_INSUFFICIENT_BUFFER ? ERANGE : EILSEQ);
    }

    return UUD_OK;
}

// ----------------------------------------------------------------------------------------------------

static const wchar_t *k_exts[] = {L".exe", L".com", L".bat", L".cmd"};

static bool probe(const wchar_t *dir, size_t dlen, const wchar_t *wname, bool has_ext, wchar_t *res)
{
    size_t nlen  = wcslen(wname);
    size_t nexts = has_ext ? 1 : 4;

    for (size_t i = 0; i < nexts; i++)
    {
        const wchar_t *ext  = has_ext ? L"" : k_exts[i];
        size_t         elen = wcslen(ext);
        size_t         off  = 0;

        if (dlen + 1 + nlen + elen >= UUD__WIN_PATH_MAX) continue;

        if (dlen > 0)
        {
            memcpy(res, dir, dlen * sizeof(wchar_t));
            res[dlen] = L'\\';
            off       = dlen + 1;
        }
        memcpy(res + off, wname, nlen * sizeof(wchar_t));
        memcpy(res + off + nlen, ext, (elen + 1) * sizeof(wchar_t));

        DWORD a = GetFileAttributesW(res);
        if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) return true;
    }
    return false;
}

uud_err uud__fs_which(const char *name, char *out, uud_usize cap)
{
    out[0] = UUD_CHAR_NULTERM;
    if (name[0] == UUD_CHAR_NULTERM) return UUD_ERR_STRING_EMPTY;

    wchar_t wname[UUD__WIN_PATH_MAX];
    wchar_t res[UUD__WIN_PATH_MAX];

    uud_err e = uud__to_wide(name, wname, UUD__WIN_PATH_MAX);
    if (e != UUD_OK) return e;

    bool has_ext = has_exec_ext(name);
    bool found   = false;

    if (wcspbrk(wname, L"\\/") != nullptr) { found = probe(nullptr, 0, wname, has_ext, res); }
    else
    {
        const wchar_t *p = _wgetenv(L"PATH");

        while (p != nullptr && *p && !found)
        {
            const wchar_t *end  = wcschr(p, L';');
            uud_usize      dlen = end ? (uud_usize) (end - p) : wcslen(p);

            if (dlen > 0) found = probe(p, dlen, wname, has_ext, res);

            if (end == nullptr) break;
            p = end + 1;
        }
    }

    if (!found) return (uud_err) ENOENT;

    uud_int n = (cap > INT32_MAX) ? INT32_MAX : (uud_int) cap;

    if (!uud__wide_to_utf8(res, out, n))
    {
        out[0] = UUD_CHAR_NULTERM;
        return (uud_err) ERANGE;
    }

    return UUD_OK;
}

// ----------------------------------------------------------------------------------------------------

char *uud__fs_realpath(uud_string path)
{
    char s[UUD_PATH_MAX];
    uud_string_to_cstr(s, sizeof(s), path);

    wchar_t wpath[UUD_SIZE_256];
    if (!uud__utf8_to_wide(s, wpath, UUD_SIZE_256)) return nullptr;

    HANDLE h = CreateFileW(wpath,
                           0,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr,
                           OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS,
                           nullptr);

    if (h == INVALID_HANDLE_VALUE) return nullptr;

    DWORD size = GetFinalPathNameByHandleW(h, nullptr, 0, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);

    if (size == 0)
    {
        CloseHandle(h);
        return nullptr;
    }

    wchar_t *resolved = malloc((size + 1) * sizeof(wchar_t));
    if (resolved == nullptr)
    {
        CloseHandle(h);
        return nullptr;
    }

    DWORD len =
        GetFinalPathNameByHandleW(h, resolved, size + 1, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);

    CloseHandle(h);

    if (len == 0 || len > size)
    {
        free(resolved);
        return nullptr;
    }

    uud_int utf8_size = WideCharToMultiByte(
        CP_UTF8, WC_ERR_INVALID_CHARS, resolved, -1, nullptr, 0, nullptr, nullptr);

    if (utf8_size == 0)
    {
        free(resolved);
        return nullptr;
    }

    char *result = malloc((uud_usize) utf8_size);
    if (result == nullptr)
    {
        free(resolved);
        return nullptr;
    }

    wchar_t *resolved_path = resolved;
    if (wcsncmp(resolved_path, L"\\\\?\\", 4) == 0) resolved_path += 4;

    if (WideCharToMultiByte(CP_UTF8,
                            WC_ERR_INVALID_CHARS,
                            resolved_path,
                            -1,
                            result,
                            utf8_size,
                            nullptr,
                            nullptr) == 0)
    {
        free(resolved);
        free(result);
        return nullptr;
    }

    free(resolved);
    return result;
}
