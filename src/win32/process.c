#include "../process-internal.h"
#include "uud/error.h"

#include <errno.h>

uud_err uud__process_spawn(struct uud_process        *proc,
                           const char                *cmd,
                           char                     **args,
                           struct uud_process_config *cfg)
{
    UUD_UNUSED(proc);
    UUD_UNUSED(cmd);
    UUD_UNUSED(args);
    UUD_UNUSED(cfg);
    return UUD_ERR_NOT_YET_IMPLEMENTED;
}

uud_err uud__process_wait(struct uud_process *proc)
{
    UUD_UNUSED(proc);
    return UUD_ERR_NOT_YET_IMPLEMENTED;
}

uud_err uud__process_kill(struct uud_process *proc)
{
    UUD_UNUSED(proc);
    return UUD_ERR_NOT_YET_IMPLEMENTED;
}

uud_err uud__process_output_consume(struct uud_process *proc, uud_sbuf *out)
{
    UUD_UNUSED(proc);
    UUD_UNUSED(out);
    return UUD_ERR_NOT_YET_IMPLEMENTED;
}
