#include "uud.h"

uud_i32 main(void)
{
    struct uud_log_ctx *ctx = uud_log_ctx_create();

    if (ctx == nullptr)
    {
        return 1;
    }

    if (!uud_log_ctx_active(ctx))
    {
        uud_log_ctx_destroy(&ctx);
        return 2;
    }

    uud_log_ctx_set_level(ctx, UUD_LOG_LEVEL_INFO);

    char *cstring = "Hello, World!";

    uud_string sv = uud_string_from_cstr(cstring);

    uud_log_ctx_set_logtime(ctx, UUD_LOG_TIME);

    uud_log(
        ctx, UUD_LOG_LEVEL_INFO, "UpUpDown: v%s (git: %s)", UUD_VERSION_STR, UUD_BUILD_DESCRIBE);

    // uud_string_print(sv);
    UUD_UNUSED(sv);

    uud_log_ctx_destroy(&ctx);
    return 0;
}
