#pragma once

#include "uud/types.h"

UUD_BEGIN_DECLS

typedef struct uud_string_s
{
    char     *data;
    uud_usize len;
} uud_string;

#define UUD_STRING_INIT(s) {(s), sizeof(s) - 1}

#ifdef __cplusplus
    #define UUD_STRING(s) (uud_string{(s), sizeof(s) - 1})
#else
    #define UUD_STRING(s) ((uud_string) {(s), sizeof(s) - 1})
#endif

#define UUD_STRING_FMT(s) "%.*s"
#define UUD_STRING_ARG(s) (int) (s).len, (s).data
/* printf(UUD_STRING_FMT(s) "\n", UUD_STRING_ARG(s)); */

typedef struct uud_sbuf_s
{
    char     *data;
    uud_usize offset, cap;
} uud_sbuf;

UUD_API void uud_string_print(uud_string s);

UUD_API UUD_NODISCARD uud_string uud_string_format(char *buf, uud_usize cap, const char *fmt, ...);

UUD_API UUD_NODISCARD uud_string uud_string_concat(char      *buf,
                                                   uud_usize  cap,
                                                   uud_string a,
                                                   uud_string b);

/* views: never allocate, never write, result may not be NUL-terminated */
UUD_API UUD_NODISCARD uud_string uud_string_slice(uud_string s, uud_usize start, uud_usize len);
UUD_API UUD_NODISCARD uud_string uud_string_trim(uud_string s);
UUD_API UUD_NODISCARD uud_string uud_string_trim_left(uud_string s);
UUD_API UUD_NODISCARD uud_string uud_string_trim_right(uud_string s);

UUD_API UUD_NODISCARD bool uud_string_eq(uud_string a, uud_string b);
UUD_API UUD_NODISCARD bool uud_string_starts_with(uud_string s, uud_string prefix);
UUD_API UUD_NODISCARD bool uud_string_ends_with(uud_string s, uud_string suffix);
UUD_API UUD_NODISCARD bool uud_string_find(uud_string s, uud_string needle, uud_usize *pos);
UUD_API UUD_NODISCARD bool uud_string_find_char(uud_string s, char c, uud_usize *pos);

/* chop: shrink *s and return the piece that was removed */
UUD_API uud_string uud_string_chop_left(uud_string *s, uud_usize n);
UUD_API uud_string uud_string_chop_right(uud_string *s, uud_usize n);
UUD_API uud_string uud_string_chop_by_char(uud_string *s, char delim);

/* writes into a caller buffer, so the result IS NUL-terminated */
UUD_API uud_string uud_string_to_cstr(char *buf, uud_usize cap, uud_string s);

UUD_API UUD_NODISCARD uud_string uud_string_from_cstr(const char *s);

UUD_API UUD_NODISCARD uud_sbuf uud_string_buf_set(char *buf, uud_usize cap);
UUD_API void uud_string_buf_push(uud_sbuf *sbuf, const char *fmt, ...) UUD_PRINTF(2, 3);

UUD_END_DECLS
