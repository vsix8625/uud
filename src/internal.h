#pragma once

#include "uud/types.h"

struct tm;

void uud__time_init(void);
bool uud__time_localtime(uud_u64 epoch_sec, struct tm *out);
