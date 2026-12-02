#pragma once

/* ---- symbol visibility ------------------------------------------------ */
/* UUD_STATIC : building or using the static library, no import/export.
   UUD_BUILD  : compiling the shared library.                              */

#if defined(UUD_STATIC)
    #define UUD_API
#elif defined(_WIN32)
    #if defined(UUD_BUILD)
        #define UUD_API __declspec(dllexport)
    #else
        #define UUD_API __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #define UUD_API __attribute__((visibility("default")))
#else
    #define UUD_API
#endif

/* ---- compiler attributes ---------------------------------------------- */

#if defined(__GNUC__) || defined(__clang__)
    #define UUD_NODISCARD __attribute__((warn_unused_result))
#elif defined(_MSC_VER) && _MSC_VER >= 1700
    #include <sal.h>
    #define UUD_NODISCARD _Check_return_
#else
    #define UUD_NODISCARD
#endif

#if defined(__GNUC__) || defined(__clang__)
    #define UUD_NORETURN        __attribute__((noreturn))
    #define UUD_PRINTF(fmt, va) __attribute__((format(printf, fmt, va)))
#else
    #define UUD_NORETURN
    #define UUD_PRINTF(fmt, va)
#endif

/* ---- C++ linkage ------------------------------------------------------ */

#ifdef __cplusplus
    #define UUD_BEGIN_DECLS                                                                        \
        extern "C"                                                                                 \
        {
    #define UUD_END_DECLS }
#else
    #define UUD_BEGIN_DECLS
    #define UUD_END_DECLS
#endif
