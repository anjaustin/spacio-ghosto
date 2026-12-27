/* For journal/native_four.md. Uses nothing of the library.
 * four errors N LAYOUT   the error of each way for every K
 * four times N K WAY...  ns a change; run it alone
 * four dump              small runs, for four.py */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MOST = 256, CELLS = (MOST + 2) * (MOST + 2), CHANGES = 4096, RING = 1 << 17 };
static int n, W, K, changes, middle;
static int step_[4]; /* north, east, south, west */
static uint8_t first[CELLS], wall[CELLS], mask[CELLS], inside[CELLS];
static uint8_t state[CELLS]; /* where a switch points, times 16, and its open ways */
static int change[CHANGES];
static uint64_t seed;
static uint64_t draw(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed * 0x2545F4914F6CDD1Dull; }

static int queue[RING];
static uint8_t queued[CELLS];
static unsigned head, tail;
static inline void add(int c) { if (!queued[c]) queued[c] = 1, queue[tail++ % RING] = c; }
static inline int take(void) { int c = queue[head++ % RING]; queued[c] = 0; return c; }

static void ways(int c) {
    unsigned m = 0;
    if (!inside[c]) return;
    for (int k = 0; k < 4; k++) m |= (unsigned)!wall[c + step_[k]] << k;
    mask[c] = m, state[c] = (state[c] & 0x30) | m;
}
static void begin(void) {
    memcpy(wall, first, sizeof wall);
    for (int c = 0; c < W * W; c++) ways(c);
}
static void size(int side) {
    n = side, W = n + 2, middle = (n / 2 + 1) * W + n / 2 + 1;
    step_[0] = W, step_[1] = 1, step_[2] = -W, step_[3] = -1;
    memset(inside, 0, sizeof inside), memset(mask, 0, sizeof mask);
    for (int y = 1; y <= n; y++) for (int x = 1; x <= n; x++) inside[y * W + x] = 1;
}
/* Marks what the edge reaches; returns how many open cells it does not. */
static int cut_off(uint8_t *reached) {
    static int stack[CELLS];
    int top = 0, open = 0;
    memset(reached, 0, CELLS);
    for (int c = 0; c < W * W; c++) if (inside[c] && !wall[c]) {
        open++;
        for (int k = 0; k < 4; k++) if (!inside[c + step_[k]] && !reached[c]) reached[c] = 1, stack[top++] = c;
    }
    while (top) {
        int c = stack[--top];
        open--;
        for (int k = 0; k < 4; k++) {
            int d = c + step_[k];
            if (inside[d] && !wall[d] && !reached[d]) reached[d] = 1, stack[top++] = d;
        }
    }
    return open;
}
static void layout(int l) {
    static uint8_t reached[CELLS];
    seed = 0x9E3779B97F4A7C15ull * (l + 1) + n * 1000003u;
    for (int i = 0; i < 20; i++) draw();
    do {
        for (int c = 0; c < W * W; c++) wall[c] = inside[c] && c != middle && draw() % 5 == 0;
        cut_off(reached);
    } while (!reached[middle]);
    for (int c = 0; c < W * W; c++) if (inside[c] && !reached[c]) wall[c] = 1;
    memcpy(first, wall, sizeof first);
    for (int k = 0; k < changes;) {
        int c = (draw() % n + 1) * W + draw() % n + 1, to = draw() % 5 == 0;
        if (c == middle || wall[c] == to) continue;
        wall[c] = to;
        /* Only a pocket or a cut needs the long look. */
        if (cut_off(reached)) wall[c] = !to; else change[k++] = c;
    }
}

static uint32_t seen[CELLS], chips[CELLS];
static uint8_t after[64], before_[64]; /* a switch moved on, and moved back to a way that is open */
static int go[64];
static double picture[CELLS], mass[CELLS], truth[CELLS];
static const double part[16] = {0, 1, 1, .5, 1, .5, .5, 1. / 3, 1, .5, .5, 1. / 3, .5, 1. / 3, 1. / 3, .25};
static unsigned units;
static double cut;
static uint32_t now_; /* changes so far */

static void tables(void) {
    for (int p = 0; p < 4; p++) for (int m = 1; m < 16; m++) {
        int q = p;
        do q = (q + 1) & 3; while (!(m >> q & 1));
        after[p << 4 | m] = q << 4 | m;
        for (q = p; !(m >> q & 1);) q = (q + 3) & 3;
        before_[p << 4 | m] = q << 4 | m;
    }
}
static void walk(void) {
    for (int s = 0; s < 64; s++) go[s] = step_[s >> 4];
    for (int p = 0; p < K; p++) for (int c = middle, s; (s = state[c]);) seen[c]++, state[c] = s = after[s], c += go[s];
}
static void coin(void) {
    for (int p = 0; p < K; p++) for (int c = middle; mask[c];) {
        seen[c]++;
        unsigned k;
        do k = draw() >> 62; while (!(mask[c] >> k & 1));
        c += step_[k];
    }
}
static void batch(void) {
    chips[middle] += K, add(middle);
    while (head != tail) {
        int c = take();
        uint32_t v = chips[c], ways_ = __builtin_popcount(mask[c]);
        chips[c] = 0, seen[c] += v;
        uint32_t each = v / ways_, left = v % ways_;
        if (each) {
            state[c] = before_[state[c]]; /* once round ends at the open way before it, should its own be shut */
            for (int k = 0; k < 4; k++) if (mask[c] >> k & 1) {
                int d = c + step_[k];
                if (inside[d]) chips[d] += each, add(d);
            }
        }
        for (; left; left--) {
            state[c] = after[state[c]];
            int d = c + step_[state[c] >> 4];
            if (inside[d]) chips[d]++, add(d);
        }
    }
}
static void topple(void) {
    while (head != tail) {
        int c = take();
        uint32_t v = chips[c], ways_ = __builtin_popcount(mask[c]);
        if (v < ways_) continue;
        uint32_t each = ways_ == 3 ? v / 3 : v >> (ways_ >> 1);
        chips[c] = v - each * ways_, seen[c] += each * ways_;
        for (int k = 0; k < 4; k++) if (mask[c] >> k & 1) {
            int d = c + step_[k];
            if (!inside[d]) continue;
            chips[d] += each;
            if (chips[d] >= (unsigned)__builtin_popcount(mask[d])) add(d);
        }
    }
}
static void sand(void) { chips[middle] += (uint32_t)K << units; add(middle); topple(); }
static void spill(void) {
    while (head != tail) {
        int c = take();
        double v = mass[c], each = v * part[mask[c]];
        mass[c] = 0, picture[c] += v;
        for (int k = 0; k < 4; k++) if (mask[c] >> k & 1) {
            int d = c + step_[k];
            if (!inside[d]) continue;
            mass[d] += each;
            if (mass[d] > cut) add(d);
        }
    }
}
static void push(void) { mass[middle] += K; if (mass[middle] > cut) add(middle); spill(); }

/* The flow as level[c]: visits of one pulse, over the open ways of c. Zero in walls. off_[c] is what is missing there. */
static double level[CELLS], off_[CELLS];
static uint32_t since[CELLS];
static inline int degree(int c) { return __builtin_popcount(mask[c]); }
static inline void settle(int c) { picture[c] += degree(c) * level[c] * (now_ - since[c]), since[c] = now_; }
static double missing(int c) {
    double r = c == middle;
    for (int k = 0; k < 4; k++) if (mask[c] >> k & 1 && inside[c + step_[k]]) r += level[c + step_[k]];
    return r - degree(c) * level[c];
}
static void relax(void) {
    while (head != tail) {
        int c = take();
        double d = off_[c] * part[mask[c]];
        settle(c);
        level[c] += d, off_[c] = 0;
        for (int k = 0; k < 4; k++) if (mask[c] >> k & 1) {
            int e = c + step_[k];
            if (!inside[e]) continue;
            off_[e] += d;
            if (fabs(off_[e]) > cut) add(e);
        }
    }
}

/* Conjugate gradients. Links are 1 between open cells; the border and walls hold 0. */
#define SOLVER(T, NAME) \
static T NAME##_v[CELLS], NAME##_r[CELLS], NAME##_p[CELLS], NAME##_q[CELLS], NAME##_e[CELLS], NAME##_u[CELLS], NAME##_g[CELLS], NAME##_sum[CELLS]; \
static void NAME##_links(int c) { \
    if (!inside[c]) return; \
    int o = !wall[c]; \
    NAME##_g[c] = o ? degree(c) : 1; \
    NAME##_e[c] = o && inside[c + 1] && !wall[c + 1], NAME##_u[c] = o && inside[c + W] && !wall[c + W]; \
    if (!o) NAME##_v[c] = 0; \
} \
static void NAME##_all(void) { \
    memset(NAME##_e, 0, sizeof NAME##_e), memset(NAME##_u, 0, sizeof NAME##_u), memset(NAME##_g, 0, sizeof NAME##_g); \
    memset(NAME##_v, 0, sizeof NAME##_v), memset(NAME##_p, 0, sizeof NAME##_p), memset(NAME##_sum, 0, sizeof NAME##_sum); \
    for (int c = 0; c < W * W; c++) NAME##_links(c); \
} \
static T NAME##_times(const T *restrict p, T *restrict q) { \
    T dot = 0; \
    for (int y = 1; y <= n; y++) for (int c = y * W + 1; c <= y * W + n; c++) { \
        q[c] = NAME##_g[c] * p[c] - NAME##_e[c] * p[c + 1] - NAME##_e[c - 1] * p[c - 1] - NAME##_u[c] * p[c + W] - NAME##_u[c - W] * p[c - W]; \
        dot += p[c] * q[c]; \
    } \
    return dot; \
} \
static void NAME##_mend(T small) { \
    NAME##_times(NAME##_v, NAME##_q); \
    T rr = 0; \
    for (int y = 1; y <= n; y++) for (int c = y * W + 1; c <= y * W + n; c++) { \
        T r = (T)(c == middle) - NAME##_q[c]; \
        NAME##_r[c] = NAME##_p[c] = r, rr += r * r; \
    } \
    for (int i = 0; rr > small * small && i < 20 * n; i++) { \
        T a = rr / NAME##_times(NAME##_p, NAME##_q), old = rr; \
        rr = 0; \
        for (int y = 1; y <= n; y++) for (int c = y * W + 1; c <= y * W + n; c++) { \
            NAME##_v[c] += a * NAME##_p[c]; \
            T r = NAME##_r[c] - a * NAME##_q[c]; \
            NAME##_r[c] = r, rr += r * r; \
        } \
        T b = rr / old; \
        for (int y = 1; y <= n; y++) for (int c = y * W + 1; c <= y * W + n; c++) NAME##_p[c] = NAME##_r[c] + b * NAME##_p[c]; \
    } \
} \
static void NAME##_show(void) { \
    for (int y = 1; y <= n; y++) for (int c = y * W + 1; c <= y * W + n; c++) NAME##_sum[c] += NAME##_g[c] * NAME##_v[c]; \
}
#pragma clang fp reassociate(on) contract(fast)
SOLVER(float, quick)
SOLVER(double, exact)

/* Added after the freeze: solvers that carry what they leave undone into the next change, so that it is not lost.
 * CARRY is plain conjugate gradients. GRIDS has several grids for a first guess: each cell of a coarser one is four of
 * the finer, its links the sum of theirs, and all are mended only where a wall moved. */
enum { DEPTH = 8 };
static int side[DEPTH], wide[DEPTH], depth;
static float G[DEPTH][CELLS], E[DEPTH][CELLS], U[DEPTH][CELLS], I[DEPTH][CELLS], Z[DEPTH][CELLS], F_[DEPTH][CELLS], Q[DEPTH][CELLS];
static float flow_[CELLS], left_[CELLS], dir[CELLS], image[CELLS];
#define EACH(l) for (int y = 1; y <= side[l]; y++) for (int c = y * wide[l] + 1; c <= y * wide[l] + side[l]; c++)
static void fine(int c) {
    if (!inside[c]) return;
    int o = !wall[c];
    G[0][c] = o ? degree(c) : 0, I[0][c] = o ? 1.f / degree(c) : 0;
    E[0][c] = o && inside[c + 1] && !wall[c + 1], U[0][c] = o && inside[c + W] && !wall[c + W];
}
static void coarse(int l, int x, int y) { /* from 0 */
    int w = wide[l - 1], c = (y + 1) * wide[l] + x + 1, a = (2 * y + 1) * w + 2 * x + 1;
    const float *g = G[l - 1], *e = E[l - 1], *u = U[l - 1];
    G[l][c] = g[a] + g[a + 1] + g[a + w] + g[a + w + 1] - 2 * (e[a] + e[a + w] + u[a] + u[a + 1]);
    I[l][c] = G[l][c] > 0 ? 1 / G[l][c] : 0;
    E[l][c] = e[a + 1] + e[a + w + 1], U[l][c] = u[a + w] + u[a + w + 1];
}
static void grids_turn(int c) {
    int xs[5], ys[5];
    for (int k = 0; k < 5; k++) {
        int d = k < 4 ? c + step_[k] : c;
        fine(d);
        if (!inside[d]) d = c;
        xs[k] = d % W - 1, ys[k] = d / W - 1;
    }
    for (int l = 1; l < depth; l++) for (int k = 0; k < 5; k++) xs[k] /= 2, ys[k] /= 2, coarse(l, xs[k], ys[k]);
}
static void grids_all(void) {
    memset(G, 0, sizeof G), memset(E, 0, sizeof E), memset(U, 0, sizeof U), memset(I, 0, sizeof I), memset(Z, 0, sizeof Z);
    for (depth = 0; depth < DEPTH && n >> depth >= 2; depth++) side[depth] = n >> depth, wide[depth] = side[depth] + 2;
    for (int c = 0; c < W * W; c++) fine(c);
    for (int l = 1; l < depth; l++) for (int y = 0; y < side[l]; y++) for (int x = 0; x < side[l]; x++) coarse(l, x, y);
}
static inline float stencil(int l, const float *p, int c) {
    int w = wide[l];
    return G[l][c] * p[c] - E[l][c] * p[c + 1] - E[l][c - 1] * p[c - 1] - U[l][c] * p[c + w] - U[l][c - w] * p[c - w];
}
static void smooth(int l) {
    float *restrict z = Z[l], *restrict q = Q[l];
    EACH(l) q[c] = F_[l][c] - stencil(l, z, c);
    EACH(l) z[c] += .7f * I[l][c] * q[c];
}
static void cycle(int l) {
    float *restrict z = Z[l], *restrict q = Q[l];
    EACH(l) z[c] = .7f * I[l][c] * F_[l][c];
    if (l == depth - 1) { for (int i = 0; i < 6; i++) smooth(l); return; }
    EACH(l) q[c] = F_[l][c] - stencil(l, z, c);
    int w = wide[l];
    for (int y = 0; y < side[l + 1]; y++) for (int x = 0; x < side[l + 1]; x++) {
        int a = (2 * y + 1) * w + 2 * x + 1;
        F_[l + 1][(y + 1) * wide[l + 1] + x + 1] = q[a] + q[a + 1] + q[a + w] + q[a + w + 1];
    }
    cycle(l + 1);
    for (int y = 0; y < side[l + 1]; y++) for (int x = 0; x < side[l + 1]; x++) {
        int a = (2 * y + 1) * w + 2 * x + 1;
        float v = 1.4f * Z[l + 1][(y + 1) * wide[l + 1] + x + 1];
        z[a] += v, z[a + 1] += v, z[a + w] += v, z[a + w + 1] += v;
    }
    smooth(l);
}
static float guess(int grids) { /* Z[0] from what is left, and their product */
    float dot = 0;
    if (grids) { memcpy(F_[0], left_, sizeof left_), cycle(0); } else EACH(0) Z[0][c] = I[0][c] * left_[c];
    EACH(0) { Z[0][c] = I[0][c] > 0 ? Z[0][c] : 0; dot += Z[0][c] * left_[c]; }
    return dot;
}
static float owed[CELLS];
static void carried(int grids, float small) {
    float rr = 0;
    owed[middle] += 1;
    EACH(0) { float r = owed[c] - (I[0][c] > 0 ? stencil(0, flow_, c) : 0); left_[c] = r; rr += I[0][c] > 0 ? r * r : 0; }
    float rz = 0;
    for (int i = 0; rr > small * small && i < 20 * n; i++) {
        float old = rz, dot = 0;
        rz = guess(grids);
        float b = i ? rz / old : 0;
        EACH(0) dir[c] = Z[0][c] + b * dir[c];
        EACH(0) { image[c] = stencil(0, dir, c); dot += dir[c] * image[c]; }
        float a = rz / dot;
        rr = 0;
        EACH(0) { flow_[c] += a * dir[c]; float r = left_[c] - a * image[c]; left_[c] = r; rr += I[0][c] > 0 ? r * r : 0; }
    }
    EACH(0) { owed[c] = left_[c]; quick_sum[c] += G[0][c] * flow_[c]; }
}
static void carry_turn(int c) { /* after ways(): what is owed in a new wall goes back to the middle */
    if (wall[c]) owed[middle] += owed[c], owed[c] = flow_[c] = dir[c] = 0;
    grids_turn(c);
}

enum { WALK, BATCH, COIN, SAND, PUSH, RELAX, SOLVE, CARRY, GRIDS, WAYS, CUTS = 6 };
static const char *const name[WAYS] = {"walk", "batch", "random", "sand", "push", "relax", "solve", "carry", "grids"};
static const int cuts_of[WAYS] = {1, 1, 1, 4, 6, 6, 4, 6, 6};
static const double push_cut[] = {.1, .3, 1, 3, 10, 30}, relax_cut[] = {1e-2, 3e-3, 1e-3, 3e-4, 1e-4, 1e-5}, solve_cut[] = {1e-2, 1e-3, 1e-4, 1e-5},
    carry_cut[] = {10, 3, 1, .3, .1, 1e-2};

static void turn(int m, int c) {
    int touched[5] = {c, c + step_[0], c + step_[1], c + step_[2], c + step_[3]};
    now_++;
    if (m == RELAX) for (int k = 0; k < 5; k++) if (inside[touched[k]]) settle(touched[k]);
    if (!wall[c] && (m == SAND || m == PUSH)) { /* what waits where a wall comes goes to its neighbours first */
        double each = mass[c] * part[mask[c]];
        mass[c] = 0;
        for (int k = 0; k < 4; k++) if (mask[c] >> k & 1 && inside[c + step_[k]]) mass[c + step_[k]] += each;
        for (int k = 0; chips[c]; k = (k + 1) & 3) if (mask[c] >> k & 1) { chips[c]--; if (inside[c + step_[k]]) chips[c + step_[k]]++; }
    }
    wall[c] ^= 1;
    for (int k = 0; k < 5; k++) ways(touched[k]);
    if (m == SOLVE) for (int k = 0; k < 5; k++) quick_links(touched[k]);
    if (m >= CARRY) carry_turn(c);
    if (m == RELAX && wall[c]) level[c] = off_[c] = 0;
    for (int k = 0; k < 5; k++) {
        int d = touched[k];
        if (!inside[d] || wall[d]) continue;
        if (m == SAND && chips[d] >= (unsigned)degree(d)) add(d);
        if (m == PUSH && mass[d] > cut) add(d);
        if (m == RELAX) { off_[d] = missing(d); if (fabs(off_[d]) > cut) add(d); }
    }
}
static double clock_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e9 + t.tv_nsec;
}
static uint32_t before[CELLS]; /* sand as counted, for the witness */
/* All pulses and changes, and the picture at the end; ns a change. */
static double play(int m, int k) {
    memset(seen, 0, sizeof seen), memset(chips, 0, sizeof chips), memset(state, 0, sizeof state), memset(picture, 0, sizeof picture);
    memset(mass, 0, sizeof mass), memset(off_, 0, sizeof off_), memset(since, 0, sizeof since), memset(queued, 0, sizeof queued);
    head = tail = now_ = 0, units = m == SAND ? k : 0;
    cut = m == PUSH ? push_cut[k] : m == RELAX ? relax_cut[k] : 0;
    begin();
    if (m >= RELAX) {
        exact_all(), exact_mend(1e-12);
        for (int c = 0; c < W * W; c++) level[c] = exact_v[c];
        quick_all();
        for (int c = 0; c < W * W; c++) quick_v[c] = flow_[c] = exact_v[c];
        grids_all(), memset(owed, 0, sizeof owed), memset(dir, 0, sizeof dir);
    }
    float small = m == SOLVE ? solve_cut[k] : m >= CARRY ? carry_cut[k] : 0;
    double t = clock_ns();
    for (int i = 0; i < changes; i++) {
        switch (m) {
        case WALK: walk(); break;
        case BATCH: batch(); break;
        case COIN: coin(); break;
        case SAND: sand(); break;
        case PUSH: push(); break;
        case RELAX: relax(); break;
        case SOLVE: quick_mend(small), quick_show(); break;
        default: carried(m == GRIDS, small);
        }
        turn(m, change[i]);
    }
    t = (clock_ns() - t) / changes;
    begin();
    for (int i = 0; i < changes; i++) wall[change[i]] ^= 1; /* the last walls are those after the last change */
    for (int c = 0; c < W * W; c++) ways(c);
    if (m == SAND || m == PUSH) {
        head = tail = 0, memset(queued, 0, sizeof queued), cut = 1e-7;
        memcpy(before, seen, sizeof before);
        for (int c = 0; c < W * W; c++) if (inside[c]) {
            if (m == SAND) mass[c] = ldexp(chips[c], -(int)units), picture[c] = ldexp(seen[c], -(int)units);
            if (!wall[c] && mass[c] > cut) add(c);
        }
        spill();
    } else if (m == RELAX) for (int c = 0; c < W * W; c++) { if (inside[c] && !wall[c]) settle(c); picture[c] *= K; }
    else if (m >= SOLVE) for (int c = 0; c < W * W; c++) picture[c] = (double)quick_sum[c] * K;
    else for (int c = 0; c < W * W; c++) picture[c] = seen[c];
    return t;
}
static void solve_truth(void) { /* for one pulse a change */
    begin(), exact_all();
    for (int i = 0; i < changes; i++) {
        exact_mend(1e-10), exact_show();
        int c = change[i];
        wall[c] ^= 1;
        ways(c);
        for (int k = 0; k < 4; k++) ways(c + step_[k]);
        exact_links(c);
        for (int k = 0; k < 4; k++) exact_links(c + step_[k]);
    }
    memcpy(truth, exact_sum, sizeof truth);
}
static double worst(void) {
    double w = 0;
    for (int c = 0; c < W * W; c++) if (inside[c]) w = fmax(w, fabs(picture[c] - K * truth[c]));
    return w;
}
static int order(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

int main(int argc, char **argv) {
    static uint32_t kept[CELLS];
    static uint8_t kept_state[CELLS];
    tables();
    if (argc == 2 && !strcmp(argv[1], "dump")) {
        size(8), changes = 12;
        for (K = 1; K <= 9; K += 4) for (int l = 0; l < 10; l++) {
            layout(l), solve_truth();
            printf("%d %d walls", n, K);
            for (int c = 0; c < W * W; c++) if (inside[c] && first[c]) printf(" %d,%d", c % W - 1, c / W - 1);
            printf(" changes");
            for (int i = 0; i < changes; i++) printf(" %d,%d", change[i] % W - 1, change[i] / W - 1);
            printf(" seen"), play(BATCH, 0);
            for (int c = 0; c < W * W; c++) if (inside[c]) printf(" %u", seen[c]);
            printf(" sand"), play(SAND, 0);
            for (int c = 0; c < W * W; c++) if (inside[c]) printf(" %u", before[c]);
            printf(" truth");
            for (int c = 0; c < W * W; c++) if (inside[c]) printf(" %.9f", K * truth[c]);
            putchar('\n');
        }
        return 0;
    }
    if (argc < 4) return 2;
    size(atoi(argv[2])), changes = n == 256 ? 1024 : CHANGES;
    if (!strcmp(argv[1], "errors")) {
        layout(atoi(argv[3])), solve_truth();
        for (K = 1; K <= 64; K *= 4) for (int m = 0; m < WAYS; m++) for (int k = 0; k < cuts_of[m]; k++) {
            static double one[WAYS][CUTS]; /* the last two do the same whatever K is */
            static double fair;
            if (K > 4 && (m == SAND || m == PUSH) && one[m][k] > 3 * fair) continue; /* at K = 4 far worse than the switches */
            if (m < RELAX || K == 1) play(m, k), one[m][k] = worst();
            if (m == WALK && K <= 4) fair = one[m][k];
            printf("%d/%s/%d %.6f\n", K, name[m], k, m < RELAX ? one[m][k] : one[m][k] * K);
            if (m == WALK) {
                double all = 0;
                for (int c = 0; c < W * W; c++) all += seen[c];
                printf("%d/steps/0 %.3f\n", K, all / ((double)K * changes));
                memcpy(kept, seen, sizeof seen), memcpy(kept_state, state, sizeof state);
            }
            if (m == BATCH) printf("%d/differ/0 %d\n", K, !!memcmp(kept, seen, sizeof seen) + !!memcmp(kept_state, state, sizeof state));
        }
    } else if (!strcmp(argv[1], "times")) {
        int rounds = n == 256 ? 3 : 9;
        static double took[WAYS][CUTS][9];
        K = atoi(argv[3]), layout(0);
        static uint8_t want[WAYS][CUTS];
        for (int m = 0; m < WAYS; m++) for (int k = 0; k < cuts_of[m]; k++) for (int a = 4; a < argc; a++) {
            char s[32];
            snprintf(s, sizeof s, "%s/%d", name[m], k);
            want[m][k] |= !strcmp(s, argv[a]);
        }
        for (int r = 0; r < rounds; r++) for (int m = 0; m < WAYS; m++) for (int k = 0; k < cuts_of[m]; k++) if (want[m][k]) took[m][k][r] = play(m, k);
        for (int m = 0; m < WAYS; m++) for (int k = 0; k < cuts_of[m]; k++) if (want[m][k]) {
            qsort(took[m][k], rounds, sizeof(double), order);
            printf("%s/%d %.1f\n", name[m], k, took[m][k][rounds / 2]);
        }
    } else return 2;
    return 0;
}
