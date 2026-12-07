#pragma once

#include "uud/string.h"

UUD_BEGIN_DECLS

typedef enum
{
    UUD_FS_EXISTS = 0,
    UUD_FS_READ   = 1,
    UUD_FS_WRITE  = 2,
    UUD_FS_EXEC   = 4,
} udd_fs_acces;

UUD_API UUD_NODISCARD bool    uud_fs_isdir(uud_string path);
UUD_API UUD_NODISCARD bool    uud_fs_isfile(uud_string path);
UUD_API UUD_NODISCARD bool    uud_fs_isdir_cstr(const char *path);
UUD_API UUD_NODISCARD bool    uud_fs_isfile_cstr(const char *path);
UUD_API UUD_NODISCARD bool    uud_fs_isexec(const char *path);
UUD_API UUD_NODISCARD bool    uud_fs_exist(const char *path);
UUD_API UUD_NODISCARD uud_err uud_fs_mkdir(uud_string path);
UUD_API UUD_NODISCARD uud_err uud_fs_mkdir_cstr(const char *s);
UUD_API UUD_NODISCARD uud_err uud_fs_rmrf(const char *s);
UUD_API UUD_NODISCARD uud_err uud_fs_mv(const char *src, const char *dst);

UUD_END_DECLS
