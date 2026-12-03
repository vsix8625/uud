#include "../internal.h"

#include <inttypes.h>
#include <stdio.h>

uud_u64 uud__ram_available(void)
{
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return 0;

    char     line[UUD_SIZE_128];
    uint64_t kib = 0;

    while (fgets(line, sizeof line, f))
    {
        if (sscanf(line, "MemAvailable: %" SCNu64 " kB", &kib) == 1) break;
    }

    fclose(f);
    return (uud_u64) kib * 1024;
}
