#include "uud/time.h"
#include "../internal.h"

#include <time.h>

uud_u64 uud_time_monotonic_ns(void)
{
    struct timespec ts;

    if (0 == clock_gettime(CLOCK_MONOTONIC, &ts))
    {
        if (ts.tv_sec < 0 || ts.tv_nsec < 0) return 0;
        return (uud_u64) ts.tv_sec * 1000000000ULL + (uud_u64) ts.tv_nsec;
    }

    return 0;
}

uud_u64 uud_time_epoch_sec(void)
{
    struct timespec ts;
    if (0 == clock_gettime(CLOCK_REALTIME, &ts)) return (uud_u64) ts.tv_sec;

    return 0;
}

bool uud__time_localtime(uud_u64 epoch_sec, struct tm *out)
{
    time_t t = (time_t) epoch_sec;
    return localtime_r(&t, out) != nullptr;
}
