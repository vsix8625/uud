# UUD API Reference

**Version:** 0.5.6

> Automatically generated from public headers.

## Public API

### Types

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

### `uud/mutex.h`

```c
typedef CRITICAL_SECTION   uud_mutex;

typedef CONDITION_VARIABLE uud_cond;

typedef pthread_mutex_t uud_mutex;

typedef pthread_cond_t  uud_cond;
```

### `uud/process.h`

```c
typedef enum uud_process_flags
{
    UUD_PROCESS_ZERO = 0,

    UUD_PROCESS_ASYNC   = (1 << 0),
    UUD_PROCESS_SILENT  = (1 << 1),
    UUD_PROCESS_CAPTURE = (1 << 2)
} uud_process_flags;
```

### `uud/string.h`

```c
typedef struct uud_string_s
{
    char     *data;
    uud_usize len;
} uud_string;

typedef struct uud_sbuf_s
{
    char     *data;
    uud_usize offset, cap;
} uud_sbuf;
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
    UUD_SYSCONF_NPROC_ONLN,
    UUD_SYSCONF_LEVEL1_DCACHE_LINESIZE,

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

### `uud/arena.h`

```c
UUD_API void uud_arena_set_cap(struct uud_arena *a, uud_usize cap);

UUD_API void uud_arena_set_name(struct uud_arena *a, const char *name);

UUD_API UUD_NODISCARD void       *uud_arena_get_base(struct uud_arena *a);

UUD_API UUD_NODISCARD uud_usize   uud_arena_get_capacity(struct uud_arena *a);

UUD_API UUD_NODISCARD uud_usize   uud_arena_get_used(struct uud_arena *a);

UUD_API UUD_NODISCARD const char *uud_arena_get_name(struct uud_arena *a);

UUD_API UUD_NODISCARD uud_usize uud_arena_struct_size(void);

UUD_API UUD_NODISCARD struct uud_arena *uud_arena_create(const char *name, uud_usize cap);

UUD_API void uud_arena_destroy(struct uud_arena *a);

UUD_API UUD_NODISCARD void *uud_arena_alloca(struct uud_arena *a, uud_usize size, uud_usize align);

UUD_API UUD_NODISCARD void *uud_arena_alloc(struct uud_arena *a, uud_usize size);

UUD_API UUD_NODISCARD void *uud_arena_calloc(struct uud_arena *a, uud_usize size);

UUD_API void                uud_arena_reset(struct uud_arena *a);

UUD_API void                uud_arena_release(struct uud_arena *a);
```

### `uud/array.h`

```c
UUD_API UUD_NODISCARD struct uud_array *uud_array_create(uud_usize size, struct uud_alloc *alloc);

UUD_API void                            uud_array_destroy(struct uud_array *arr);

UUD_API UUD_NODISCARD uud_err           uud_array_push(struct uud_array *ar, void *item);

UUD_API UUD_NODISCARD void             *uud_array_pop_at(struct uud_array *a, uud_usize idx);

UUD_API UUD_NODISCARD void             *uud_array_pop(struct uud_array *a);

UUD_API UUD_NODISCARD bool uud_array_has(const struct uud_array *a, void *item);

UUD_API UUD_NODISCARD bool uud_array_has_str(const struct uud_array *a, const char *target);
```

### `uud/error.h`

```c
UUD_API const char *uud_strerror(uud_err e);

UUD_API UUD_NODISCARD uud_err uud_get_error(void);

UUD_API void uud_set_error(uud_err e);

UUD_API void uud_clear_error(void);
```

### `uud/fs.h`

```c
UUD_API UUD_NODISCARD bool       uud_fs_isdir(uud_string path);

UUD_API UUD_NODISCARD bool       uud_fs_isfile(uud_string path);

UUD_API UUD_NODISCARD bool       uud_fs_isexec(const char *path);

UUD_API UUD_NODISCARD bool       uud_fs_exist(const char *path);

UUD_API UUD_NODISCARD uud_err    uud_fs_mkdir(uud_string path);

UUD_API uud_err                  uud_fs_rmrf(const char *s);

UUD_API uud_err                  uud_fs_mv(const char *src, const char *dst);

UUD_API UUD_NODISCARD uud_string uud_fs_getcwd(char *buf, uud_usize cap);

UUD_API UUD_NODISCARD uud_err    uud_fs_which(const char *name, char *out, uud_usize cap);

UUD_API UUD_NODISCARD char *uud_fs_realpath(uud_string path);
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

UUD_API uud_err uud_puts(const char *s);
```

### `uud/mutex.h`

```c
UUD_API uud_err uud_mutex_init(uud_mutex *m);

UUD_API uud_err uud_mutex_destroy(uud_mutex *m);

UUD_API uud_err uud_mutex_lock(uud_mutex *m);

UUD_API uud_err uud_mutex_unlock(uud_mutex *m);

UUD_API uud_err uud_mutex_trylock(uud_mutex *m);
```

### `uud/path.h`

```c
UUD_API UUD_NODISCARD char *uud_path_join(uud_string a, uud_string b, const char delim);

UUD_API UUD_NODISCARD char *uud_path_normalize(uud_string path, const char delim);

UUD_API UUD_NODISCARD char *uud_path_normalize_native(uud_string path);
```

### `uud/process.h`

```c
UUD_API UUD_NODISCARD uud_err uud_process_create(struct uud_process **proc,
                                                 struct uud_alloc    *alloc);

UUD_API void uud_process_destroy(struct uud_process **proc);

UUD_API UUD_NODISCARD uud_err uud_process_spawn(struct uud_process        *proc,
                                                const char                *cmd,
                                                char                     **args,
                                                struct uud_process_config *cfg);

UUD_API UUD_NODISCARD uud_err uud_process_wait(struct uud_process *proc);

UUD_API UUD_NODISCARD uud_err uud_process_output_consume(struct uud_process *proc, uud_sbuf *out);

UUD_API UUD_NODISCARD uud_err uud_process_kill(struct uud_process *proc);

UUD_API UUD_NODISCARD struct uud_process_args *uud_process_args_create(uud_usize cap);

UUD_API void uud_process_args_destroy(struct uud_process_args *argv);

UUD_API void uud_process_args_push(struct uud_process_args *argv, const char *arg);

UUD_API void uud_process_args_set_cmd(struct uud_process_args *argv, const char *cmd);

UUD_API UUD_NODISCARD const char *uud_process_args_get_cmd(struct uud_process_args *argv);

UUD_API UUD_NODISCARD char      **uud_process_args_get(struct uud_process_args *argv);

UUD_API UUD_NODISCARD uud_usize   uud_process_args_get_cap(struct uud_process_args *argv);

UUD_API void                      uud_process_args_debug(struct uud_process_args *argv);

UUD_API UUD_NODISCARD uud_u32 uud_process_get_pid(const struct uud_process *proc);

UUD_API UUD_NODISCARD uud_int uud_process_get_exit_code(const struct uud_process *proc);

UUD_API UUD_NODISCARD bool    uud_process_is_running(const struct uud_process *proc);
```

### `uud/string.h`

```c
UUD_API void uud_string_print(uud_string s);

UUD_API UUD_NODISCARD uud_string uud_string_format(char *buf, uud_usize cap, const char *fmt, ...);

UUD_API UUD_NODISCARD uud_string uud_string_concat(char      *buf,
                                                   uud_usize  cap,
                                                   uud_string a,
                                                   uud_string b);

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

UUD_API UUD_NODISCARD uud_sbuf uud_string_buf_set(char *buf, uud_usize cap);

UUD_API void uud_string_buf_push(uud_sbuf *sbuf, const char *fmt, ...) UUD_PRINTF(2, 3);
```

### `uud/sys.h`

```c
UUD_API UUD_NODISCARD uud_u64 uud_sysconf(uud_sysconf_type type);

UUD_API UUD_NODISCARD uud_u64 uud_ram_total(void);

UUD_API UUD_NODISCARD uud_u64 uud_ram_available(void);

UUD_API UUD_NODISCARD uud_u64 uud_ram_used(void);

UUD_API UUD_NODISCARD bool        uud_sys_find_self(void);

UUD_API UUD_NODISCARD const char *uud_sys_get_self(void);
```

### `uud/time.h`

```c
UUD_API void uud_time_start(void);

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
- `uud/arena.h`
- `uud/array.h`
- `uud/build-info.h`
- `uud/cpu.h`
- `uud/error.h`
- `uud/fs.h`
- `uud/linux/memstat.h` (Linux)
- `uud/log.h`
- `uud/mutex.h`
- `uud/path.h`
- `uud/process.h`
- `uud/string.h`
- `uud/sys.h`
- `uud/time.h`
- `uud/types.h`
- `uud.h`
