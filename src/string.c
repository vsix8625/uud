#include "uud/string.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

static bool is_space_(char c)
{
    return c == UUD_CHAR_SPACE || c == UUD_CHAR_TAB || c == UUD_CHAR_NEWLINE ||
           c == UUD_CHAR_CARRIAGE_RETURN || c == UUD_CHAR_FORM_FEED || c == UUD_CHAR_VERTICAL_TAB;
}

uud_string uud_string_from_cstr(const char *s)
{
    if (s == nullptr || s[0] == UUD_CHAR_NULTERM) return (uud_string) {0};

    return (uud_string) {.data = (char *) s, .len = strlen(s)};
}

void uud_string_print(uud_string s)
{
    if (s.data == nullptr || s.len == 0) return;
    for (uud_usize i = 0; i < s.len; ++i) putchar(s.data[i]);
    putchar('\n');
}

static uud_string string_vformat(char *buf, uud_usize cap, const char *fmt, va_list ap)
{
    uud_int n = vsnprintf(buf, cap, fmt, ap);
    if (n < 0)
    {
        buf[0] = UUD_CHAR_NULTERM;
        return (uud_string) {0};
    }

    uud_usize len = (uud_usize) n;
    if (len >= cap) len = cap - 1;

    return (uud_string) {.data = buf, .len = len};
}

uud_string uud_string_format(char *buf, uud_usize cap, const char *fmt, ...)
{
    if (buf == nullptr || cap == 0 || fmt == nullptr) return (uud_string) {0};

    va_list ap;
    va_start(ap, fmt);
    uud_string s = string_vformat(buf, cap, fmt, ap);
    va_end(ap);
    return s;
}

uud_string uud_string_concat(char *buf, uud_usize cap, uud_string a, uud_string b)
{
    if (buf == nullptr || cap == 0) return (uud_string) {0};

    uud_usize n = a.len < cap - 1 ? a.len : cap - 1;
    if (n > 0) memcpy(buf, a.data, n);

    uud_usize m = b.len < cap - 1 ? b.len : cap - 1;
    if (m > 0) memcpy(buf, b.data, m);

    buf[n + m] = UUD_CHAR_NULTERM;
    return (uud_string) {.data = buf, .len = n + m};
}

uud_string uud_string_slice(uud_string s, uud_usize start, uud_usize len)
{
    if (s.data == nullptr || start >= s.len) return (uud_string) {0};

    uud_usize avail = s.len - start;
    if (len > avail) len = avail;
    if (len == 0) return (uud_string) {0};

    return (uud_string) {.data = s.data + start, .len = len};
}

uud_string uud_string_trim_left(uud_string s)
{
    uud_usize i = 0;
    while (i < s.len && is_space_(s.data[i])) i++;

    return uud_string_slice(s, i, s.len - i);
}

uud_string uud_string_trim_right(uud_string s)
{
    uud_usize n = s.len;
    while (n > 0 && is_space_(s.data[n - 1])) n--;

    return uud_string_slice(s, 0, n);
}

uud_string uud_string_trim(uud_string s)
{ return uud_string_trim_right(uud_string_trim_left(s)); }

bool uud_string_eq(uud_string a, uud_string b)
{
    if (a.len != b.len) return false;
    if (a.len == 0) return true; /* both empty; data may be nullptr */

    return memcmp(a.data, b.data, a.len) == 0;
}

bool uud_string_starts_with(uud_string s, uud_string prefix)
{
    if (prefix.len > s.len) return false;
    if (prefix.len == 0) return true;

    return memcmp(s.data, prefix.data, prefix.len) == 0;
}

bool uud_string_ends_with(uud_string s, uud_string suffix)
{
    if (suffix.len > s.len) return false;
    if (suffix.len == 0) return true;

    return memcmp(s.data + (s.len - suffix.len), suffix.data, suffix.len) == 0;
}

bool uud_string_find_char(uud_string s, char c, uud_usize *pos)
{
    if (s.data == nullptr || s.len == 0) return false;

    const char *p = memchr(s.data, c, s.len);
    if (p == nullptr) return false;

    if (pos != nullptr) *pos = (uud_usize) (p - s.data);
    return true;
}

bool uud_string_find(uud_string s, uud_string needle, uud_usize *pos)
{
    if (needle.len == 0)
    {
        if (pos != nullptr) *pos = 0;
        return true;
    }
    if (needle.len > s.len) return false;

    uud_usize last = s.len - needle.len;
    for (uud_usize i = 0; i <= last; i++)
    {
        if (s.data[i] == needle.data[0] && memcmp(s.data + i, needle.data, needle.len) == 0)
        {
            if (pos != nullptr) *pos = i;
            return true;
        }
    }
    return false;
}

uud_string uud_string_chop_left(uud_string *s, uud_usize n)
{
    if (s == nullptr) return (uud_string) {0};
    if (n > s->len) n = s->len;

    uud_string head = uud_string_slice(*s, 0, n);
    *s              = uud_string_slice(*s, n, s->len - n);
    return head;
}

uud_string uud_string_chop_right(uud_string *s, uud_usize n)
{
    if (s == nullptr) return (uud_string) {0};
    if (n > s->len) n = s->len;

    uud_string tail = uud_string_slice(*s, s->len - n, n);
    *s              = uud_string_slice(*s, 0, s->len - n);
    return tail;
}

uud_string uud_string_chop_by_char(uud_string *s, char delim)
{
    if (s == nullptr) return (uud_string) {0};

    uud_usize i;
    if (!uud_string_find_char(*s, delim, &i))
    {
        uud_string all = *s;
        *s             = (uud_string) {0};
        return all;
    }

    uud_string head = uud_string_slice(*s, 0, i);

    uud_usize len = s->len;
    *s            = uud_string_slice(*s, i + 1, len); /* skip the delimiter */
    return head;
}

uud_string uud_string_to_cstr(char *buf, uud_usize cap, uud_string s)
{
    if (buf == nullptr || cap == 0) return (uud_string) {0};

    uud_usize n = s.len < cap - 1 ? s.len : cap - 1;
    if (n > 0) memcpy(buf, s.data, n);

    buf[n] = UUD_CHAR_NULTERM;
    return (uud_string) {.data = buf, .len = n};
}

uud_sbuf uud_string_buf_set(char *buf, uud_usize cap)
{ return (uud_sbuf) {.data = buf, .cap = cap, .offset = 0}; }

void uud_string_buf_push(uud_sbuf *sbuf, const char *fmt, ...)
{
    if (sbuf == nullptr || fmt == nullptr || sbuf->cap == 0 || sbuf->offset >= sbuf->cap) return;

    va_list args;
    va_start(args, fmt);
    uud_usize remaining = sbuf->cap - sbuf->offset;
    uud_int   written   = vsnprintf(sbuf->data + sbuf->offset, remaining, fmt, args);
    va_end(args);

    if (written > 0)
    {
        uud_usize added = ((uud_usize) written < remaining) ? (uud_usize) written : (remaining - 1);
        sbuf->offset += added;
    }
}
