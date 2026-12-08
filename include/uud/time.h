#pragma once

#include "uud/string.h"

UUD_BEGIN_DECLS

struct uud_stopwatch
{ uud_u64 start, stop; };

typedef enum
{
    UUD_TIME_FMT_DATETIME,  // 2026-07-12 18:45:57
    UUD_TIME_FMT_DMY,       // 12-07-2026 (Euro / UK / DD-MM-YYYY)
    UUD_TIME_FMT_MDY,       // 07-12-2026 (US / MM-DD-YYYY)
    UUD_TIME_FMT_YMD,       // 2026-07-12
    UUD_TIME_FMT_HMS,       // 18:45:57
    UUD_TIME_FMT_FILENAME,  // 20260712_184557
} uud_time_format;

/*
 * Start the clock now. Optional: if never called, the clock starts on the
 * first call to any uud_time_* function. Calling it again has no effect.
 */
UUD_API void uud_time_start(void);

UUD_API UUD_NODISCARD uud_u64 uud_time_monotonic_ns(void);

/* Get the number of nanoseconds since the clock started. */
UUD_API UUD_NODISCARD uud_u64 uud_time_ns(void);

/* Get the number of microseconds since the clock started. */
UUD_API UUD_NODISCARD uud_u64 uud_time_micro(void);

/* Get the number of milliseconds since the clock started. */
UUD_API UUD_NODISCARD uud_u64 uud_time_ms(void);

/* Get the number of seconds as a 'float' since the clock started. */
UUD_API UUD_NODISCARD uud_f32 uud_time_f32(void);

/* Get the number of seconds as a 'double' since the clock started. */
UUD_API UUD_NODISCARD uud_f64 uud_time_f64(void);

UUD_API UUD_NODISCARD uud_u64 uud_time_epoch_sec(void);

UUD_API UUD_NODISCARD uud_string uud_stopwatch_format(struct uud_stopwatch *sw,
                                                      char                 *buf,
                                                      uud_usize             cap);

UUD_API UUD_NODISCARD uud_string uud_time_local_str(char *buf, uud_usize cap, uud_time_format fmt);

/* stopwatch */

UUD_API void uud_stopwatch_start(struct uud_stopwatch *sw);
UUD_API void uud_stopwatch_stop(struct uud_stopwatch *sw);

UUD_API UUD_NODISCARD struct uud_stopwatch uud_stopwatch_begin(void);

UUD_API UUD_NODISCARD uud_u64 uud_stopwatch_ns(struct uud_stopwatch *sw);

/* -------------------------------------------------------------------------------- */

UUD_END_DECLS
