/* For journal/native_odds.md: counts of pulses as answers to questions about chance.
 *
 *   odds size W H      part A for one shape: bare, one wire, two wires, 10 drawn cases of each; a line for each case
 *   odds dump          the 4 by 4 cases of part A at 2,000 pulses, for odds.py
 *   odds many          part C, on the runtime; ODDS_BACKEND=scalar for scalar
 *   odds time          part D
 *
 * Parts A and the exact counts use nothing of the library. Exits 1 if a run cannot be made. */
#include "sg.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MAX = SG_SITES, PROGRAM = SG_TICKS };
typedef struct { unsigned w, h, n, wires, s[2], d[2]; } net;
static double G[MAX][MAX], A[MAX][2 * MAX];

static uint64_t seed;
static uint64_t draw(void) { /* splitmix64 */
    uint64_t z = seed += 0x9e3779b97f4a7c15u;
    z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9u;
    z = (z ^ z >> 27) * 0x94d049bb133111ebu;
    return z ^ z >> 31;
}

/* G = (I - P)^-1, eliminated on the diagonal. Every pivot is positive exactly when every expected count is finite. */
static int solve(const net *g) {
    unsigned n = g->n;
    for (unsigned u = 0; u < n; u++) {
        memset(A[u], 0, sizeof A[u]);
        A[u][u] = A[u][n + u] = 1;
    }
    for (unsigned u = 0; u < n; u++) {
        if (u % g->w + 1 < g->w) A[u][u + 1] -= .5;
        if (u + g->w < n) A[u][u + g->w] -= .5;
    }
    for (unsigned k = 0; k < g->wires; k++) A[g->s[k]][g->d[k]] -= 1;
    for (unsigned k = 0; k < n; k++) {
        double p = A[k][k];
        if (p < 1e-9) return 0;
        for (unsigned c = k; c < 2 * n; c++) A[k][c] /= p;
        for (unsigned r = 0; r < n; r++) {
            double f = A[r][k];
            if (r == k || f == 0) continue;
            for (unsigned c = k; c < 2 * n; c++) A[r][c] -= f * A[k][c];
        }
    }
    for (unsigned u = 0; u < n; u++) memcpy(G[u], A[u] + n, n * sizeof(double));
    return 1;
}

static double bound(const net *g) {
    double worst = 0;
    for (unsigned v = 0; v < g->n; v++) {
        double sum = 0;
        for (unsigned u = 0; u < g->n; u++)
            sum += fabs((u + g->w < g->n ? G[u + g->w][v] : 0) - (u % g->w + 1 < g->w ? G[u + 1][v] : 0));
        if (sum / 2 > worst) worst = sum / 2;
    }
    return worst;
}

static void drawn(net *g, unsigned w, unsigned h, unsigned wires) {
    for (;;) {
        *g = (net){w, h, w * h, wires, {0}, {0}};
        for (unsigned k = 0; k < wires; k++) g->s[k] = draw() % g->n, g->d[k] = draw() % g->n;
        if (!solve(g)) continue;
        double all = 0;
        for (unsigned v = 0; v < g->n; v++) all += G[0][v];
        if (all <= 1000) return;
    }
}

/* One pulse and all that its wires send after it, each to its end before the next. */
static void pulse(const net *g, uint8_t *bit, uint64_t *seen, unsigned at, int coins) {
    static unsigned stack[1 << 20];
    unsigned top = 0;
    stack[top++] = at;
    while (top) {
        unsigned v = stack[--top];
        for (;;) {
            seen[v]++;
            for (unsigned k = 0; k < g->wires; k++) if (g->s[k] == v) {
                if (top == 1 << 20) { fprintf(stderr, "stack\n"); exit(1); }
                stack[top++] = g->d[k];
            }
            unsigned east = coins ? draw() >> 63 : bit[v];
            bit[v] ^= 1;
            if (east) { if (v % g->w + 1 == g->w) break; v++; }
            else { if (v + g->w >= g->n) break; v += g->w; }
        }
    }
}

static double error(const net *g, const uint64_t *seen, const double *exact, double pulses) {
    double worst = 0;
    for (unsigned v = 0; v < g->n; v++) {
        double e = fabs((double)seen[v] - pulses * exact[v]);
        if (e > worst) worst = e;
    }
    return worst;
}

static int checked(unsigned t) {
    if (t <= 2000) return 1;
    for (unsigned p = 1000; p <= 1000000; p *= 10) if (t == p || t == 2 * p || t == 5 * p) return 1;
    return 0;
}

static void size(unsigned w, unsigned h, int dump) {
    for (unsigned wires = 0; wires < 3; wires++) for (unsigned c = 0; c < 10; c++) {
        seed = w * 1000003u + h * 10007u + wires * 101u + c;
        net g;
        drawn(&g, w, h, wires);
        uint8_t bit[MAX];
        uint64_t seen[MAX] = {0}, coin[MAX] = {0};
        for (unsigned v = 0; v < g.n; v++) bit[v] = draw() >> 63;
        printf("%s %u %u wires %u case %u", dump ? "dump" : "size", w, h, wires, c);
        for (unsigned k = 0; k < wires; k++) printf(" %u>%u", g.s[k], g.d[k]);
        if (dump) {
            printf(" start ");
            for (unsigned v = 0; v < g.n; v++) putchar('0' + bit[v]);
        }
        double early = 0, late = 0, most = bound(&g);
        unsigned last = dump ? 2000 : 1000000;
        for (unsigned t = 1; t <= last; t++) {
            pulse(&g, bit, seen, 0, 0);
            if (!checked(t)) continue;
            double e = error(&g, seen, G[0], t);
            if (t < 20000) early = fmax(early, e); else late = fmax(late, e);
        }
        if (dump) {
            printf(" bound %.12f error %.12f seen", most, early);
            for (unsigned v = 0; v < g.n; v++) printf(" %llu", (unsigned long long)seen[v]);
            putchar('\n');
            continue;
        }
        for (unsigned t = 1; t <= last; t++) pulse(&g, bit, coin, 0, 1);
        double all = 0;
        for (unsigned v = 0; v < g.n; v++) all += G[0][v];
        printf(" visits-a-pulse %.2f bound %.3f before %.3f after %.3f coins %.1f\n", all, most, early, late,
               error(&g, coin, G[0], last));
        fflush(stdout);
    }
}

typedef struct { uint64_t seen[MAX], in, out, pulses[2]; sg_error rc; } result;
static sg_step trace[PROGRAM];

/* Programs one after another. Port k takes a pulse on ticks from[k], from[k] + gap, ... below until, count[k] in all. */
static void many(sg_runtime *rt, const net *g, unsigned delay, unsigned ports, const unsigned *port, const unsigned *from,
                 unsigned gap, unsigned until, const unsigned *count, unsigned programs, sg_plane state, result *r) {
    memset(r, 0, sizeof *r);
    for (unsigned q = 0; q < programs && !r->rc; q++) {
        sg_program *p = sg_program_new(PROGRAM);
        sg_error rc = sg_grid(p, g->w, g->h);
        unsigned put = 0;
        for (unsigned k = 0; k < ports; k++) for (unsigned t = from[k]; !rc && t < until && r->pulses[k] < count[k]; t += gap)
            rc = sg_drive(p, t, port[k]), r->pulses[k]++, put++;
        for (unsigned k = 0; k < g->wires; k++) for (unsigned t = 0; !rc && t + delay < PROGRAM; t++)
            rc = sg_wire(p, t, g->s[k], t + delay, g->d[k]);
        if (!rc) rc = sg_execute(rt, p, &state, trace, PROGRAM, NULL);
        sg_program_free(p);
        r->rc = rc;
        if (rc || !put) break;
        r->in += put;
        for (unsigned t = 0; t < PROGRAM; t++) for (unsigned v = 0; v < g->n; v++) {
            if (!(trace[t].active.w[v / 64] >> v % 64 & 1)) continue;
            unsigned east = state.w[v / 64] >> v % 64 & 1;
            state.w[v / 64] ^= 1ull << v % 64;
            r->seen[v]++;
            r->out += east ? v % g->w + 1 == g->w : v + g->w >= g->n;
            for (unsigned k = 0; k < g->wires; k++) r->in += g->s[k] == v && t + delay < PROGRAM;
        }
        if (memcmp(&state, &trace[PROGRAM - 1].bits, sizeof state)) { fprintf(stderr, "switches differ\n"); exit(1); }
    }
}

static sg_plane start(const net *g, uint8_t *bit) {
    sg_plane s = {{0}};
    for (unsigned v = 0; v < g->n; v++) bit[v] = draw() >> 63, s.w[v / 64] |= (uint64_t)bit[v] << v % 64;
    return s;
}

static void say(const net *g, const result *r, uint8_t *bit, const unsigned *port) {
    double exact[MAX];
    uint64_t one[MAX] = {0};
    for (unsigned v = 0; v < g->n; v++) exact[v] = r->pulses[0] * G[port[0]][v] + r->pulses[1] * G[port[1]][v];
    for (unsigned k = 0; k < 2; k++) for (uint64_t t = 0; t < r->pulses[k]; t++) pulse(g, bit, one, port[k], 0);
    if (r->rc) { printf(" refused %s\n", sg_error_text(r->rc)); return; }
    printf(" pulses %llu lost %llu error %.3f bound %.3f as-one-at-a-time %s\n", (unsigned long long)(r->pulses[0] + r->pulses[1]),
           (unsigned long long)(r->in - r->out), error(g, r->seen, exact, 1), bound(g), memcmp(one, r->seen, sizeof one) ? "no" : "yes");
}

static int all_many(void) {
    const char *name = getenv("ODDS_BACKEND");
    sg_runtime *rt;
    if (sg_open(&rt, name && !strcmp(name, "scalar") ? SG_SCALAR : SG_NEON)) return 1;
    const unsigned heights[] = {6, 20, 64};
    result r;
    uint8_t bit[MAX];
    for (unsigned k = 0; k < 3; k++) {
        net g = {6, heights[k], 6 * heights[k], 0, {0}, {0}};
        solve(&g);
        unsigned rest = PROGRAM - g.w - g.h;
        for (unsigned kind = 0; kind < 3; kind++) {
            seed = 7000 + 10 * k + kind;
            sg_plane s = start(&g, bit);
            const unsigned port[2] = {kind ? 1 : 0, kind ? 6 : 0}, from[2] = {0, kind == 2}, count[2] = {kind ? 3000 : 6000, kind ? 3000 : 0};
            many(rt, &g, 0, kind ? 2 : 1, port, from, kind ? 2 : 1, rest, count, 100, s, &r);
            printf("%s 6 %u", kind == 0 ? "every-tick" : kind == 1 ? "two-ports-same-ticks" : "two-ports-alternate", g.h);
            say(&g, &r, bit, port);
        }
    }
    for (unsigned k = 0; k < 2; k++) for (unsigned c = 0; c < 40; c++) {
        seed = 9000 + 100 * k + c;
        net g;
        do drawn(&g, 6, heights[k], 1); while (!g.d[0] || (g.d[0] % 6 && g.d[0] / 6));
        unsigned delay = 1 + draw() % 12;
        uint64_t keep = seed;
        for (unsigned gap = 1; gap <= 64; gap *= 2) {
            seed = keep;
            sg_plane s = start(&g, bit);
            const unsigned port[2] = {0, 0}, from[2] = {0, 0}, count[2] = {1u << 30, 0};
            many(rt, &g, delay, 1, port, from, gap, 320, count, 20, s, &r);
            printf("wire 6 %u case %u %u>%u delay %u gap %u", g.h, c, g.s[0], g.d[0], delay, gap);
            say(&g, &r, bit, port);
        }
    }
    sg_close(rt);
    return 0;
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e9 + t.tv_nsec;
}
static int order(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

static int times(void) {
    enum { W = 6, H = 64, REPEAT = 2000 };
    static double e[W * H];
    volatile double sink = 0;
    double direct[9], machine[9];
    sg_runtime *rt;
    if (sg_open(&rt, SG_NEON)) return 1;
    sg_program *p = sg_program_new(PROGRAM);
    if (sg_grid(p, W, H)) return 1;
    for (unsigned t = 0; t < PROGRAM - W - H; t++) if (sg_drive(p, t, 0)) return 1;
    for (unsigned k = 0; k < 9; k++) {
        double t0 = now();
        for (unsigned q = 0; q < REPEAT; q++) {
            e[0] = 1 + sink * 0;
            for (unsigned v = 1; v < W * H; v++) e[v] = (v % W ? e[v - 1] / 2 : 0) + (v >= W ? e[v - W] / 2 : 0);
            sink = e[W * H - 1];
        }
        double t1 = now();
        sg_plane s = {{0}};
        for (unsigned q = 0; q < REPEAT; q++) {
            if (sg_execute(rt, p, &s, trace, PROGRAM, NULL)) return 1;
            s = trace[PROGRAM - 1].bits;
        }
        direct[k] = (t1 - t0) / REPEAT, machine[k] = (now() - t1) / REPEAT;
    }
    qsort(direct, 9, sizeof(double), order), qsort(machine, 9, sizeof(double), order);
    printf("time 6 64 direct-ns %.0f program-ns %.0f pulses-a-program %u\n", direct[4], machine[4], PROGRAM - W - H);
    sg_program_free(p), sg_close(rt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 4 && !strcmp(argv[1], "size")) return size(atoi(argv[2]), atoi(argv[3]), 0), 0;
    if (argc == 2 && !strcmp(argv[1], "dump")) return size(4, 4, 1), 0;
    if (argc == 2 && !strcmp(argv[1], "many")) return all_many();
    if (argc == 2 && !strcmp(argv[1], "time")) return times();
    return 2;
}
