/* The shared-line test of journal/stacking_line.md in the native runtime.
 * Prints the same lines as experiments/stacking/line.py, once per backend.
 *
 *   line SCALE BACKEND     BACKEND is scalar, neon or opencl */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sg.h"

enum { TICKS = 24, MAXN = 16 };
typedef struct { unsigned n, t[MAXN], s[MAXN]; } pulses;
static unsigned base, word[2], lk[2][4];
static pulses gate, shared, k0, k1, skip;
static const char *const tilings[3] = {"east", "north", "control"};
static const unsigned edge[3][3] = {{0, 3, 6}, {0, 1, 2}, {0, 0, 0}};
static const unsigned edges[3] = {3, 3, 0};

static int read_pulses(FILE *f, pulses *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > MAXN) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}
static unsigned site(unsigned tiling, unsigned cell, unsigned local) {
    return tiling == 0 ? local / 3 * 6 + local % 3 + 3 * cell : local + 9 * cell;
}
static uint64_t field(unsigned tiling, unsigned m0, unsigned m1) {
    const unsigned m[2] = {m0, m1};
    uint64_t out = 0;
    for (unsigned cell = 0; cell < 2; cell++) {
        unsigned v = base | (m[cell] & 1) << word[0] | (m[cell] >> 1 & 1) << word[1];
        for (unsigned x = 0; x < 9; x++) out |= (uint64_t)(v >> x & 1) << site(tiling, cell, x);
    }
    return out;
}
static sg_program *shape(unsigned tiling) {
    sg_program *p = sg_program_new(TICKS);
    if (!p) return NULL;
    sg_error e = tiling == 0 ? sg_grid(p, 6, 3) : tiling == 1 ? sg_grid(p, 3, 6) : sg_grid(p, 3, 3) || sg_grid(p, 3, 3);
    if (e) { sg_program_free(p); return NULL; }
    return p;
}
/* Builds frame (kind, a) in a cell; counts what the builder refuses. */
static sg_program *build(unsigned tiling, unsigned cell, unsigned kind, unsigned a, unsigned *refused, unsigned *total) {
    sg_program *p = shape(tiling);
    if (!p) return NULL;
    *refused = *total = 0;
    const pulses *part[2] = {kind ? &shared : &gate, kind ? (a ? &k1 : &k0) : NULL};
    for (unsigned q = 0; q < 2; q++)
        for (unsigned k = 0; part[q] && k < part[q]->n; k++, ++*total)
            *refused += sg_drive(p, part[q]->t[k], site(tiling, cell, part[q]->s[k])) != SG_OK;
    if (!kind) ++*total, *refused += sg_drive(p, a ? 0 : 4, site(tiling, cell, 1)) != SG_OK;
    for (unsigned k = 0; kind && k < 2; k++, ++*total)
        *refused += sg_wire(p, lk[k][0], site(tiling, cell, lk[k][1]), lk[k][2], site(tiling, cell, lk[k][3])) != SG_OK;
    return p;
}

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "usage: line SCALE BACKEND\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    char name[24];
    unsigned nl;
    while (fscanf(f, "%23s", name) == 1) {
        int ok;
        if (!strcmp(name, "layout")) ok = fscanf(f, "%u %u %u", &base, &word[0], &word[1]) == 3;
        else if (!strcmp(name, "gate")) ok = read_pulses(f, &gate);
        else if (!strcmp(name, "shared")) ok = read_pulses(f, &shared);
        else if (!strcmp(name, "k0")) ok = read_pulses(f, &k0);
        else if (!strcmp(name, "k1")) ok = read_pulses(f, &k1);
        else if (!strcmp(name, "lesson_complement") || !strcmp(name, "query_complement")) ok = read_pulses(f, &skip);
        else if (!strcmp(name, "links"))
            ok = fscanf(f, "%u", &nl) == 1 && nl == 2 &&
                 fscanf(f, "%u %u %u %u %u %u %u %u", &lk[0][0], &lk[0][1], &lk[0][2], &lk[0][3], &lk[1][0], &lk[1][1],
                        &lk[1][2], &lk[1][3]) == 8;
        else ok = 0;
        if (!ok) { fprintf(stderr, "bad entry %s\n", name); return 2; }
    }
    fclose(f);
    sg_backend b = !strcmp(argv[2], "scalar") ? SG_SCALAR : !strcmp(argv[2], "neon") ? SG_NEON : SG_OPENCL;
    sg_runtime *rt;
    sg_error rc = sg_open(&rt, b);
    if (rc) { fprintf(stderr, "%s: %s\n", argv[2], sg_error_text(rc)); return 1; }
    static const char *const kinds[2] = {"query", "lesson"};
    for (unsigned tiling = 0; tiling < 3; tiling++)
        for (unsigned fr = 0; fr < 4; fr++) {
            unsigned kind = fr >> 1, a = fr & 1, refused, total;
            sg_program *p = build(tiling, 0, kind, a, &refused, &total);
            if (!p || refused) { fprintf(stderr, "upstream frame did not build\n"); return 1; }
            for (unsigned m0 = 0; m0 < 4; m0++)
                for (unsigned m1 = 0; m1 < 4; m1++) {
                    sg_plane cur = {{0}};
                    sg_step tr[TICKS];
                    cur.w[0] = field(tiling, m0, m1);
                    sg_error e = sg_execute(rt, p, &cur, tr, TICKS, NULL);
                    if (e) { printf("A %s %s %u %u %u error %s\n", tilings[tiling], kinds[kind], a, m0, m1, sg_error_text(e)); continue; }
                    uint64_t end = tr[TICKS - 1].bits.w[0];
                    unsigned entered = 0, crossed = 0, want0 = kind ? ((m0 & ~(1u << a)) | a << a) : m0, cell0 = 1, cell1 = 1;
                    int last = -1;
                    for (unsigned t = 0; t < TICKS; t++) {
                        if (tr[t].active.w[0]) last = (int)t;
                        /* A crossing: a pulse on cell 0's last row or column that leaves toward cell 1. */
                        for (unsigned x = 0; x < edges[tiling]; x++) {
                            unsigned s = site(tiling, 0, tiling == 0 ? 3 * x + 2 : 6 + x);
                            uint64_t a = tr[t].active.w[0], before = tr[t].bits.w[0] ^ a;
                            crossed += (a >> s & 1) && (before >> s & 1) == (tiling == 0);
                        }
                        for (unsigned x = 0; x < edges[tiling]; x++) entered += tr[t].active.w[0] >> site(tiling, 1, edge[tiling][x]) & 1;
                    }
                    uint64_t w0 = field(tiling, want0, 0), w1 = field(tiling, 0, m1);
                    for (unsigned x = 0; x < 9; x++) {
                        cell0 &= (end >> site(tiling, 0, x) & 1) == (w0 >> site(tiling, 0, x) & 1);
                        cell1 &= (end >> site(tiling, 1, x) & 1) == (w1 >> site(tiling, 1, x) & 1);
                    }
                    char answer[2] = "-";
                    if (!kind) answer[0] = (tr[6].active.w[0] >> site(tiling, 0, 8) & 1) == (m0 >> a & 1) ? '1' : '0';
                    printf("A %s %s %u %u %u %05llx %u %u %d %u %s %u\n", tilings[tiling], kinds[kind], a, m0, m1,
                           (unsigned long long)end, entered, crossed, last, cell0, answer, cell1);
                }
            sg_program_free(p);
        }
    for (unsigned tiling = 0; tiling < 2; tiling++)
        for (unsigned fr = 0; fr < 4; fr++) {
            unsigned refused, total;
            sg_program *p = build(tiling, 1, fr >> 1, fr & 1, &refused, &total);
            if (!p) return 1;
            printf("B %s %s %u %u %u %u\n", tilings[tiling], kinds[fr >> 1], fr & 1, refused, total, !refused);
            sg_program_free(p);
        }
    sg_close(rt);
    return 0;
}
