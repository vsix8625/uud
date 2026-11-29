#include "uud/error.h"
#include <string.h>

static const char *const msgs_s[] = {
    [UUD_ERR_PARSE - UUD_ERR_BASE]               = "parse error",
    [UUD_ERR_CORRUPT - UUD_ERR_BASE]             = "data is corrupt",
    [UUD_ERR_EOF - UUD_ERR_BASE]                 = "end of data",
    [UUD_ERR_TRUNCATED - UUD_ERR_BASE]           = "output truncated",
    [UUD_ERR_OUT_OF_BOUNDS - UUD_ERR_BASE]       = "memory out of bounds",
    [UUD_ERR_LIB_NOT_INITIALIZED - UUD_ERR_BASE] = "library not initialized",
    [UUD_ERR_FAILED_TO_INIT - UUD_ERR_BASE]      = "failed to initialize uud",
};

const char *uud_strerror(uud_err e)
{
    if (e == UUD_OK)
    {
        return "success";
    }

    if (e >= UUD_ERR_BASE && e < UUD_ERR_LAST)
    {
        const char *s = msgs_s[e - UUD_ERR_BASE];
        return s ? s : "unknown uud error";
    }

    return strerror(e); /* erno values */
}
