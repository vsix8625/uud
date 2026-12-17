#pragma once

#include "uud/error.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define UUD__WIN_PATH_MAX 512 /* wide characters, not bytes */

static inline uud_int uud__utf8_to_wide(const char *s, wchar_t *out, uud_int cap)
{ return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, out, cap); }

static inline uud_int uud__wide_to_utf8(const wchar_t *w, char *out, uud_int cap)
{ return WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, nullptr, nullptr); }

static inline uud_err uud__to_wide(const char *s, wchar_t *out, uud_int cap)
{
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, out, cap) != 0) return UUD_OK;

    switch (GetLastError())
    {
        case ERROR_INSUFFICIENT_BUFFER: return (uud_err) ENAMETOOLONG;
        case ERROR_NO_UNICODE_TRANSLATION: return (uud_err) EILSEQ;
        default: return (uud_err) EINVAL;
    }
}

uud_err uud__utf8_to_wide_alloc(const char *s, wchar_t **out);
