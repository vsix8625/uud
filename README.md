# uud

Named after the quark composition of a proton (**u**p, **u**p, **d**own).

A C library. It uses C23 internally, and its public headers are safe to
include from C99 and C++.

> **Status:** early development. The API may change.

## Modules

| Header         | Provides                                             |
|----------------|------------------------------------------------------|
| `uud/alloc.h`  | Allocator interface                                  |
| `uud/error.h`  | Error codes (`uud_err`) and `uud_strerror`           |
| `uud/string.h` | String views and `uud_string`                        |
| `uud/time.h`   | Stopwatch, local time, epoch seconds                 |
| `uud/log.h`    | Logger with levels and optional timestamps           |
| `uud/sys.h`    | System values (page size, open limits) and RAM usage |
| `uud/init.h`   | Library initialization                               |
| `uud/types.h`  | Fixed-width type names                               |

`uud/linux/memstat.h` is an allocator that is available on Linux only.

## Platforms

| Platform              | State                                          |
|-----------------------|------------------------------------------------|
| Linux                 | Main development platform                      |
| Windows (MinGW-w64)   | Early; cross-compiled on Linux, run under Wine |
| Windows (MSVC)        | Not tested                                     |
| macOS                 | Not ported yet                                 |

## Building

uud is built with Storm-Knell (`sk`), configured by the
`Stormfile`:

```sh
sk strike
# or for Windows targets
sk strike --set=win32
```

The Windows targets need `mingw-w64-gcc`, plus `wine` to run the binaries.

When using the **static** library on Windows, define `UUD_STATIC` while
compiling your own code too.

### With CMake

CMake 3.21 or newer. Each variant gets its own build directory.

```sh
# Linux, static
cmake -S . -B cmake-build
cmake --build cmake-build

# Linux, shared
cmake -S . -B cmake-build-shared -DBUILD_SHARED_LIBS=ON
cmake --build cmake-build-shared

# Windows, static (MinGW-w64 cross build)
cmake -S . -B cmake-build-win -DCMAKE_SYSTEM_NAME=Windows \
      -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc
cmake --build cmake-build-win

# Windows, DLL
cmake -S . -B cmake-build-win-dll -DBUILD_SHARED_LIBS=ON \
      -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc
cmake --build cmake-build-win-dll
```

Tests (Linux):

```sh
cmake -S . -B cmake-build -DCMAKE_BUILD_TYPE=Debug -DUUD_TESTS=ON
cmake --build cmake-build
ctest --test-dir cmake-build
```

Other options: `-DUUD_WERROR=ON` treats warnings as errors.

## Example

```c
#include <uud.h>

int main(void)
{
    struct uud_log_ctx *ctx = uud_log_ctx_create();
    if (ctx == NULL) return 1;

    uud_log_ctx_set_level(ctx, UUD_LOG_LEVEL_INFO);
    uud_log_ctx_set_logtime(ctx, UUD_LOG_TIME);

    uud_log(ctx, UUD_LOG_LEVEL_INFO, "RAM available: %llu bytes",
            (unsigned long long) uud_ram_available());

    uud_log_ctx_destroy(&ctx); /* also sets ctx to NULL */
    return 0;
}
```

## Layout

```
include/uud.h    umbrella header
include/uud/     public headers
src/             portable code and internal.h
src/posix/       POSIX implementations
src/linux/       Linux-only code
src/win32/       Windows implementations
src/macos/       reserved
```

## Short type names

The prefixed names (`uud_i32`, `uud_u64`, ...) are always available. If you
also want the short names (`i32`, `u64`, ...), opt in by defining
`UUD_SHORT_TYPES` **before the first uud include**:

```c
#define UUD_SHORT_TYPES
#include <uud.h>

i32 n = 101;
```

Better still, define it once for the whole project in your build:

```sh
cc -DUUD_SHORT_TYPES ...
```

The short names are plain typedefs of the prefixed ones, so `i32`, `uud_i32`
and `int32_t` are the same type and can be mixed freely. Without the opt-in,
the short names are not defined and cannot clash with other libraries.

### Already included `uud.h` without the macro?

`uud/types.h` can be included a second time to add the short names:

```c
#include <uud.h>
#define UUD_SHORT_TYPES
#include <uud/types.h>
```

This only works with `uud/types.h`. The umbrella header `uud.h` uses
`#pragma once` and is only processed once.

## Adding a type

All types come from one list in `uud/types.h`. Add a line to `UUD_TYPE_LIST`
and both the prefixed and the short name are generated:

```c
X(u16, uint16_t)
```

## Conventions

- Public names start with `uud_`, internal ones with `uud__`.
- Library code always uses the prefixed type names (`uud_i32`), never `i32`, so
  it compiles whether or not the opt-in is set.
- Functions that write into a caller's buffer NUL-terminate it. String views are
  never assumed to be NUL-terminated.
- Mutating functions take pointers. Destroy functions take a pointer to the
  caller's pointer and set it to `NULL`.
- Platform code sits behind functions declared in `src/internal.h`.