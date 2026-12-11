#include "uud/error.h"
#include <string.h>
#include <stdatomic.h>

static _Thread_local uud_err uud_errno = UUD_OK;

static const char *const msgs_s[] = {
    [UUD_ERR_PARSE - UUD_ERR_BASE]               = "parse error",
    [UUD_ERR_NULLPTR - UUD_ERR_BASE]             = "NULL pointer",
    [UUD_ERR_CORRUPT - UUD_ERR_BASE]             = "data is corrupt",
    [UUD_ERR_EOF - UUD_ERR_BASE]                 = "end of data",
    [UUD_ERR_TRUNCATED - UUD_ERR_BASE]           = "output truncated",
    [UUD_ERR_OUT_OF_BOUNDS - UUD_ERR_BASE]       = "memory out of bounds",
    [UUD_ERR_FAILED_TO_INIT - UUD_ERR_BASE]      = "failed to initialize uud",
    [UUD_ERR_LOG_CTX_ACTIVE - UUD_ERR_BASE]      = "log ctx already active",
    [UUD_ERR_LOG_CTX_NOT_ACTIVE - UUD_ERR_BASE]  = "log ctx not active",
    [UUD_ERR_LOG_LEVEL_MISMATCH - UUD_ERR_BASE]  = "log level mismatch",
    [UUD_ERR_STRING_EMPTY - UUD_ERR_BASE]        = "string is empty",
    [UUD_ERR_PATH_TOO_LONG - UUD_ERR_BASE]       = "path too long",
    [UUD_ERR_FS_MKDIR_FAILED - UUD_ERR_BASE]     = "mkdir failed",
    [UUD_ERR_NOT_YET_IMPLEMENTED - UUD_ERR_BASE] = "not yet implemented",
    [UUD_ERR_ALLOCATION_FAILED - UUD_ERR_BASE]   = "failed to allocate memory",
    [UUD_ERR_MAP_FAILED - UUD_ERR_BASE]          = "failed to mmap memory",
    [UUD_ERR_INVALID_ARG - UUD_ERR_BASE]         = "invalid arg",
};

const char *uud_strerror(uud_err e)
{
    if (e == UUD_OK) return "success";

    if (e >= UUD_ERR_BASE && e < UUD_ERR_LAST)
    {
        const char *s = msgs_s[e - UUD_ERR_BASE];
        return s ? s : "unknown uud error";
    }

    return strerror(e); /* erno values */
}

uud_err uud_get_error(void)
{ return uud_errno; }

void uud_set_error(uud_err e)
{
    if (e >= UUD_ERR_BASE && e < UUD_ERR_LAST) uud_errno = e;
}

void uud_clear_error(void)
{ uud_errno = UUD_OK; }
