# uud

Named after the quark composition of a proton (**u**p, **u**p, **d**own).

> **Status:** early development. Only `uud/types.h` exists so far; 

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

- Library code always uses the prefixed names (`uud_i32`), never `i32`, so it
  compiles whether or not the opt-in is set.
