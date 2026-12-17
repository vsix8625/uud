#pragma once

#include "uud/types.h"

#define UUD_OK       0
#define UUD_ERR_BASE 10000

enum
{
    UUD_ERR_PARSE = UUD_ERR_BASE,

    UUD_ERR_NULLPTR,
    UUD_ERR_CORRUPT,
    UUD_ERR_EOF,
    UUD_ERR_TRUNCATED,
    UUD_ERR_OUT_OF_BOUNDS,
    UUD_ERR_FAILED_TO_INIT,
    UUD_ERR_LOG_CTX_ACTIVE,
    UUD_ERR_LOG_CTX_NOT_ACTIVE,
    UUD_ERR_LOG_LEVEL_MISMATCH,  // remove
    UUD_ERR_STRING_EMPTY,
    UUD_ERR_PATH_TOO_LONG,
    UUD_ERR_FS_MKDIR_FAILED,
    UUD_ERR_NOT_YET_IMPLEMENTED,
    UUD_ERR_ALLOCATION_FAILED,
    UUD_ERR_MAP_FAILED,
    UUD_ERR_INVALID_ARG,

    UUD_ERR_LAST
};

UUD_BEGIN_DECLS

UUD_API const char *uud_strerror(uud_err e);

UUD_API UUD_NODISCARD uud_err uud_get_error(void);

UUD_API void uud_set_error(uud_err e);
UUD_API void uud_clear_error(void);

UUD_END_DECLS
