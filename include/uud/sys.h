#pragma once

#include "uud/types.h"

UUD_BEGIN_DECLS

#define UUD_FOPEN_MAX       16
#define UUD_NPROC_FALLBACK  1
#define UUD_DCACHE_FALLBACK 64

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

UUD_API UUD_NODISCARD uud_u64 uud_sysconf(uud_sysconf_type type);

UUD_API UUD_NODISCARD uud_u64 uud_ram_total(void);

UUD_API UUD_NODISCARD uud_u64 uud_ram_available(void);

UUD_API UUD_NODISCARD uud_u64 uud_ram_used(void);

UUD_API UUD_NODISCARD bool        uud_sys_find_self(void);
UUD_API UUD_NODISCARD const char *uud_sys_get_self(void);

UUD_END_DECLS
