#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

#include "../internal.h"

#define UUD__WIN32_CRT_FD_MAX 8192

static uud_u64 uud__page_size(void)
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (uud_u64) si.dwPageSize;
}

uud_u64 uud__sysconf(uud_sysconf_type type)
{
    MEMORYSTATUSEX ms = {.dwLength = sizeof ms};

    switch (type)
    {
        case UUD_SYSCONF_STREAM_MAX:
        {
            int n = _getmaxstdio();
            return (n <= 0) ? UUD_FOPEN_MAX : (uud_u64) n;
        }
        case UUD_SYSCONF_OPEN_MAX: return UUD__WIN32_CRT_FD_MAX;
        case UUD_SYSCONF_PAGESIZE: return uud__page_size();
        case UUD_SYSCONF_PHYS_PAGES:
            if (!GlobalMemoryStatusEx(&ms)) return 0;
            return ms.ullTotalPhys / uud__page_size();
        case UUD_SYSCONF_AVPHYS_PAGES:
            if (!GlobalMemoryStatusEx(&ms)) return 0;
            return ms.ullAvailPhys / uud__page_size();
        case UUD_SYSCONF_VERSION:
        case UUD_SYSCONF_2_VERSION:
        default: return 0;
    }
}

uud_u64 uud__ram_available(void)
{
    MEMORYSTATUSEX ms = {.dwLength = sizeof ms};
    if (!GlobalMemoryStatusEx(&ms)) return 0;
    return (uud_u64) ms.ullAvailPhys;
}
