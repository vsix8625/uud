#include "uud/time.h"
#include "internal.h"

#include <inttypes.h>
#include <stdatomic.h>
#include <time.h>

static _Atomic uud_u64 time_start_s = 0;

void uud__time_init(void)
{
    uud_u64 expected = 0;
    atomic_compare_exchange_strong(&time_start_s, &expected, uud_time_monotonic_ns());
}

uud_u64 uud_time_ns(void)
{
    if (0 == atomic_load(&time_start_s)) uud__time_init();
    return uud_time_monotonic_ns() - atomic_load(&time_start_s);
}

uud_u64 uud_time_micro(void)
{
    return uud_time_ns() / 1000ULL;
}

uud_u64 uud_time_ms(void)
{
    return uud_time_ns() / 1000000ULL;
}

uud_f32 uud_time_f32(void)
{
    return (uud_f32) ((uud_f64) uud_time_ns() * 0.000000001);
}

uud_f64 uud_time_f64(void)
{
    return (uud_f64) uud_time_ns() * 0.000000001;
}

void uud_stopwatch_start(struct uud_stopwatch *sw)
{
    if (sw == nullptr) return;

    sw->start = uud_time_ns();
    sw->stop  = 0;
}

void uud_stopwatch_stop(struct uud_stopwatch *sw)
{
    if (sw == nullptr) return;

    sw->stop = uud_time_ns();
}

struct uud_stopwatch uud_stopwatch_begin(void)
{
    struct uud_stopwatch sw;
    uud_stopwatch_start(&sw);
    return sw;
}

uud_u64 uud_stopwatch_ns(struct uud_stopwatch *sw)
{
    if (sw == nullptr) return 0;

    uud_u64 stop = sw->stop ? sw->stop : uud_time_ns();

    return stop - sw->start;
}

uud_string uud_stopwatch_format(struct uud_stopwatch *sw, char *buf, uud_usize cap)
{
    uud_u64 ns = uud_stopwatch_ns(sw);

    uud_f64 d = (uud_f64) ns;

    if (ns < 1000ULL) return uud_string_format(buf, cap, "%" PRIu64 " ns", ns);
    if (ns < 1000000ULL) return uud_string_format(buf, cap, "%.2f us", d / 1e3);
    if (ns < 1000000000ULL) return uud_string_format(buf, cap, "%.2f ms", d / 1e6);
    if (ns < 60000000000ULL) return uud_string_format(buf, cap, "%.3f s", d / 1e9);

    return uud_string_format(buf, cap, "%.2f min", d / 6e10);
}

uud_string uud_time_local_str(char *buf, uud_usize cap, uud_time_format fmt)
{
    if (buf == nullptr || cap == 0) return (uud_string) {0};

    struct tm tm;

    if (!uud__time_localtime(uud_time_epoch_sec(), &tm))
    {
        buf[0] = UUD_CHAR_NULTERM;
        return (uud_string) {0};
    }

    const char *f = "%Y-%m-%d %H:%M:%S";
    switch (fmt)
    {
        case UUD_TIME_FMT_DMY: f = "%d-%m-%Y"; break;
        case UUD_TIME_FMT_MDY: f = "%m-%d-%Y"; break;
        case UUD_TIME_FMT_YMD: f = "%Y-%m-%d"; break;
        case UUD_TIME_FMT_HMS: f = "%H:%M:%S"; break;
        case UUD_TIME_FMT_FILENAME: f = "%Y%m%d_%H%M%S"; break;
        case UUD_TIME_FMT_DATETIME:
        default: break;
    }

    uud_usize n = strftime(buf, cap, f, &tm);

    if (n == 0)
    {
        buf[0] = UUD_CHAR_NULTERM;
        return (uud_string) {0};
    }

    return (uud_string) {.data = buf, .len = n};
}
