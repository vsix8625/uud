#include "uud/api.h"

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// clang-format off
#ifndef UUD_TYPES_H
#define UUD_TYPES_H

#define UUD_TYPE_LIST(X)   \
    X(i8,    int8_t)       \
    X(i16,   int16_t)      \
    X(i32,   int32_t)      \
    X(i64,   int64_t)      \
    X(u8,    uint8_t)      \
    X(u16,   uint16_t)     \
    X(u32,   uint32_t)     \
    X(u64,   uint64_t)     \
    X(f32,   float)        \
    X(f64,   double)       \
    X(usize, size_t)       \
    X(uptr,  uintptr_t)    \
    X(iptr,  intptr_t)     \
    X(isize, ptrdiff_t)


#define UUD_DEF_TYPE(name ,base) typedef base uud_##name;
    UUD_TYPE_LIST(UUD_DEF_TYPE)
#undef UUD_DEF_TYPE

#if !defined(__cplusplus)
    #if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
        #ifndef nullptr
            #define nullptr ((void *) 0)
        #endif
    #endif
#endif
	    
static_assert(sizeof(void *) == 8);  // std=c23

typedef uud_i32 uud_err;

#define UUD_KiB(x) ((uud_u64) (x) << 10)
#define UUD_MiB(x) ((uud_u64) (x) << 20)
#define UUD_GiB(x) ((uud_u64) (x) << 30)

#define UUD_SIZE_16   (1 << 4)
#define UUD_SIZE_32   (1 << 5)
#define UUD_SIZE_64   (1 << 6)
#define UUD_SIZE_128  (1 << 7)
#define UUD_SIZE_256  (1 << 8)
#define UUD_SIZE_512  (1 << 9)
#define UUD_SIZE_1024 (1 << 10)
#define UUD_SIZE_2048 (1 << 11)
#define UUD_SIZE_4096 (1 << 12)
#define UUD_SIZE_8192 (1 << 13)
#define UUD_SIZE_16K  (1 << 14)
#define UUD_SIZE_32K  (1 << 15)
#define UUD_SIZE_64K  (1 << 16)

#define UUD_PATH_MAX 4096

#define UUD_U64_MAX	(UINT64_MAX)
#define UUD_I32_MAX	(INT32_MAX)
#define UUD_U32_MAX	(UINT32_MAX)
#define UUD_U8_MAX	(UINT8_MAX)
#define UUD_ARRAY_MAX	(EIR_U64_MAX / (2 * sizeof(void *)))

#define UUD_ARRAY_SIZE(arr) (sizeof((arr)) / sizeof((arr)[0]))

#define UUD_BIT(n)               (1ULL << (n))
#define UUD_BIT_SET(var, mask)   ((var) |= (mask))
#define UUD_BIT_CLEAR(var, mask) ((var) &= ~(mask))
#define UUD_BIT_HAS(var, mask)   ((var) & (mask))

#define UUD_CHAR_LPAREN		'('
#define UUD_CHAR_RPAREN		')'
#define UUD_CHAR_LBRACE		'{'
#define UUD_CHAR_RBRACE		'}'
#define UUD_CHAR_LBRACKET	'['
#define UUD_CHAR_RBRACKET	']'
#define UUD_CHAR_COMMA		','
#define UUD_CHAR_COLON		':'
#define UUD_CHAR_SEMICOLON	';'
#define UUD_CHAR_DOT		'.'
#define UUD_CHAR_QUESTION	'?'
#define UUD_CHAR_PLUS		'+'
#define UUD_CHAR_MINUS		'-'
#define UUD_CHAR_STAR		'*'
#define UUD_CHAR_SLASH		'/'
#define UUD_CHAR_PERCENT	'%'
#define UUD_CHAR_EQUAL		'='
#define UUD_CHAR_LESS		'<'
#define UUD_CHAR_GREATER	'>'
#define UUD_CHAR_BANG		'!'
#define UUD_CHAR_AMPERSAND	'&'
#define UUD_CHAR_PIPE		'|'
#define UUD_CHAR_CARET		'^'
#define UUD_CHAR_TILDE		'~'
#define UUD_CHAR_SINGLE_QUOTE	'\''
#define UUD_CHAR_DOUBLE_QUOTE	'"'
#define UUD_CHAR_BACKSLASH	'\\'
#define UUD_CHAR_NULTERM	'\0'
#define UUD_CHAR_SPACE		' '
#define UUD_CHAR_TAB		'\t'
#define UUD_CHAR_CARRIAGE	'\r'
#define UUD_CHAR_NEWLINE	'\n'
#define UUD_CHAR_AT		'@'
#define UUD_CHAR_HASH		'#'
#define UUD_CHAR_DOLLAR		'$'
#define UUD_CHAR_UNDERSCORE	'_'
#define UUD_CHAR_BACKTICK	'`'

#define UUD_UNUSED(v) (void) (v)

#endif // UUD_TYPES_H

#if defined(UUD_SHORT_TYPES) && !defined(UUD_SHORT_TYPES_DONE)
    #define UUD_SHORT_TYPES_DONE
    #define UUD_DEF_SHORT(name, base) typedef uud_##name name;
    UUD_TYPE_LIST(UUD_DEF_SHORT)
#undef UUD_DEF_SHORT
#endif
