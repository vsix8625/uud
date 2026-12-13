#pragma once

#if __has_include("uud/build-info.h")
    #include "uud/build-info.h"
#endif

#ifndef UUD_VERSION_MAJOR
    #define UUD_VERSION_MAJOR 0
    #define UUD_VERSION_MINOR 0
    #define UUD_VERSION_PATCH 0
    #define UUD_VERSION_STR   "0.0.0-unknown"
#endif

#ifndef UUD_BUILD_DESCRIBE
    #define UUD_BUILD_DESCRIBE "unknown"
#endif

#ifndef UUD_BUILD_HEAD
    #define UUD_BUILD_HEAD "unknown"
#endif

#include "uud/types.h"
#include "uud/error.h"
#include "uud/string.h"
#include "uud/array.h"
#include "uud/arena.h"
#include "uud/alloc.h"
#include "uud/log.h"
#include "uud/sys.h"
#include "uud/fs.h"
#include "uud/path.h"
#include "uud/cpu.h"
#include "uud/process.h"
