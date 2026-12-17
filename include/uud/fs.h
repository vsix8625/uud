#pragma once

#include "uud/string.h"

UUD_BEGIN_DECLS

UUD_API UUD_NODISCARD bool       uud_fs_isdir(uud_string path);
UUD_API UUD_NODISCARD bool       uud_fs_isfile(uud_string path);
UUD_API UUD_NODISCARD bool       uud_fs_isdir_cstr(const char *path);
UUD_API UUD_NODISCARD bool       uud_fs_isfile_cstr(const char *path);
UUD_API UUD_NODISCARD bool       uud_fs_isexec(const char *path);
UUD_API UUD_NODISCARD bool       uud_fs_exist(const char *path);
UUD_API UUD_NODISCARD uud_err    uud_fs_mkdir(uud_string path);
UUD_API UUD_NODISCARD uud_err    uud_fs_mkdir_cstr(const char *s);
UUD_API UUD_NODISCARD uud_err    uud_fs_rmrf(const char *s);
UUD_API UUD_NODISCARD uud_err    uud_fs_mv(const char *src, const char *dst);
UUD_API UUD_NODISCARD uud_string uud_fs_getcwd(char *buf, uud_usize cap);
UUD_API UUD_NODISCARD uud_err    uud_fs_which(const char *name, char *out, uud_usize cap);

/* returns: heap allocated buffer, caller should deallocate using free() */
UUD_API UUD_NODISCARD char *uud_fs_realpath(uud_string path);

UUD_END_DECLS
