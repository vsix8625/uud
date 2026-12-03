#include "../internal.h"
#include <unistd.h>

uud_u64 uud__sysconf(uud_sysconf_type type)
{
    if (type == UUD_SYSCONF_NONE || type > UUD_SYSCONF_LAST) return 0;

    uud_i64 rs = 0;

    switch (type)
    {
        case UUD_SYSCONF_STREAM_MAX:
            rs = sysconf(_SC_STREAM_MAX);
            return (rs <= 0) ? UUD_FOPEN_MAX : (uud_u64) rs;
        case UUD_SYSCONF_OPEN_MAX:
            rs = sysconf(_SC_OPEN_MAX);
            return (rs <= 0) ? UUD_SIZE_256 : (uud_u64) rs;
        case UUD_SYSCONF_PAGESIZE:
            rs = sysconf(_SC_PAGESIZE);
            return (rs <= 0) ? UUD_SIZE_4096 : (uud_u64) rs;
        case UUD_SYSCONF_VERSION:
            rs = sysconf(_SC_VERSION);
            return (rs <= 0) ? UUD_SYSCONF_NONE : (uud_u64) rs;
        case UUD_SYSCONF_2VERSION:
            rs = sysconf(_SC_2_VERSION);
            return (rs <= 0) ? UUD_SYSCONF_NONE : (uud_u64) rs;
        case UUD_SYSCONF_PHYS_PAGES:
            rs = sysconf(_SC_PHYS_PAGES);
            return (rs <= 0) ? UUD_SYSCONF_NONE : (uud_u64) rs;
        case UUD_SYSCONF_AVPHYS_PAGES:
            rs = sysconf(_SC_AVPHYS_PAGES);
            return (rs <= 0) ? UUD_SYSCONF_NONE : (uud_u64) rs;
        default: return UUD_SYSCONF_NONE;
    }
}
