#pragma once

#include <stdarg.h>

#include "uud/string.h"
#include "uud/log.h"
#include "uud/sys.h"

struct tm;
struct uud_sys;

#define UUD_LOG_FD_STDOUT 1
#define UUD_LOG_FD_STDERR 2

/* ------------------------------------------------------------------ */
/* Portable: implemented once (src/\*.c).                              */
/* ------------------------------------------------------------------ */

uud_err uud__vlog(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, va_list args);

/* ------------------------------------------------------------------ */
/* every platform (posix/, win32/, ...) must implement ALL of these.  */
/* ------------------------------------------------------------------ */

/* time: thread-safe local time breakdown. false on failure. */
bool uud__time_localtime(uud_u64 epoch_sec, struct tm *out);

/* log: true if fd (UUD_LOG_FD_STDOUT/STDERR) is an interactive terminal. */
bool uud__log_is_tty(uud_int fd);

/* log: write all n bytes to fd. Returns UUD_OK, or an errno-style value
 * (positive, below UUD_ERR_BASE) so uud_strerror can explain it. */
uud_err uud__log_write(uud_int fd, const char *p, uud_usize n);

/* sys */
uud_u64 uud__sysconf(uud_sysconf_type type);

uud_u64 uud__ram_available(void);

uud_err uud__fs_mkdir(const char *path);

bool uud__fs_isdir(const char *path);
bool uud__fs_isfile(const char *path);

bool    uud__fs_access(const char *path, uud_u32 mode);
bool    uud__fs_isexec(const char *path);
bool    uud__fs_exist(const char *path);
uud_err uud__fs_rmrf(const char *path);
uud_err uud__fs_mv(const char *src, const char *dst);
uud_err uud__fs_getcwd(char *buf, uud_usize cap);
uud_err uud__fs_which(const char *name, char *out, uud_usize cap);
char   *uud__fs_realpath(uud_string path);

struct uud_arena;

struct uud_arena *uud__arena_create(const char *name, uud_usize cap);
void              uud__arena_destroy(struct uud_arena *a);
void              uud__arena_release(struct uud_arena *a);
void              uud__arena_set_used(struct uud_arena *a, uud_usize used);
void              uud__arena_set_base(struct uud_arena *a, void *base);
bool              uud__arena_commit(void *base, uud_usize size);

// ----------------------------------------------------------------------------------------------------

bool        uud__sys_find_self(void);
const char *uud__sys_get_self(void);
