#include "uud/path.h"

#include <stdlib.h>

#include <stdio.h>  // debug

char *uud_path_join(uud_string a, uud_string b, const char delim)
{
    if (a.data == nullptr || b.data == nullptr) return nullptr;

    char *result = malloc(sizeof(char) * UUD_PATH_MAX);
    if (result == nullptr) return nullptr;

    uud_string s = uud_string_format(result, UUD_PATH_MAX, "%s%c%s", a.data, delim, b.data);
    if (s.data == nullptr) return nullptr;

    UUD_UNUSED(s);
    return result;
}

static bool is_separator(char c)
{ return (c == UUD_CHAR_SLASH || c == UUD_CHAR_BACKSLASH); }

// TODO: work in progress
char *uud_path_normalize(uud_string path, const char delim)
{
    if (path.data == nullptr || path.len == 0) return nullptr;

    uud_usize out_idx = 0;
    char     *out     = calloc(1, path.len + 1);
    if (out == nullptr) return nullptr;

    uud_string comp = UUD_STRING("");
    uud_usize  start, end = 0;

    uud_usize loop_start = 0;
    if (path.len > 2 && (path.data[0] == UUD_CHAR_DOT && is_separator(path.data[1])))
        loop_start += 2;

    for (uud_usize i = loop_start; i < path.len; ++i)
    {
        char c = path.data[i];

        bool is_sep = is_separator(c);

        if (is_sep)
        {
            if (is_sep && out_idx > 0)
            {
                bool is_previous_sep = is_separator(out[out_idx - 1]);

                if (is_previous_sep) out_idx--;
            }

            start = i + 1;
            end   = path.len;
            for (uud_usize j = start; j < path.len; ++j)
            {
                const char cj = path.data[j];
                if (is_separator(cj))
                {
                    end = j;
                    break;
                }
            }

            comp = uud_string_slice(path, start, end - start);

            if (uud_string_eq(comp, UUD_STRING(".")))
            {
                // advance 'i' over sep
                i = end - 1;
                continue;
            }

            if (uud_string_eq(comp, UUD_STRING("..")))
            {
                if (out_idx == 0)
                {
                    if (is_separator(path.data[0]))
                    {
                        out[out_idx++] = delim;

                        i = end - 1;
                        continue;
                    }
                }
                else if (uud_string_eq(uud_string_from_cstr(out), UUD_STRING("..")))
                {
                    // preserve: comp is dots
                }
                else
                {
                    while (out_idx > 0 && !is_separator(out[out_idx - 1])) out_idx--;

                    i = end - 1;
                    continue;
                }
            }
        }

        if (is_sep)
        {
            if (out_idx == 0 && !is_separator(path.data[0])) continue;
            out[out_idx++] = delim;
        }
        else
        {
            out[out_idx++] = c;
        }
    }

    // dont chop '/'
    while (out_idx > 1 && is_separator(out[out_idx - 1])) out_idx--;

    out[out_idx] = UUD_CHAR_NULTERM;
    return out;
}

char *uud_path_normalize_native(uud_string path)
{ return uud_path_normalize(path, UUD_SEP); }
