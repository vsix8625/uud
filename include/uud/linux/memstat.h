#pragma once

#include "uud/alloc.h"

UUD_BEGIN_DECLS

struct uud_memstat
{
    uud_usize live, live_bytes, peak_bytes, total_allocs;
};

UUD_API UUD_NODISCARD struct uud_alloc uud_memstat_alloc(struct uud_memstat *m);

UUD_END_DECLS
