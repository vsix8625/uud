#include <stdint.h>
#include <stddef.h>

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
    X(isize, ptrdiff_t)


#define UUD_DEF_TYPE(name ,base) typedef base uud_##name;
    UUD_TYPE_LIST(UUD_DEF_TYPE)
#undef UUD_DEF_TYPE

#endif // UUD_TYPES_H

#if defined(UUD_SHORT_TYPES) && !defined(UUD_SHORT_TYPES_DONE)
    #define UUD_SHORT_TYPES_DONE
    #define UUD_DEF_SHORT(name, base) typedef uud_##name name;
    UUD_TYPE_LIST(UUD_DEF_SHORT)
#undef UUD_DEF_SHORT
#endif
