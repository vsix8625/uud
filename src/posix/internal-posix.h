#pragma once

#include <unistd.h>

/* uud name -> system name. -1: not available on this system */

#define UUD__SC_NPROC_ONLN             _SC_NPROCESSORS_ONLN
#define UUD__SC_LEVEL1_DCACHE_LINESIZE _SC_LEVEL1_DCACHE_LINESIZE
#define UUD__SC_STREAM_MAX             _SC_STREAM_MAX
#define UUD__SC_OPEN_MAX               _SC_OPEN_MAX
#define UUD__SC_PAGESIZE               _SC_PAGESIZE
#define UUD__SC_VERSION                _SC_VERSION
#define UUD__SC_2_VERSION              _SC_2_VERSION

#ifdef _SC_PHYS_PAGES
    #define UUD__SC_PHYS_PAGES _SC_PHYS_PAGES
#else
    #define UUD__SC_PHYS_PAGES (-1)
#endif

#ifdef _SC_AVPHYS_PAGES
    #define UUD__SC_AVPHYS_PAGES _SC_AVPHYS_PAGES
#else
    #define UUD__SC_AVPHYS_PAGES (-1)
#endif
