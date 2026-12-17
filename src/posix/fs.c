#define _XOPEN_SOURCE 700
#include <ftw.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uud/fs.h"
#include "uud/error.h"

// heap allocated string
char *uud__fs_realpath(uud_string path)
{
    char s[UUD_PATH_MAX];
    uud_string_to_cstr(s, sizeof(s), path);
    return realpath(s, nullptr);
}

bool uud__fs_isdir(const char *path)
{
    struct stat st;
    return (stat(path, &st) == 0) && S_ISDIR(st.st_mode);
}

bool uud__fs_isfile(const char *path)
{
    struct stat st;
    return (stat(path, &st) == 0) && S_ISREG(st.st_mode);
}

bool uud__fs_isexec(const char *path)
{ return (access(path, X_OK) == 0) && uud__fs_isfile(path); }
bool uud__fs_exist(const char *path)
{ return (access(path, F_OK) == 0); }

uud_err uud__fs_mkdir(const char *path)
{
    if (path == nullptr) return UUD_ERR_NULLPTR;
    if (path[0] == UUD_CHAR_NULTERM) return UUD_ERR_STRING_EMPTY;

    if (mkdir(path, 0777) != 0 && errno != EEXIST)
    {
        struct stat st;
        if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) { return UUD_ERR_FS_MKDIR_FAILED; }
    }

    return UUD_OK;
}

static int remove_cb(const char *path, const struct stat *sb, int type, struct FTW *f)
{
    UUD_UNUSED(sb);
    UUD_UNUSED(type);
    UUD_UNUSED(f);

    return remove(path);
}

uud_err uud__fs_rmrf(const char *path)
{
    char        root[UUD_PATH_MAX];
    char        cwd[UUD_PATH_MAX];
    struct stat st;

    if (path == nullptr) return UUD_ERR_NULLPTR;

    if (lstat(path, &st) != 0) return (errno == ENOENT) ? UUD_OK : (uud_err) errno;

    /* a symlink is removed as a link, its target is never touched */
    if (S_ISLNK(st.st_mode)) return (unlink(path) == 0) ? UUD_OK : (uud_err) errno;

    if (realpath(path, root) == nullptr) return (errno == ENOENT) ? UUD_OK : (uud_err) errno;

    if (getcwd(cwd, sizeof(cwd)) == nullptr) return (uud_err) errno;

    uud_usize n       = strlen(root);
    int       is_root = (n == 1 && root[0] == UUD_CHAR_SLASH);
    int       above   = strncmp(cwd, root, n) == 0 &&
                        (is_root || cwd[n] == UUD_CHAR_SLASH || cwd[n] == UUD_CHAR_NULTERM);

    if (above) return (uud_err) EPERM;

    return nftw(root, remove_cb, 64, FTW_DEPTH | FTW_PHYS) == 0 ? UUD_OK : (uud_err) errno;
}

uud_err uud__fs_mv(const char *src, const char *dst)
{ return (rename(src, dst) == 0) ? UUD_OK : (uud_err) errno; }

uud_err uud__fs_getcwd(char *buf, uud_usize cap)
{
    if (buf == nullptr || cap == 0) return UUD_ERR_NULLPTR;

    if (getcwd(buf, cap) == nullptr)
    {
        buf[0] = UUD_CHAR_NULTERM;
        return (uud_err) errno;
    }

    return UUD_OK;
}

static uud_err copy_out(const char *s, char *out, uud_usize cap)
{
    uud_usize n = strlen(s);
    if (n >= cap) return (uud_err) ERANGE;

    memcpy(out, s, n + 1);
    return UUD_OK;
}

uud_err uud__fs_which(const char *name, char *out, uud_usize cap)
{
    out[0] = UUD_CHAR_NULTERM;
    if (name[0] == UUD_CHAR_NULTERM) return UUD_ERR_STRING_EMPTY;

    if (strchr(name, UUD_CHAR_SLASH) != nullptr)
        return uud__fs_isexec(name) ? copy_out(name, out, cap) : (uud_err) ENOENT;

    const char *p = getenv("PATH");
    if (p == nullptr) return (uud_err) ENOENT;

    char tmp[UUD_PATH_MAX];

    while (*p)
    {
        const char *end  = strchr(p, UUD_CHAR_COLON);
        uud_usize   dlen = end ? (uud_usize) (end - p) : strlen(p);

        if (dlen > 0)
        {
            uud_i32 n = snprintf(tmp, sizeof(tmp), "%.*s/%s", (uud_i32) dlen, p, name);

            if (n > 0 && (uud_usize) n < sizeof(tmp) && uud__fs_isexec(tmp))
                return copy_out(tmp, out, cap);
        }

        if (end == nullptr) break;
        p = end + 1;
    }

    return (uud_err) ENOENT;
}
