/* For journal/native_walls.md. Cells are stored by diagonal: d = x + y, then x. Uses nothing of the library.
 * walls errors N K LAYOUT   the error of each way on one layout
 * walls times N K           ns a change; run it alone
 * walls dump                small runs, for walls.py
 * walls.py puts them together. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MOST = 256, ROW = MOST + 2, DIAGS = 2 * MOST, CELLS = DIAGS * ROW, CHANGES = 4096, LAYOUTS = 20, TIMES = 9 };
static unsigned n, K, changes;
static uint8_t first[CELLS], wall[CELLS];
static unsigned change[CHANGES];
static uint32_t both[CELLS], only_e[CELLS], only_n[CELLS]; /* all ones or none */
static float we[CELLS], wn[CELLS];
static uint64_t seed;
static uint64_t draw(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed * 0x2545F4914F6CDD1Dull; }
static unsigned at(unsigned x, unsigned y) { return (x + y) * ROW + x + 1; }
static unsigned lowest(unsigned d) { return d < n ? 0 : d - n + 1; }
static unsigned highest(unsigned d) { return d < n ? d : n - 1; }

static void ways(unsigned d, unsigned x) {
    unsigned y = d - x, i = d * ROW + x + 1;
    int e = x + 1 == n || !wall[at(x + 1, y)], u = y + 1 == n || !wall[at(x, y + 1)];
    both[i] = -(uint32_t)(e && u), only_e[i] = -(uint32_t)(e && !u), only_n[i] = -(uint32_t)(u && !e);
    we[i] = e ? u ? .5f : 1 : 0, wn[i] = u ? e ? .5f : 1 : 0;
}
static void start(void) {
    memcpy(wall, first, sizeof wall);
    for (unsigned d = 0; d < 2 * n - 1; d++) for (unsigned x = lowest(d); x <= highest(d); x++) ways(d, x);
}
/* Turns a cell. The two before it have new ways. */
static void turn(unsigned c) {
    unsigned d = c / ROW, x = c % ROW - 1, y = d - x;
    wall[c] ^= 1;
    if (x) ways(d - 1, x - 1);
    if (y) ways(d - 1, x);
}
static void layout(unsigned k) {
    seed = 0x9E3779B97F4A7C15ull * (k + 1) + n * 1000003u + K;
    for (int i = 0; i < 20; i++) draw();
    memset(first, 0, sizeof first);
    for (unsigned y = 0; y < n; y++) for (unsigned x = 0; x < n; x++) first[at(x, y)] = x + y && draw() % 20 == 0;
    memcpy(wall, first, sizeof wall);
    for (unsigned c = 0; c < changes;) {
        unsigned x = draw() % n, y = draw() % n;
        int to = draw() % 20 == 0;
        if (x + y == 0 || wall[at(x, y)] == to) continue;
        wall[at(x, y)] = to, change[c++] = at(x, y);
    }
}

static uint32_t seen[CELLS], bit[CELLS], wait_[2][ROW + 8];
static float flow[CELLS], shown[CELLS], line[2][ROW + 8];
static uint32_t since[CELLS];
static double truth[CELLS], exact[2][ROW + 8];
static int64_t units[CELLS], part[2][ROW + 8];

static float still = 1e-6f, thin = 1e-7f; /* less than this is no change, and no flow */

/* How a pulse turns where both ways are open. */
enum { SWITCH, PARITY, COIN };
static inline __attribute__((always_inline)) void walk(int how) {
    for (unsigned p = 0; p < K; p++) for (unsigned d = 0, x = 0, i = 1;;) {
        uint32_t odd = seen[i]++ & 1, east;
        if (both[i]) east = how == SWITCH ? bit[i] : how == PARITY ? odd : (uint32_t)(draw() >> 63), bit[i] ^= how == SWITCH;
        else if (only_e[i]) east = 1;
        else if (only_n[i]) east = 0;
        else break;
        x += east, d++;
        if (x == n || d - x == n) break;
        i = d * ROW + x + 1;
    }
}
static void walk_switch(void) { walk(SWITCH); }
static void walk_parity(void) { walk(PARITY); }
static void walk_coin(void) { walk(COIN); }

/* Sweeps keep the stretch [a, b] of a diagonal that has anything in it. */
#define SWEEP(T, LINE, ENTER, NONE, EACH) \
    unsigned a = 0, b = 0; \
    memset(LINE, 0, sizeof LINE); \
    LINE[0][1] = ENTER; \
    for (unsigned d = 0; d < 2 * n - 1; d++) { \
        T *restrict now = LINE[d & 1], *restrict next = LINE[~d & 1]; \
        if (a < lowest(d)) a = lowest(d); \
        if (b > highest(d)) b = highest(d); \
        while (a <= b && now[a + 1] NONE) a++; \
        while (b > a && now[b + 1] NONE) b--; \
        if (a > b) break; \
        const unsigned row = d * ROW; \
        T from[ROW + 8]; \
        from[a] = 0; \
        for (unsigned x = a + 1; x <= b + 1; x++) { const unsigned i = row + x; EACH } \
        for (unsigned x = a + 1; x <= b + 1; x++) next[x] += from[x - 1]; \
        next[b + 2] = from[b + 1]; \
        next[a] = 0, next[b + 3] = 0; \
        b++; \
    }

static void sweep_switch(void) {
    SWEEP(uint32_t, wait_, K, == 0,
        uint32_t v = now[x]; uint32_t half = (v >> 1) + (v & bit[i]);
        seen[i] += v; bit[i] ^= v & 1 & both[i];
        from[x] = (both[i] & half) | (only_e[i] & v); next[x] = (both[i] & (v - half)) | (only_n[i] & v);)
}
static void sweep_float(void) {
    SWEEP(float, line, (float)K, < thin, float v = now[x]; shown[i] += v; from[x] = v * we[i]; next[x] = v * wn[i];)
}
static void sweep_truth(void) {
    SWEEP(double, exact, K, == 0, double v = now[x]; truth[i] += v; from[x] = v * we[i]; next[x] = v * wn[i];)
}
static unsigned bits, clock_;
static void sweep_fixed(void) {
    SWEEP(int64_t, part, (int64_t)K << bits, == 0,
        int64_t v = now[x]; int64_t half = (v + ((x ^ clock_) & 1)) >> 1; int64_t m = -(int64_t)(both[i] & 1);
        units[i] += v; from[x] = (m & half) | (-(int64_t)(only_e[i] & 1) & v); next[x] = (m & (v - half)) | (-(int64_t)(only_n[i] & 1) & v);)
    clock_++;
}

/* The flow of one pulse is kept, and the time since which it has been so. t counts changes. */
static void lazy_from(unsigned c, uint32_t t) {
    unsigned d = c / ROW, x = c % ROW, a = x, b = x; /* here x is one more than the column */
    for (; d < 2 * n - 1; d++) {
        if (a < lowest(d) + 1) a = lowest(d) + 1;
        if (b > highest(d) + 1) b = highest(d) + 1;
        if (a > b) return;
        const float *f = flow + (d - 1) * ROW, *e = we + (d - 1) * ROW, *u = wn + (d - 1) * ROW;
        float fresh[ROW + 8], *old = flow + d * ROW, *pic = shown + d * ROW;
        uint32_t *was = since + d * ROW;
        for (unsigned i = a; i <= b; i++) fresh[i] = f[i - 1] * e[i - 1] + f[i] * u[i];
        while (a <= b && fabsf(fresh[a] - old[a]) < still) a++;
        if (a > b) return;
        while (fabsf(fresh[b] - old[b]) < still) b--;
        for (unsigned i = a; i <= b; i++) pic[i] += old[i] * (float)(t - was[i]), was[i] = t, old[i] = fresh[i];
        b++;
    }
}
/* A change at c gives the two cells before it new ways: all cells they lead to. */
static void lazy(unsigned c, uint32_t t) {
    unsigned d = c / ROW, x = c % ROW - 1, y = d - x;
    if (d == 0) return;
    if (y + 1 < n && x) lazy_from(at(x - 1, y + 1), t);
    if (x + 1 < n && y) lazy_from(at(x + 1, y - 1), t);
    lazy_from(c, t);
}
static void lazy_start(void) {
    memset(flow, 0, sizeof flow), memset(since, 0, sizeof since);
    flow[1] = 1;
    for (unsigned d = 1; d < 2 * n - 1; d++) for (unsigned x = lowest(d); x <= highest(d); x++) {
        unsigned i = d * ROW + x + 1;
        flow[i] = flow[i - ROW - 1] * we[i - ROW - 1] + flow[i - ROW] * wn[i - ROW];
    }
}
static void lazy_end(uint32_t t) {
    for (unsigned d = 0; d < 2 * n - 1; d++) for (unsigned i = d * ROW + lowest(d) + 1; i <= d * ROW + highest(d) + 1; i++)
        shown[i] = (shown[i] + flow[i] * (float)(t - since[i])) * (float)K;
}

/* Added after the freeze: the float sweep with no ends to look for, at a width the compiler knows. */
static inline __attribute__((always_inline)) void whole(unsigned w) {
    float now[ROW] = {0}, next[ROW];
    now[1] = (float)K;
    for (unsigned d = 0; d < 2 * w - 1; d++) {
        const float *e = we + d * ROW, *u = wn + d * ROW;
        float *restrict pic = shown + d * ROW;
        next[0] = 0;
        for (unsigned x = 1; x <= w; x++) pic[x] += now[x];
        for (unsigned x = 1; x <= w; x++) next[x] = now[x - 1] * e[x - 1] + now[x] * u[x];
        memcpy(now, next, (w + 1) * sizeof *now);
    }
}
static void sweep_whole(void) { if (n == 16) whole(16); else if (n == 64) whole(64); else whole(256); }

/* Added after the freeze: exact flow along one diagonal, whole counts in the picture. A count is rounded by a mark
 * that moves on by the golden ratio with each change, so what is lost comes back; nothing is kept for a cell. */
static unsigned finer; /* the picture in parts of 2^-finer */
static inline __attribute__((always_inline)) void marked(unsigned bits_more) {
    const float scale = (float)(1u << bits_more);
    finer = bits_more;
    const uint32_t mark = clock_++ * 2654435769u;
    SWEEP(float, line, (float)K, < thin,
        float v = now[x]; float m = (float)((mark + i * 2246822519u) >> 8) * 0x1p-24f;
        seen[i] += (uint32_t)(int32_t)(v * scale + m); from[x] = v * we[i]; next[x] = v * wn[i];)
}
static void sweep_marked(void) { marked(0); }
static void sweep_marked1(void) { marked(1); }
static void sweep_marked2(void) { marked(2); }

static double clock_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e9 + t.tv_nsec;
}
static void clear(void) {
    memset(seen, 0, sizeof seen), memset(bit, 0, sizeof bit), memset(shown, 0, sizeof shown);
    memset(units, 0, sizeof units), memset(truth, 0, sizeof truth), clock_ = 0;
    start();
}
/* All pulses and changes; ns a change. */
static double play(void (*f)(void)) {
    clear();
    double t = clock_ns();
    for (unsigned c = 0; c < changes; c++) f(), turn(change[c]);
    return (clock_ns() - t) / changes;
}
static double play_lazy(void) {
    clear();
    lazy_start();
    double t = clock_ns();
    for (unsigned c = 0; c < changes; c++) turn(change[c]), lazy(change[c], c + 1);
    t = (clock_ns() - t) / changes;
    lazy_end(changes);
    return t;
}
static double off(int what, const double *want) {
    double worst = 0;
    for (unsigned y = 0; y < n; y++) for (unsigned x = 0; x < n; x++) {
        unsigned i = at(x, y);
        double have = what == 0 ? seen[i] : what == 3 ? ldexp(seen[i], -(int)finer) : what == 1 ? shown[i] : ldexp((double)units[i], -(int)bits);
        worst = fmax(worst, fabs(have - want[i]));
    }
    return worst;
}
static int order(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

/* The ways that are timed. Those from WHOLE on were added after the freeze, and so were the cuts above the first. */
enum { WALK, BATCH, EVEN, RANDOM, FRESH, LAZY, WHOLE, MARKED, MARKED1, MARKED2, WAYS, CUTS = 6 };
static const char *const name[WAYS] = {"walk", "sweep", "parity", "random", "float-sweep", "float-lazy", "float-whole", "marked", "marked-1-bit", "marked-2-bits"};
static void (*const go[WAYS])(void) = {walk_switch, sweep_switch, walk_parity, walk_coin, sweep_float, NULL, sweep_whole, sweep_marked, sweep_marked1, sweep_marked2};
static const float cuts[CUTS] = {1e-6f, 1e-5f, 1e-4f, 3e-4f, 1e-3f, 3e-3f};
static int has_cut(int m) { return m == FRESH || m == LAZY; }
static void cut(int k) { still = cuts[k], thin = k ? cuts[k] * (float)K : 1e-7f; }
static double once(int m) { return m == LAZY ? play_lazy() : play(go[m]); }

/* One layout: a line for each way, then the switches walked and swept against each other. */
static void errors(unsigned l) {
    static double want[CELLS];
    static uint32_t kept[CELLS], kept_bits[CELLS];
    layout(l);
    play(sweep_truth), memcpy(want, truth, sizeof want);
    for (int m = 0; m < WAYS; m++) for (int k = 0; k < (has_cut(m) ? CUTS : 1); k++) {
        cut(k), once(m);
        printf("%s/%d %.6f\n", name[m], k, off(m >= MARKED ? 3 : m >= FRESH, want));
        if (m == WALK) memcpy(kept, seen, sizeof seen), memcpy(kept_bits, bit, sizeof bit);
        if (m == BATCH) printf("differ/0 %d\n", !!memcmp(kept, seen, sizeof seen) + !!memcmp(kept_bits, bit, sizeof bit));
    }
    for (bits = 0; bits <= 20; bits++) play(sweep_fixed), printf("fixed/%u %.6f\n", bits, off(2, want));
}
/* ns a change, median of nine, all ways in turn. Walks of many pulses are timed on the first 256 changes. */
static void times(void) {
    static double took[WAYS][CUTS][TIMES];
    layout(0);
    for (int r = 0; r < TIMES; r++) for (int m = 0; m < WAYS; m++) for (int k = 0; k < (has_cut(m) ? CUTS : 1); k++) {
        changes = (m == WALK || m == EVEN || m == RANDOM) && K >= 256 ? 256 : CHANGES;
        cut(k), took[m][k][r] = once(m);
    }
    for (int m = 0; m < WAYS; m++) for (int k = 0; k < (has_cut(m) ? CUTS : 1); k++) {
        qsort(took[m][k], TIMES, sizeof(double), order);
        printf("%s/%d %.1f\n", name[m], k, took[m][k][TIMES / 2]);
    }
}

static void dump(void) {
    changes = 40;
    for (n = 16; n <= 16; n++) for (K = 1; K <= 49; K += 16) for (unsigned l = 0; l < 10; l++) {
        layout(l);
        printf("%u %u walls", n, K);
        for (unsigned y = 0; y < n; y++) for (unsigned x = 0; x < n; x++) if (first[at(x, y)]) printf(" %u,%u", x, y);
        printf(" changes");
        for (unsigned c = 0; c < changes; c++) printf(" %u,%u", change[c] % ROW - 1, change[c] / ROW - (change[c] % ROW - 1));
        play(sweep_truth), play_lazy();
        static double want[CELLS];
        play(sweep_truth), memcpy(want, truth, sizeof want);
        play(sweep_switch);
        printf(" seen");
        for (unsigned y = 0; y < n; y++) for (unsigned x = 0; x < n; x++) printf(" %u", seen[at(x, y)]);
        printf(" truth");
        for (unsigned y = 0; y < n; y++) for (unsigned x = 0; x < n; x++) printf(" %.9f", want[at(x, y)]);
        putchar('\n');
    }
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "dump")) { dump(); return 0; }
    if (argc < 4) return 2;
    changes = CHANGES, n = atoi(argv[2]), K = atoi(argv[3]);
    if (n != 16 && n != 64 && n != 256) return 2;
    if (!strcmp(argv[1], "errors") && argc == 5) errors(atoi(argv[4])); else if (!strcmp(argv[1], "times")) times(); else return 2;
    return 0;
}
