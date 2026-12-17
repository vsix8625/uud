#include "internal.h"

uud_u64 uud_sysconf(uud_sysconf_type type)
{ return uud__sysconf(type); }

uud_u64 uud_ram_total(void)
{
    uud_u64 s = uud__sysconf(UUD_SYSCONF_PAGESIZE);
    return uud__sysconf(UUD_SYSCONF_PHYS_PAGES) * s;
}

uud_u64 uud_ram_available(void)
{ return uud__ram_available(); }

uud_u64 uud_ram_used(void)
{
    uud_u64 total = uud_ram_total();
    uud_u64 avail = uud_ram_available();
    return (total > avail) ? total - avail : 0;
}

bool uud_sys_find_self(void)
{ return uud__sys_find_self(); }

const char *uud_sys_get_self(void)
{ return uud__sys_get_self(); }
