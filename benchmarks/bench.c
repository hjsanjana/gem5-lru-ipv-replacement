/*
 * Small memory-access kernels, each built to stress a 256 KiB last-level cache
 * in a different way. Compile one per binary with -DBENCH_<name>.
 * All are deterministic. Each prints a checksum so no work can be optimized
 * away.
 */
#include <stdint.h>
#include <stdio.h>

#define LINE 64
#define KIB 1024
#define CACHE (256 * KIB)

static uint64_t rng_state = 0x9e3779b97f4a7c15ull;
static inline __attribute__((unused)) uint32_t rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint32_t)(rng_state >> 16);
}

/* one 64-bit word per cache line */
typedef struct { uint64_t v; char pad[LINE - 8]; } line_t;
#define LINES(bytes) ((bytes) / LINE)

static line_t mem[LINES(4 * 1024 * KIB)] __attribute__((aligned(LINE)));

static __attribute__((unused)) uint64_t touch_seq(uint32_t first, uint32_t n)
{
    uint64_t s = 0;
    for (uint32_t i = 0; i < n; i++)
        s += mem[first + i].v++;
    return s;
}

static uint64_t run(void)
{
    uint64_t s = 0;

#if defined(BENCH_loop)
    /* cyclic walk over 1.25x the cache: the worst case for LRU */
    for (int pass = 0; pass < 120; pass++)
        s += touch_seq(0, LINES(CACHE + CACHE / 4));

#elif defined(BENCH_scan_hot)
    /* a hot set that fits, interrupted by long one-off scans */
    for (int round = 0; round < 60; round++) {
        for (int i = 0; i < 6000; i++)
            s += mem[rnd() % LINES(CACHE / 2)].v++;
        s += touch_seq(LINES(CACHE), LINES(2 * CACHE));
    }

#elif defined(BENCH_random)
    /* uniform random over 2x the cache: no policy can predict this */
    for (int i = 0; i < 700000; i++)
        s += mem[rnd() % LINES(2 * CACHE)].v++;

#elif defined(BENCH_skewed)
    /* 80% of accesses to 1/16 of a 4 MiB array */
    for (int i = 0; i < 700000; i++) {
        uint32_t r = rnd();
        uint32_t n = (r % 10 < 8) ? LINES(256 * KIB) : LINES(4096 * KIB);
        s += mem[rnd() % n].v++;
    }

#elif defined(BENCH_chase)
    /* pointer chase around a random cycle 1.5x the cache */
    enum { N = LINES(CACHE + CACHE / 2) };
    static uint32_t order[N];
    for (uint32_t i = 0; i < N; i++)
        order[i] = i;
    for (uint32_t i = N - 1; i > 0; i--) {
        uint32_t j = rnd() % (i + 1), t = order[i];
        order[i] = order[j];
        order[j] = t;
    }
    for (uint32_t i = 0; i < N; i++)
        mem[order[i]].v = order[(i + 1) % N];
    uint32_t p = order[0];
    for (int i = 0; i < 700000; i++)
        p = (uint32_t)mem[p].v;
    s = p;

#elif defined(BENCH_window)
    /* a working set that keeps moving: recently used data is what gets reused,
       which is exactly what LRU is good at */
    for (int step = 0; step < 1400; step++) {
        uint32_t base = (step * 64) % LINES(2048 * KIB);
        for (int i = 0; i < 500; i++)
            s += mem[base + rnd() % LINES(192 * KIB)].v++;
    }

#elif defined(BENCH_matmul)
    /* naive matrix multiply; B is walked by column */
    enum { N = 200 };
    static double a[N][N], b[N][N], c[N][N];
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            a[i][j] = (i + j) % 7;
            b[i][j] = (i * j) % 5;
        }
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++) {
            double t = 0;
            for (int k = 0; k < N; k++)
                t += a[i][k] * b[k][j];
            c[i][j] = t;
        }
    for (int i = 0; i < N; i++)
        s += (uint64_t)c[i][(i * 7) % N];

#elif defined(BENCH_stencil)
    /* repeated 5-point stencil over a grid twice the cache size */
    enum { N = 256 };
    static double g[2][N][N];
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            g[0][i][j] = (i ^ j) & 15;
    for (int it = 0; it < 12; it++)
        for (int i = 1; i < N - 1; i++)
            for (int j = 1; j < N - 1; j++)
                g[(it + 1) & 1][i][j] = 0.2 * (g[it & 1][i][j] + g[it & 1][i - 1][j] +
                    g[it & 1][i + 1][j] + g[it & 1][i][j - 1] + g[it & 1][i][j + 1]);
    s = (uint64_t)(g[0][N / 2][N / 2] * 1e6);

#else
#error "define one BENCH_<name>"
#endif
    return s;
}

int main(void)
{
    printf("checksum %llu\n", (unsigned long long)run());
    return 0;
}
