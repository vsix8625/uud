/* test/memstat-test.c
 *
 * Exercises uud_memstat_alloc with dummy structs, realloc growth loops and a
 * random alloc/realloc/free churn. Prints stats with printf until the logger
 * exists. Exit code is non-zero if any CHECK fails.
 *
 * Exact byte counts depend on glibc's malloc_usable_size, so the checks use
 * inequalities for bytes and exact values only for live / total_allocs.
 */

#include "uud/linux/memstat.h"

#include <stdint.h>
#include <stdio.h>

static int failures_s = 0;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("  FAIL line %d: %s\n", __LINE__, #cond);                                       \
            failures_s++;                                                                          \
        }                                                                                          \
    } while (0)

struct dummy_small
{
    int32_t id;
    char    tag[12];
}; /* 16 bytes */

struct dummy_big
{
    double   samples[64];
    uint32_t flags;
}; /* 520 bytes with padding */

static void dump(const char *label, const struct uud_memstat *m)
{
    printf("  %-24s live=%-4zu live_bytes=%-8zu peak_bytes=%-8zu total_allocs=%zu\n",
           label,
           (size_t) m->live,
           (size_t) m->live_bytes,
           (size_t) m->peak_bytes,
           (size_t) m->total_allocs);
}

static uint32_t rng_next(uint32_t *s)
{
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static void test_basic(void)
{
    printf("[basic alloc/free]\n");

    struct uud_memstat m = {0};
    struct uud_alloc   a = uud_memstat_alloc(&m);

    struct dummy_small *p = a.alloc(a.ctx, sizeof(*p));
    CHECK(p != nullptr);
    dump("after alloc", &m);
    CHECK(m.live == 1);
    CHECK(m.total_allocs == 1);
    CHECK(m.live_bytes >= sizeof(*p));
    CHECK(m.peak_bytes == m.live_bytes);

    a.free(a.ctx, p);
    dump("after free", &m);
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
    CHECK(m.peak_bytes >= sizeof(*p));

    a.free(a.ctx, nullptr); /* free(NULL) must be a no-op */
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
}

static void test_calloc(void)
{
    printf("[calloc]\n");

    enum
    {
        N = 16
    };

    struct uud_memstat m = {0};
    struct uud_alloc   a = uud_memstat_alloc(&m);

    struct dummy_small *p = a.calloc(a.ctx, N, sizeof(*p));
    CHECK(p != nullptr);
    if (p == nullptr) return;

    int zeroed = 1;
    for (int i = 0; i < N; i++)
    {
        if (p[i].id != 0 || p[i].tag[0] != 0) zeroed = 0;
    }
    CHECK(zeroed);

    dump("after calloc", &m);
    CHECK(m.live == 1);
    CHECK(m.total_allocs == 1);
    CHECK(m.live_bytes >= N * sizeof(*p));

    a.free(a.ctx, p);
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
}

static void test_realloc_growth(void)
{
    printf("[realloc growth loop, dynamic array of dummy_small]\n");

    struct uud_memstat m = {0};
    struct uud_alloc   a = uud_memstat_alloc(&m);

    struct dummy_small *arr = nullptr;
    size_t              cap = 0;

    for (size_t i = 0; i < 40; i++)
    {
        if (i == cap)
        {
            size_t              ncap = cap ? cap * 2 : 4;
            struct dummy_small *t    = a.realloc(a.ctx, arr, ncap * sizeof(*arr));
            CHECK(t != nullptr);
            if (t == nullptr) break;

            arr = t;
            cap = ncap;

            dump("grown", &m);
            CHECK(m.live == 1); /* growing the same block never adds a live allocation */
            CHECK(m.live_bytes >= cap * sizeof(*arr));
        }
        arr[i].id = (int32_t) i;
    }

    /* contents must survive every realloc */
    int intact = 1;
    for (size_t i = 0; i < 40; i++)
    {
        if (arr[i].id != (int32_t) i) intact = 0;
    }
    CHECK(intact);
    CHECK(m.total_allocs == 1); /* only the first realloc(NULL, n) counts as an allocation */

    a.free(a.ctx, arr);
    dump("after free", &m);
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
    CHECK(m.peak_bytes >= 40 * sizeof(struct dummy_small));
}

static void test_realloc_edges(void)
{
    printf("[realloc edges: NULL input, shrink]\n");

    struct uud_memstat m = {0};
    struct uud_alloc   a = uud_memstat_alloc(&m);

    void *p = a.realloc(a.ctx, nullptr, 64); /* behaves like alloc */
    CHECK(p != nullptr);
    CHECK(m.live == 1);
    CHECK(m.total_allocs == 1);

    void *q = a.realloc(a.ctx, p, 4096);
    CHECK(q != nullptr);
    if (q == nullptr) return;
    p = q;
    dump("grown to 4096", &m);
    uud_usize grown = m.live_bytes;
    CHECK(grown >= 4096);

    q = a.realloc(a.ctx, p, 16);
    CHECK(q != nullptr);
    if (q == nullptr) return;
    p = q;
    dump("shrunk to 16", &m);
    CHECK(m.live_bytes <= grown); /* a shrink may keep the block, but never grows it */
    CHECK(m.live == 1);
    CHECK(m.peak_bytes >= grown);

    a.free(a.ctx, p);
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
}

static void test_failures(void)
{
    printf("[failed allocations leave the stats untouched]\n");

    struct uud_memstat m = {0};
    struct uud_alloc   a = uud_memstat_alloc(&m);

    const uud_usize huge = (uud_usize) -1 / 2;

    void *p = a.alloc(a.ctx, huge);
    CHECK(p == nullptr);
    CHECK(m.live == 0);
    CHECK(m.total_allocs == 0);
    CHECK(m.live_bytes == 0);

    void *ok = a.alloc(a.ctx, 128);
    CHECK(ok != nullptr);
    uud_usize bytes = m.live_bytes;

    void *bad = a.realloc(a.ctx, ok, huge); /* old block must stay valid and counted */
    CHECK(bad == nullptr);
    dump("after failed realloc", &m);
    CHECK(m.live == 1);
    CHECK(m.live_bytes == bytes);

    a.free(a.ctx, ok);
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
}

static void test_many_and_peak(void)
{
    printf("[100 dummy_big, free half, free rest: peak is a high-water mark]\n");

    enum
    {
        N = 100
    };

    struct uud_memstat m = {0};
    struct uud_alloc   a = uud_memstat_alloc(&m);

    struct dummy_big *p[N];

    for (int i = 0; i < N; i++)
    {
        p[i] = a.alloc(a.ctx, sizeof(*p[i]));
        CHECK(p[i] != nullptr);
        if (p[i] != nullptr) p[i]->flags = (uint32_t) i;
    }

    dump("all allocated", &m);
    CHECK(m.live == N);
    CHECK(m.total_allocs == N);
    CHECK(m.live_bytes >= N * sizeof(struct dummy_big));
    uud_usize peak_full = m.peak_bytes;
    CHECK(peak_full == m.live_bytes);

    for (int i = 0; i < N; i += 2)
    {
        a.free(a.ctx, p[i]);
        p[i] = nullptr;
    }

    dump("half freed", &m);
    CHECK(m.live == N / 2);
    CHECK(m.live_bytes < peak_full);
    CHECK(m.peak_bytes == peak_full); /* frees never lower the peak */
    CHECK(m.total_allocs == N);       /* total is cumulative */

    for (int i = 1; i < N; i += 2)
    {
        a.free(a.ctx, p[i]);
    }

    dump("all freed", &m);
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
    CHECK(m.peak_bytes == peak_full);
}

static void test_churn(void)
{
    printf("[random alloc/realloc/free churn, 4000 iterations over 200 slots]\n");

    enum
    {
        SLOTS = 200,
        ITERS = 4000
    };

    struct uud_memstat m = {0};
    struct uud_alloc   a = uud_memstat_alloc(&m);

    void    *slot[SLOTS] = {0};
    size_t   used        = 0;
    uint32_t seed        = 12345;

    for (int i = 0; i < ITERS; i++)
    {
        size_t k  = rng_next(&seed) % SLOTS;
        size_t sz = 1 + rng_next(&seed) % 2048;

        if (slot[k] == nullptr)
        {
            slot[k] = a.alloc(a.ctx, sz);
            CHECK(slot[k] != nullptr);
            if (slot[k] != nullptr) used++;
        }
        else if (rng_next(&seed) % 3 == 0)
        {
            a.free(a.ctx, slot[k]);
            slot[k] = nullptr;
            used--;
        }
        else
        {
            void *q = a.realloc(a.ctx, slot[k], sz);
            CHECK(q != nullptr);
            if (q != nullptr) slot[k] = q;
        }

        if (i % 1000 == 999)
        {
            dump("checkpoint", &m);
            CHECK(m.live == used);
        }
    }

    for (int i = 0; i < SLOTS; i++)
    {
        if (slot[i] != nullptr) a.free(a.ctx, slot[i]);
    }

    dump("all freed", &m);
    CHECK(m.live == 0);
    CHECK(m.live_bytes == 0);
    CHECK(m.peak_bytes > 0);
}

static void test_independent(void)
{
    printf("[two trackers do not see each other's allocations]\n");

    struct uud_memstat m1 = {0};
    struct uud_memstat m2 = {0};
    struct uud_alloc   a1 = uud_memstat_alloc(&m1);
    struct uud_alloc   a2 = uud_memstat_alloc(&m2);

    void *x = a1.alloc(a1.ctx, 100);
    void *y = a2.alloc(a2.ctx, 5000);
    void *z = a2.alloc(a2.ctx, 5000);

    dump("tracker 1", &m1);
    dump("tracker 2", &m2);
    CHECK(m1.live == 1);
    CHECK(m2.live == 2);
    CHECK(m2.live_bytes > m1.live_bytes);

    a1.free(a1.ctx, x);
    a2.free(a2.ctx, y);
    a2.free(a2.ctx, z);
    CHECK(m1.live == 0);
    CHECK(m2.live == 0);
}

static void test_null_fallback(void)
{
    printf("[uud_memstat_alloc(nullptr) falls back to the default allocator]\n");

    struct uud_alloc a = uud_memstat_alloc(nullptr);

    void *p = a.alloc(a.ctx, 32);
    CHECK(p != nullptr);
    a.free(a.ctx, p);
}

int main(void)
{
    test_basic();
    test_calloc();
    test_realloc_growth();
    test_realloc_edges();
    test_failures();
    test_many_and_peak();
    test_churn();
    test_independent();
    test_null_fallback();

    if (failures_s == 0)
    {
        printf("\nall passed\n");
    }
    else
    {
        printf("\n%d failure(s)\n", failures_s);
    }

    return failures_s != 0;
}
