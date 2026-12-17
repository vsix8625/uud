#include "uud/fs.h"
#include "uud/string.h"
#include "uud/error.h"
#include "internal.h"

#include <string.h>
#include <errno.h>

uud_string uud_fs_getcwd(char *buf, uud_usize cap)
{
    if (uud__fs_getcwd(buf, cap) != UUD_OK) return (uud_string) {0};
    return uud_string_from_cstr(buf);
}

bool uud_fs_isdir(uud_string path)
{
    if (path.data == nullptr || path.len == 0) return false;

    char       tmp[UUD_PATH_MAX];
    uud_string v = uud_string_to_cstr(tmp, sizeof(tmp), path);
    if (v.len != path.len) return false;

    return uud__fs_isdir(tmp);
}

bool uud_fs_isfile(uud_string path)
{
    if (path.data == nullptr || path.len == 0) return false;

    char       tmp[UUD_PATH_MAX];
    uud_string v = uud_string_to_cstr(tmp, sizeof(tmp), path);
    if (v.len != path.len) return false;

    return uud__fs_isfile(tmp);
}

bool uud_fs_isdir_cstr(const char *path)
{
    if (path == nullptr) return false;
    return uud__fs_isdir(path);
}

bool uud_fs_isfile_cstr(const char *path)
{
    if (path == nullptr) return false;
    return uud__fs_isfile(path);
}

bool uud_fs_isexec(const char *path)
{
    if (path == nullptr) return false;
    return uud__fs_isexec(path);
}

bool uud_fs_exist(const char *path)
{
    if (path == nullptr) return false;
    return uud__fs_exist(path);
}

static uud_usize trim_seps(char *tmp, uud_usize n)
{
    while (n > 1 && !(n == 3 && tmp[1] == ':') &&
           (tmp[n - 1] == UUD_CHAR_SLASH || tmp[n - 1] == UUD_CHAR_BACKSLASH))
        tmp[--n] = UUD_CHAR_NULTERM;
    return n;
}

uud_err uud_fs_mkdir(uud_string path)
{
    if (path.data == nullptr) return UUD_ERR_NULLPTR;
    if (path.len == 0) return UUD_ERR_STRING_EMPTY;

    char      tmp[UUD_PATH_MAX];
    uud_usize len = path.len;
    if (len >= sizeof(tmp)) return UUD_ERR_PATH_TOO_LONG;

    memcpy(tmp, path.data, len);
    tmp[len] = UUD_CHAR_NULTERM;

    len = trim_seps(tmp, len);

    char *p = tmp;

    if (tmp[0] == UUD_CHAR_SLASH || tmp[0] == UUD_CHAR_BACKSLASH) p = tmp + 1;

    for (; *p; p++)
    {
        if (*p == UUD_CHAR_SLASH || *p == UUD_CHAR_BACKSLASH)
        {
            char backup = *p;

            *p = UUD_CHAR_NULTERM;

            uud_usize prefix_len = (uud_usize) (p - tmp);

            if (prefix_len > 0)
            {
                uud_err e = uud__fs_mkdir(tmp);
                if (e != UUD_OK && e != (uud_err) EEXIST) return e;
            }

            *p = backup;
        }
    }

    return uud__fs_mkdir(tmp);
}

uud_err uud_fs_mkdir_cstr(const char *path)
{ return uud_fs_mkdir(uud_string_from_cstr(path)); }

uud_err uud_fs_rmrf(const char *path)
{
    if (path == nullptr) return UUD_ERR_NULLPTR;

    uud_usize n = strlen(path);
    if (n == 0) return UUD_ERR_STRING_EMPTY;
    if (n >= UUD_PATH_MAX) return UUD_ERR_PATH_TOO_LONG;

    char tmp[UUD_PATH_MAX];
    memcpy(tmp, path, n + 1);

    while (n > 1 && (tmp[n - 1] == UUD_CHAR_SLASH || tmp[n - 1] == UUD_CHAR_BACKSLASH))
        tmp[--n] = UUD_CHAR_NULTERM;

    return uud__fs_rmrf(tmp);
}

uud_err uud_fs_mv(const char *src, const char *dst)
{
    if (src == nullptr || dst == nullptr) return UUD_ERR_NULLPTR;
    return uud__fs_mv(src, dst);
}

// ----------------------------------------------------------------------------------------------------

uud_err uud_fs_which(const char *name, char *out, uud_usize cap)
{
    if (name == nullptr || out == nullptr || cap == 0) return UUD_ERR_NULLPTR;

    return uud__fs_which(name, out, cap);
}

char *uud_fs_realpath(uud_string path)
{
    if (path.data == nullptr || path.len == 0) return nullptr;

    return uud__fs_realpath(path);
}
