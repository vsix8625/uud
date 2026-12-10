#include "../internal.h"
#include "internal-posix.h"
#include <unistd.h>

static uud_u64 query(uud_i32 name, uud_u64 fallback)
{
    if (name < 0) return fallback;

    uud_i64 rs = sysconf(name);
    return (rs <= 0) ? fallback : (uud_u64) rs;
}

uud_u64 uud__sysconf(uud_sysconf_type type)
{
    switch (type)
    {
        case UUD_SYSCONF_LEVEL1_DCACHE_LINESIZE:
            return query(UUD__SC_LEVEL1_DCACHE_LINESIZE, UUD_DCACHE_FALLBACK);
        case UUD_SYSCONF_NPROC_ONLN: return query(UUD__SC_NPROC_ONLN, UUD_NPROC_FALLBACK);
        case UUD_SYSCONF_STREAM_MAX: return query(UUD__SC_STREAM_MAX, UUD_FOPEN_MAX);
        case UUD_SYSCONF_OPEN_MAX: return query(UUD__SC_OPEN_MAX, UUD_SIZE_256);
        case UUD_SYSCONF_PAGESIZE: return query(UUD__SC_PAGESIZE, UUD_SIZE_4096);
        case UUD_SYSCONF_VERSION: return query(UUD__SC_VERSION, 0);
        case UUD_SYSCONF_2_VERSION: return query(UUD__SC_2_VERSION, 0);
        case UUD_SYSCONF_PHYS_PAGES: return query(UUD__SC_PHYS_PAGES, 0);
        case UUD_SYSCONF_AVPHYS_PAGES: return query(UUD__SC_AVPHYS_PAGES, 0);
        default: return 0;
    }
}
