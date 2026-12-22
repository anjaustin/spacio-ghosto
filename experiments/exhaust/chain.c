/* Part 2 of journal/exhaust.md: N layout-2 cells stacked northward in one
 * grid of 3 by 3N. Only cell 0 is driven; the others receive what leaves the
 * cell below. One line per N, downstream setting and key:
 *
 *   N setting key failures | distinct crossings, downstream, last cell |
 *   one-switch pairs that differ in each | pairs with one crossing that differ downstream
 *
 *   chain BACKEND */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sg.h"

enum { TICKS = 40, STATES = 512, MAXE = 96 };
/* A crossing or an exit as one number: tick, site, direction. */
typedef struct { uint64_t final; unsigned n; uint32_t e[MAXE]; } observed;
static observed crossing[STATES], down[STATES], last[STATES];

static void note(observed *o, unsigned t, unsigned site, unsigned dir) {
    if (o->n == MAXE) { fprintf(stderr, "too many exits\n"); exit(2); }
    o->e[o->n++] = t << 16 | site << 1 | dir;
}
static int same(const observed *a, const observed *b) { return !memcmp(a, b, sizeof *a); }
static int order(const void *a, const void *b) { return memcmp(a, b, sizeof(observed)); }
static unsigned distinct(const observed *x) {
    static observed sorted[STATES];
    memcpy(sorted, x, sizeof sorted);
    qsort(sorted, STATES, sizeof *sorted, order);
    unsigned n = 1;
    for (unsigned i = 1; i < STATES; i++) n += !same(&sorted[i], &sorted[i - 1]);
    return n;
}

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "usage: chain BACKEND\n"); return 2; }
    sg_runtime *rt;
    sg_error rc = sg_open(&rt, !strcmp(argv[1], "scalar") ? SG_SCALAR : !strcmp(argv[1], "neon") ? SG_NEON : SG_OPENCL);
    if (rc) { fprintf(stderr, "%s: %s\n", argv[1], sg_error_text(rc)); return 1; }
    static const unsigned frame[5][2] = {{1, 3}, {2, 0}, {6, 0}, {7, 2}, {9, 6}};
    for (unsigned N = 2; N <= 4; N++) for (unsigned setting = 0; setting < 2; setting++) for (unsigned key = 0; key < 2; key++) {
        sg_program *p = sg_program_new(TICKS);
        sg_error e = p ? sg_grid(p, 3, 3 * N) : SG_NOMEM;
        for (unsigned k = 0; !e && k < 5; k++) e = sg_drive(p, frame[k][0], frame[k][1]);
        if (!e) e = sg_drive(p, key ? 0 : 4, 1);
        if (e) { fprintf(stderr, "build: %s\n", sg_error_text(e)); return 1; }
        uint64_t rest = 0, rng = 20261222u + N;
        for (unsigned j = 1; j < N; j++) {
            rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
            rest |= (setting ? rng & 511 : 240) << 9 * j;
        }
        const unsigned sites = 9 * N, top = 3 * N - 1;
        unsigned failures = 0;
        memset(crossing, 0, sizeof crossing), memset(down, 0, sizeof down), memset(last, 0, sizeof last);
        for (unsigned s = 0; s < STATES; s++) {
            sg_plane start = {{rest | s}};
            sg_step tr[TICKS];
            if (sg_execute(rt, p, &start, tr, TICKS, NULL)) { failures++; continue; }
            for (unsigned t = 0; t < TICKS; t++) {
                uint64_t before = t ? tr[t - 1].bits.w[0] : start.w[0], active = tr[t].active.w[0];
                for (unsigned i = 0; i < sites; i++) {
                    if (!(active >> i & 1)) continue;
                    unsigned b = (unsigned)(before >> i & 1), row = i / 3, col = i % 3;
                    if (!b && row == 2) note(&crossing[s], t, col, 0);
                    if (!(b ? col == 2 : row == top)) continue;
                    if (row >= 3) note(&down[s], t, i, b);
                    if (row >= 3 * (N - 1)) note(&last[s], t, i, b);
                }
            }
            uint64_t final = tr[TICKS - 1].bits.w[0];
            down[s].final = final >> 9;
            last[s].final = final >> 9 * (N - 1);
        }
        unsigned pairs = 0, differ[3] = {0, 0, 0}, leak = 0;
        for (unsigned s = 0; s < STATES; s++) for (unsigned b = 0; b < 9; b++) {
            unsigned o = s ^ 1u << b;
            if (o < s) continue;
            pairs++;
            differ[0] += !same(&crossing[s], &crossing[o]);
            differ[1] += !same(&down[s], &down[o]);
            differ[2] += !same(&last[s], &last[o]);
            leak += same(&crossing[s], &crossing[o]) && !same(&down[s], &down[o]);
        }
        printf("%u %s %u %u | %u %u %u | %u %u %u of %u | %u\n", N, setting ? "random" : "base", key, failures,
               distinct(crossing), distinct(down), distinct(last), differ[0], differ[1], differ[2], pairs, leak);
        sg_program_free(p);
    }
    sg_close(rt);
    return 0;
}
