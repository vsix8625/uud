#include "uud.h"
#include <string.h>
#include <stdlib.h>

static struct uud_log_ctx *ctx;

struct normalize_test
{
    const char *input;
    const char *expected_slash;
    const char *expected_backslash;
};

static const struct normalize_test tests[] = {
    {"foo/bar/baz", "foo/bar/baz", "foo\\bar\\baz"},
    {"foo/bar/../../baz", "baz", "baz"},
    {"foo/./bar", "foo/bar", "foo\\bar"},
    {"../../a", "../../a", "..\\..\\a"},
    {"a/../c", "c", "c"},
    {"/..", "/", "\\"},
    {"/", "/", "\\"},
    {"foo/bar/..", "foo", "foo"},
    {"foo/..", "", ""},
    {"../foo", "../foo", "..\\foo"},
    {"foo/../..", "..", ".."},
    {"foo//bar", "foo/bar", "foo\\bar"},
    {"foo/nation..", "foo/nation..", "foo\\nation.."},
    {"./foo", "foo", "foo"},
    {"C:\\bar\\foo\\\\..\\army\\nation..\\ok",
     "C:/bar/army/nation../ok",
     "C:\\bar\\army\\nation..\\ok"},
};

uud_i32 main(void)
{
    ctx = uud_log_ctx_create();

    if (!uud_log_ctx_active(ctx))
    {
        uud_log_ctx_destroy(&ctx);
        return 1;
    }

    uud_log_ctx_set_level(ctx, UUD_LOG_LEVEL_INFO);

    uud_usize passed = 0;
    uud_usize failed = 0;

    for (uud_usize i = 0; i < UUD_ARRAY_SIZE(tests); ++i)
    {
        const struct normalize_test *t = &tests[i];

        char *slash = uud_path_normalize(uud_string_from_cstr(t->input), UUD_CHAR_SLASH);

        char *backslash = uud_path_normalize(uud_string_from_cstr(t->input), UUD_CHAR_BACKSLASH);

        char *native = uud_path_normalize_native(uud_string_from_cstr(t->input));

        bool slash_ok = slash != nullptr && strcmp(slash, t->expected_slash) == 0;

        bool backslash_ok = backslash != nullptr && strcmp(backslash, t->expected_backslash) == 0;

        const char *native_expected =
            (UUD_SEP == UUD_CHAR_SLASH) ? t->expected_slash : t->expected_backslash;

        bool native_ok = native != nullptr && strcmp(native, native_expected) == 0;

        if (slash_ok && backslash_ok && native_ok)
        {
            uud_log(ctx, UUD_LOG_LEVEL_INFO, "[PASS] normalize: %s", t->input);
            passed++;
        }
        else
        {
            uud_log(ctx, UUD_LOG_LEVEL_ERROR, "[FAIL at: %zu] normalize: %s", i, t->input);

            uud_log(ctx,
                    UUD_LOG_LEVEL_ERROR,
                    "  slash:     got '%s', expected '%s'",
                    slash ? slash : "(nullptr)",
                    t->expected_slash);

            uud_log(ctx,
                    UUD_LOG_LEVEL_ERROR,
                    "  backslash: got '%s', expected '%s'",
                    backslash ? backslash : "(nullptr)",
                    t->expected_backslash);

            uud_log(ctx,
                    UUD_LOG_LEVEL_ERROR,
                    "  native:    got '%s', expected '%s'",
                    native ? native : "(nullptr)",
                    native_expected);

            failed++;
        }

        free(slash);
        free(backslash);
        free(native);
    }

    // Integration test: path_join + normalize.
    uud_string a = UUD_STRING("C:\\bar\\foo\\\\..\\army\\nation..\\ok");
    uud_string b = UUD_STRING("bar");

    char *joined = uud_path_join(a, b, '/');

    if (joined != nullptr)
    {
        uud_log(ctx, UUD_LOG_LEVEL_INFO, "path_join: %s", joined);

        char *normalized = uud_path_normalize(uud_string_from_cstr(joined), UUD_CHAR_SLASH);

        bool ok = normalized != nullptr && strcmp(normalized, "C:/bar/army/nation../ok/bar") == 0;

        if (ok)
        {
            uud_log(ctx, UUD_LOG_LEVEL_INFO, "[PASS] path_join + normalize");
            passed++;
        }
        else
        {
            uud_log(ctx,
                    UUD_LOG_LEVEL_ERROR,
                    "[FAIL] path_join + normalize: got '%s'",
                    normalized ? normalized : "(nullptr)");
            failed++;
        }

        free(normalized);
        free(joined);
    }
    else
    {
        uud_log(ctx, UUD_LOG_LEVEL_ERROR, "[FAIL] path_join");
        failed++;
    }

    uud_log(ctx, UUD_LOG_LEVEL_INFO, "Results: %zu passed, %zu failed", passed, failed);

    uud_log_ctx_destroy(&ctx);

    return failed == 0 ? 0 : 1;
}
