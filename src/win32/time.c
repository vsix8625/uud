#include "uud/time.h"
#include "../internal.h"

#include <windows.h>
#include <time.h>

uud_u64 uud_time_monotonic_ns(void)
{
    static uud_u64 freq_s = 0; /* counts per second, fixed at boot */

    if (freq_s == 0)
    {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        freq_s = (uud_u64) f.QuadPart;
    }

    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);

    uud_u64 ticks = (uud_u64) c.QuadPart;
    uud_u64 sec   = ticks / freq_s;
    uud_u64 rem   = ticks % freq_s;

    return sec * 1000000000ULL + (rem * 1000000000ULL) / freq_s;
}

bool uud__time_localtime(uud_u64 epoch_sec, struct tm *out)
{
    time_t t = (time_t) epoch_sec;
    return 0 == localtime_s(out, &t);
}

uud_u64 uud_time_epoch_sec(void)
{
    __time64_t t = _time64(nullptr);
    return (t < 0) ? 0 : (uud_u64) t;
}
