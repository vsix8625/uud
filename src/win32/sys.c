#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

#include "../internal.h"
#include "internal-win32.h"

#define UUD__WIN32_CRT_FD_MAX 8192

static uud_u64 uud__page_size(void)
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (uud_u64) si.dwPageSize;
}

static uud_u64 dcache_linesize(void)
{
    DWORD len = 0;

    GetLogicalProcessorInformation(nullptr, &len);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || len == 0) return 0;

    SYSTEM_LOGICAL_PROCESSOR_INFORMATION *info = malloc(len);
    if (info == nullptr) return 0;

    uud_u64 line = 0;

    if (GetLogicalProcessorInformation(info, &len))
    {
        DWORD n = (DWORD) (len / sizeof *info);

        for (DWORD i = 0; i < n; i++)
        {
            if (info[i].Relationship == RelationCache && info[i].Cache.Level == 1 &&
                (info[i].Cache.Type == CacheData || info[i].Cache.Type == CacheUnified))
            {
                line = info[i].Cache.LineSize;
                break;
            }
        }
    }

    free(info);
    return line;
}

uud_u64 uud__sysconf(uud_sysconf_type type)
{
    MEMORYSTATUSEX ms = {.dwLength = sizeof ms};

    switch (type)
    {
        case UUD_SYSCONF_LEVEL1_DCACHE_LINESIZE:
        {
            uud_u64 l = dcache_linesize();
            return l ? l : UUD_DCACHE_FALLBACK;
        }
        case UUD_SYSCONF_NPROC_ONLN:
        {
            DWORD n = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
            return n ? n : UUD_NPROC_FALLBACK;
        }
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

static char      self[UUD_PATH_MAX];
static bool      self_found = false;
static INIT_ONCE self_once  = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK find_self_once(PINIT_ONCE once, PVOID param, PVOID *ctx)
{
    UUD_UNUSED(once);
    UUD_UNUSED(param);
    UUD_UNUSED(ctx);

    wchar_t wpath[UUD_PATH_MAX];
    uud_u32 wcap = (uud_u32) (sizeof(wpath) / sizeof(wpath[0]));
    uud_u32 n    = GetModuleFileNameW(nullptr, wpath, wcap);
    if (n == 0 || (n == wcap && GetLastError() == ERROR_INSUFFICIENT_BUFFER))
    {
        self[0]    = UUD_CHAR_NULTERM;
        self_found = false;
        return TRUE;
    }

    uud_i32 utf8_len = uud__wide_to_utf8(wpath, self, (uud_i32) sizeof(self));
    if (utf8_len <= 0)
    {
        self[0]    = UUD_CHAR_NULTERM;
        self_found = false;
        return TRUE;
    }

    self_found = true;
    return TRUE;
}

bool uud__sys_find_self(void)
{
    InitOnceExecuteOnce(&self_once, find_self_once, nullptr, nullptr);
    return self_found;
}

const char *uud__sys_get_self(void)
{
    if (self[0] == UUD_CHAR_NULTERM) return UUD_NULL_STRING;
    return self;
}
