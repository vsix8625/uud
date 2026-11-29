#include <uud.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

static int failures_s = 0;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("FAIL line %d: %s\n", __LINE__, #cond);                                         \
            failures_s++;                                                                          \
        }                                                                                          \
    } while (0)

int main(void)
{
    /* success */
    CHECK(strcmp(uud_strerror(UUD_OK), "success") == 0);

    /* errno values pass through to the system message */
    CHECK(strcmp(uud_strerror(ENOMEM), strerror(ENOMEM)) == 0);
    CHECK(strcmp(uud_strerror(ENOENT), strerror(ENOENT)) == 0);
    CHECK(strcmp(uud_strerror(EINVAL), strerror(EINVAL)) == 0);

    /* every library code has a real message, never NULL or the fallback */
    for (uud_err e = UUD_ERR_BASE; e < UUD_ERR_LAST; e++)
    {
        const char *s = uud_strerror(e);
        CHECK(s != nullptr);
        CHECK(strcmp(s, "unknown uud error") != 0);
    }

    /* edges: must not crash or return NULL */
    CHECK(uud_strerror(UUD_ERR_BASE - 1) != nullptr); /* just below the range */
    CHECK(uud_strerror(UUD_ERR_LAST) != nullptr);     /* one past the end     */
    CHECK(uud_strerror(UUD_ERR_LAST + 50) != nullptr);
    CHECK(uud_strerror(-1) != nullptr);

    printf(failures_s ? "%d failure(s)\n" : "all passed\n", failures_s);
    return failures_s != 0;
}
