#pragma once

#include "uud/string.h"

#if defined(_WIN32)
    #define UUD_SEP UUD_CHAR_BACKSLASH
#else
    #define UUD_SEP UUD_CHAR_SLASH
#endif

UUD_BEGIN_DECLS

/* returns heap allocated C string, caller must deallocate with free()  */
UUD_API UUD_NODISCARD char *uud_path_join(uud_string a, uud_string b, const char delim);

/* returns heap allocated C string, caller must deallocate with free()  */
UUD_API UUD_NODISCARD char *uud_path_normalize(uud_string path, const char delim);

/* returns heap allocated C string, caller must deallocate with free()  */
UUD_API UUD_NODISCARD char *uud_path_normalize_native(uud_string path);

UUD_END_DECLS
