# UUD API Reference

**Version:** 0.3.0

> Automatically generated from public headers.

## Public API

### Types

### `uud/fs.h`

```c
typedef enum
{
    UUD_FS_EXISTS = 0,
    UUD_FS_READ   = 1,
    UUD_FS_WRITE  = 2,
    UUD_FS_EXEC   = 4,
} udd_fs_acces;
```

### `uud/log.h`

```c
typedef enum
{
    UUD_LOG_LEVEL_SILENT = 0,
    UUD_LOG_LEVEL_RAW,
    UUD_LOG_LEVEL_ERROR,
    UUD_LOG_LEVEL_WARN,
    UUD_LOG_LEVEL_INFO,
    UUD_LOG_LEVEL_DEBUG,

    UUD_LOG_LEVEL_LAST,
} uud_log_level;

typedef enum
{
    UUD_LOG_NO_TIME = 0,
    UUD_LOG_TIME
} uud_log_time;
```

### `uud/string.h`

```c
typedef struct uud_string_s
{
    char     *data;
    uud_usize len;
} uud_string;
```

### `uud/sys.h`

```c
typedef enum
{
    UUD_SYSCONF_NONE = 0,
    UUD_SYSCONF_STREAM_MAX,
    UUD_SYSCONF_OPEN_MAX,
    UUD_SYSCONF_PAGESIZE,
    UUD_SYSCONF_VERSION,
    UUD_SYSCONF_2_VERSION,
    UUD_SYSCONF_PHYS_PAGES,
    UUD_SYSCONF_AVPHYS_PAGES,

    UUD_SYSCONF_LAST
} uud_sysconf_type;
```

### `uud/time.h`

```c
typedef enum
{
    UUD_TIME_FMT_DATETIME,  // 2026-07-12 18:45:57
    UUD_TIME_FMT_DMY,       // 12-07-2026 (Euro / UK / DD-MM-YYYY)
    UUD_TIME_FMT_MDY,       // 07-12-2026 (US / MM-DD-YYYY)
    UUD_TIME_FMT_YMD,       // 2026-07-12
    UUD_TIME_FMT_HMS,       // 18:45:57
    UUD_TIME_FMT_FILENAME,  // 20260712_184557
} uud_time_format;
```

### `uud/types.h`

```c
typedef uud_i32 uud_err;
```

### Functions

### `uud/alloc.h`

```c
UUD_API UUD_NODISCARD const struct uud_alloc *uud_default_alloc(void);
```

### `uud/error.h`

```c
UUD_API const char *uud_strerror(uud_err e);
```

### `uud/fs.h`

```c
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
```

### `uud/init.h`

```c
UUD_API UUD_NODISCARD uud_err uud_init(void);

UUD_API void uud_quit(void);
```

### `uud/log.h`

```c
UUD_API void uud_log_ctx_set_level(struct uud_log_ctx *ctx, uud_log_level level);

UUD_API void uud_log_ctx_set_logtime(struct uud_log_ctx *ctx, uud_log_time log_time);

UUD_API UUD_NODISCARD bool          uud_log_ctx_active(struct uud_log_ctx *ctx);

UUD_API UUD_NODISCARD uud_log_level uud_log_ctx_get_level(struct uud_log_ctx *ctx);

UUD_API UUD_NODISCARD uud_log_time  uud_log_ctx_get_logtime(struct uud_log_ctx *ctx);

UUD_API UUD_NODISCARD const struct uud_alloc *uud_log_ctx_get_allocptr(struct uud_log_ctx *ctx);

UUD_API UUD_NODISCARD struct uud_log_ctx *uud_log_ctx_create(void);

UUD_API void uud_log_ctx_destroy(struct uud_log_ctx **pctx);

UUD_API void uud_log(struct uud_log_ctx *ctx, uud_log_level level, const char *fmt, ...)
    UUD_PRINTF(3, 4);
```

### `uud/string.h`

```c
UUD_API void uud_string_print(uud_string s);

UUD_API UUD_NODISCARD uud_string uud_string_format(char *buf, uud_usize cap, const char *fmt, ...);

UUD_API UUD_NODISCARD uud_string uud_string_slice(uud_string s, uud_usize start, uud_usize len);

UUD_API UUD_NODISCARD uud_string uud_string_trim(uud_string s);

UUD_API UUD_NODISCARD uud_string uud_string_trim_left(uud_string s);

UUD_API UUD_NODISCARD uud_string uud_string_trim_right(uud_string s);

UUD_API UUD_NODISCARD bool uud_string_eq(uud_string a, uud_string b);

UUD_API UUD_NODISCARD bool uud_string_starts_with(uud_string s, uud_string prefix);

UUD_API UUD_NODISCARD bool uud_string_ends_with(uud_string s, uud_string suffix);

UUD_API UUD_NODISCARD bool uud_string_find(uud_string s, uud_string needle, uud_usize *pos);

UUD_API UUD_NODISCARD bool uud_string_find_char(uud_string s, char c, uud_usize *pos);

UUD_API uud_string uud_string_chop_left(uud_string *s, uud_usize n);

UUD_API uud_string uud_string_chop_right(uud_string *s, uud_usize n);

UUD_API uud_string uud_string_chop_by_char(uud_string *s, char delim);

UUD_API uud_string uud_string_to_cstr(char *buf, uud_usize cap, uud_string s);

UUD_API UUD_NODISCARD uud_string uud_string_from_cstr(const char *s);
```

### `uud/sys.h`

```c
UUD_API UUD_NODISCARD uud_u64 uud_sysconf(uud_sysconf_type type);

UUD_API UUD_NODISCARD uud_u64 uud_ram_total(void);

UUD_API UUD_NODISCARD uud_u64 uud_ram_available(void);

UUD_API UUD_NODISCARD uud_u64 uud_ram_used(void);
```

### `uud/time.h`

```c
UUD_API UUD_NODISCARD uud_u64 uud_time_monotonic_ns(void);

UUD_API UUD_NODISCARD uud_u64 uud_time_ns(void);

UUD_API UUD_NODISCARD uud_u64 uud_time_micro(void);

UUD_API UUD_NODISCARD uud_u64 uud_time_ms(void);

UUD_API UUD_NODISCARD uud_f32 uud_time_f32(void);

UUD_API UUD_NODISCARD uud_f64 uud_time_f64(void);

UUD_API UUD_NODISCARD uud_u64 uud_time_epoch_sec(void);

UUD_API UUD_NODISCARD uud_string uud_stopwatch_format(struct uud_stopwatch *sw,
                                                      char                 *buf,
                                                      uud_usize             cap);

UUD_API UUD_NODISCARD uud_string uud_time_local_str(char *buf, uud_usize cap, uud_time_format fmt);

UUD_API void uud_stopwatch_start(struct uud_stopwatch *sw);

UUD_API void uud_stopwatch_stop(struct uud_stopwatch *sw);

UUD_API UUD_NODISCARD struct uud_stopwatch uud_stopwatch_begin(void);

UUD_API UUD_NODISCARD uud_u64 uud_stopwatch_ns(struct uud_stopwatch *sw);
```

## Platform-specific API

### Linux

## Linux API

### Types

### Functions

### `uud/linux/memstat.h`

```c
UUD_API UUD_NODISCARD struct uud_alloc uud_memstat_alloc(struct uud_memstat *m);
```

## Header Index

- `uud/alloc.h`
- `uud/api.h`
- `uud/build-info.h`
- `uud/cpu.h`
- `uud/error.h`
- `uud/fs.h`
- `uud/init.h`
- `uud/linux/memstat.h` (Linux)
- `uud/log.h`
- `uud/string.h`
- `uud/sys.h`
- `uud/time.h`
- `uud/types.h`
- `uud.h`
