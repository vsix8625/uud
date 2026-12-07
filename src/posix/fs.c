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
{
    if (src == nullptr || dst == nullptr) return UUD_ERR_NULLPTR;

    return (rename(src, dst) == 0) ? UUD_OK : (uud_err) errno;
}
