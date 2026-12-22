/* The four-key memory of journal/scaling.md in the native runtime. Two
 * layout-2 memories, sites 0-8 and 9-17; the key is (r, w). Every lesson and
 * query is a fixed program chosen only by its kind; the host writes r and w as
 * pulse ticks. Traces are read only to check them, and the answer of a query
 * at two fixed site-ticks, sites 8 and 17 on tick 18.
 *
 *   scale_run SCALE     the output of experiments/routing/scale.c */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sg.h"

enum { T = 12, OP = 12, TICKS = 24, D = 9, MAXN = 16, MAXT = 32 };
typedef struct { unsigned n, t[MAXN], s[MAXN]; } pulses;
static unsigned base, site[2], record[2] = {0, 1}, lk[2][4];
static pulses gate, shared, k0, k1, lcomp, qcomp;
static const unsigned W_YES[2] = {0, 1}, W_NO[2] = {4, 1}, R_YES[2] = {0, D + 1}, R_NO[2] = {4, D + 1};

static int read_pulses(FILE *f, pulses *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > MAXN) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}
static sg_program *shape(unsigned n) {
    sg_program *p = sg_program_new(n);
    if (p && (sg_grid(p, 3, 3) || sg_grid(p, 3, 3))) { sg_program_free(p); return NULL; }
    return p;
}
static sg_error wires_from(sg_program *p, const unsigned src[2], const pulses *x, unsigned off) {
    sg_error e = SG_OK;
    for (unsigned k = 0; !e && k < x->n; k++) e = sg_wire(p, src[0], src[1], OP + x->t[k], off + x->s[k]);
    return e;
}
/* kind 0: lesson, 1: query; input (r, w). */
static sg_program *build(unsigned kind, unsigned r, unsigned w) {
    sg_program *p = shape(TICKS);
    sg_error e = p ? SG_OK : SG_NOMEM;
    for (unsigned k = 0; !e && k < gate.n; k++) e = sg_drive(p, gate.t[k], gate.s[k]);
    for (unsigned k = 0; !e && k < gate.n; k++) e = sg_drive(p, gate.t[k], D + gate.s[k]);
    if (!e) e = sg_drive(p, w ? 0 : 4, 1);
    if (!e) e = sg_drive(p, r ? 0 : 4, D + 1);
    for (unsigned g = 0; g < 2 && !e; g++) {
        unsigned off = g * D;
        const unsigned *mine = g ? R_YES : R_NO, *other = g ? R_NO : R_YES;
        if (kind == 0) {
            e = wires_from(p, mine, &shared, off);
            if (!e) e = wires_from(p, other, &lcomp, off);
            if (!e) e = wires_from(p, W_NO, &k0, off);
            if (!e) e = wires_from(p, W_YES, &k1, off);
            for (unsigned k = 0; !e && k < 2; k++) e = sg_wire(p, OP + lk[k][0], off + lk[k][1], OP + lk[k][2], off + lk[k][3]);
        } else {
            e = wires_from(p, mine, &gate, off);
            if (!e) e = wires_from(p, other, &qcomp, off);
            if (!e) e = sg_wire(p, W_YES[0], W_YES[1], OP + 0, off + 1);
            if (!e) e = sg_wire(p, W_NO[0], W_NO[1], OP + 4, off + 1);
        }
    }
    if (e) { fprintf(stderr, "build: %s\n", sg_error_text(e)); return NULL; }
    return p;
}
/* The host-picked lesson frame for (r, w): one decision on the key, 12 ticks, the pair's two links. */
static sg_program *frame(unsigned r, unsigned w) {
    sg_program *p = shape(T);
    sg_error e = p ? SG_OK : SG_NOMEM;
    unsigned off = r * D;
    const pulses *kw = w ? &k1 : &k0;
    for (unsigned k = 0; !e && k < shared.n; k++) e = sg_drive(p, shared.t[k], off + shared.s[k]);
    for (unsigned k = 0; !e && k < kw->n; k++) e = sg_drive(p, kw->t[k], off + kw->s[k]);
    for (unsigned k = 0; !e && k < 2; k++) e = sg_wire(p, lk[k][0], off + lk[k][1], lk[k][2], off + lk[k][3]);
    if (e) { fprintf(stderr, "frame: %s\n", sg_error_text(e)); return NULL; }
    return p;
}

static uint64_t field1(unsigned v) { return base | (uint64_t)(v & 1) << site[0] | (uint64_t)(v >> 1 & 1) << site[1]; }
static uint64_t field(const unsigned m[2]) { return field1(m[0]) | field1(m[1]) << D; }
static int same(const sg_plane *x, uint64_t want) {
    sg_plane w = {{0}};
    w.w[0] = want;
    return !memcmp(x, &w, sizeof w);
}
static sg_program *prog[2][2][2], *host[2][2];

typedef struct { unsigned long long ops, lessons, queries, fresh, mismatches, errors, fired_lesson, fired_query; } tally;
static void op(sg_runtime *rt, unsigned kind, unsigned r, unsigned w, sg_plane *cur, unsigned m[2], tally *c) {
    sg_step trace[MAXT];
    sg_stats st;
    c->ops++;
    if (sg_execute(rt, prog[kind][r][w], cur, trace, MAXT, &st)) { c->errors++; return; }
    *cur = trace[TICKS - 1].bits;
    uint64_t a0 = trace[0].active.w[0], a4 = trace[4].active.w[0];
    int ok = (a0 >> 1 & 1) == w && (a4 >> 1 & 1) == 1 - w && (a0 >> (D + 1) & 1) == r && (a4 >> (D + 1) & 1) == 1 - r;
    if (kind == 0) {
        c->lessons++;
        c->fired_lesson += st.fired;
        unsigned nv = (m[r] & ~(1u << w)) | record[w] << w;
        c->fresh += nv != m[r];
        m[r] = nv;
    } else {
        c->queries++;
        c->fired_query += st.fired;
        uint64_t a = trace[OP + 6].active.w[0];
        ok &= (unsigned)((a >> 8 | a >> (D + 8)) & 1) == (m[r] >> w & 1);
    }
    ok &= same(cur, field(m));
    c->mismatches += !ok;
}
static uint64_t rng;
static uint64_t next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "usage: scale_run SCALE\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    char word[24];
    unsigned nl;
    while (fscanf(f, "%23s", word) == 1) {
        int ok;
        if (!strcmp(word, "layout")) ok = fscanf(f, "%u %u %u", &base, &site[0], &site[1]) == 3;
        else if (!strcmp(word, "gate")) ok = read_pulses(f, &gate);
        else if (!strcmp(word, "shared")) ok = read_pulses(f, &shared);
        else if (!strcmp(word, "k0")) ok = read_pulses(f, &k0);
        else if (!strcmp(word, "k1")) ok = read_pulses(f, &k1);
        else if (!strcmp(word, "lesson_complement")) ok = read_pulses(f, &lcomp);
        else if (!strcmp(word, "query_complement")) ok = read_pulses(f, &qcomp);
        else if (!strcmp(word, "links"))
            ok = fscanf(f, "%u", &nl) == 1 && nl == 2 &&
                 fscanf(f, "%u %u %u %u %u %u %u %u", &lk[0][0], &lk[0][1], &lk[0][2], &lk[0][3], &lk[1][0], &lk[1][1],
                        &lk[1][2], &lk[1][3]) == 8;
        else ok = 0;
        if (!ok) { fprintf(stderr, "bad entry %s\n", word); return 2; }
    }
    fclose(f);
    for (unsigned r = 0; r < 2; r++)
        for (unsigned w = 0; w < 2; w++) {
            if (!(host[r][w] = frame(r, w))) return 1;
            for (unsigned kind = 0; kind < 2; kind++) if (!(prog[kind][r][w] = build(kind, r, w))) return 1;
        }
    const sg_backend backends[3] = {SG_SCALAR, SG_NEON, SG_OPENCL};
    const unsigned long long length[3] = {100000, 100000, 10000}, timed[3] = {10000, 10000, 2000};
    int failed = 0;
    printf("[\n");
    for (unsigned bi = 0; bi < 3; bi++) {
        sg_runtime *rt;
        sg_error rc = sg_open(&rt, backends[bi]);
        if (rc) {
            printf("  {\"backend\": \"%s\", \"opened\": false, \"reason\": \"%s\"}%s\n", sg_backend_name(backends[bi]),
                   sg_error_text(rc), bi < 2 ? "," : "");
            failed = 1;
            continue;
        }
        unsigned passed[2] = {0, 0};
        for (unsigned kind = 0; kind < 2; kind++)
            for (unsigned key = 0; key < 4; key++)
                for (unsigned s = 0; s < 16; s++) {
                    unsigned m[2] = {s & 3, s >> 2};
                    sg_plane cur = {{0}};
                    cur.w[0] = field(m);
                    tally c = {0};
                    op(rt, kind, key >> 1, key & 1, &cur, m, &c);
                    passed[kind] += !c.errors && !c.mismatches;
                }
        rng = 20261221;
        tally e = {0};
        while (e.ops < length[bi]) {
            unsigned m[2] = {next() & 3, next() & 3}, len = 1 + next() % 8;
            sg_plane cur = {{0}};
            cur.w[0] = field(m);
            for (unsigned i = 0; i < len && e.ops < length[bi]; i++) {
                uint64_t x = next();
                op(rt, x & 1, x >> 1 & 1, x >> 2 & 1, &cur, m, &e);
            }
        }
        double tp = 0, th = 0;
        unsigned long long disagree = 0, terr = 0;
        for (int pass = 0; pass < 2; pass++) {
            rng = 20261222;
            unsigned m[2] = {0, 0};
            sg_plane cur = {{0}};
            double t0 = now();
            for (unsigned long long i = 0; i < timed[bi]; i++) {
                if (i % 16 == 0) {
                    m[0] = next() & 3, m[1] = next() & 3;
                    cur = (sg_plane){{0}};
                    cur.w[0] = field(m);
                }
                unsigned r = next() & 1, w = next() & 1;
                sg_step trace[MAXT];
                sg_stats st;
                const sg_program *p = pass == 0 ? prog[0][r][w] : host[r][w];
                if (sg_execute(rt, p, &cur, trace, MAXT, &st)) { terr++; continue; }
                cur = trace[(pass == 0 ? TICKS : T) - 1].bits;
                m[r] = (m[r] & ~(1u << w)) | record[w] << w;
                disagree += !same(&cur, field(m));
            }
            if (pass) th = now() - t0;
            else tp = now() - t0;
        }
        failed |= passed[0] != 64 || passed[1] != 64 || e.mismatches || e.errors || disagree || terr;
        printf("  {\"backend\": \"%s\", \"device\": \"%s\", \"opened\": true,\n"
               "   \"lesson_cases\": \"%u/64\", \"query_cases\": \"%u/64\",\n"
               "   \"episodes\": {\"ops\": %llu, \"lessons\": %llu, \"lessons_new\": %llu, \"queries\": %llu, \"mismatches\": %llu,\n"
               "     \"errors\": %llu, \"links_fired_lessons\": %llu, \"links_fired_queries\": %llu},\n"
               "   \"timed_lessons\": %llu, \"program_us_each\": %.2f, \"host_picked_us_each\": %.2f,\n"
               "   \"timed_disagreements\": %llu, \"timed_errors\": %llu}%s\n",
               sg_backend_name(backends[bi]), sg_device_name(rt), passed[0], passed[1], e.ops, e.lessons, e.fresh,
               e.queries, e.mismatches, e.errors, e.fired_lesson, e.fired_query, timed[bi], 1e6 * tp / timed[bi],
               1e6 * th / timed[bi], disagree, terr, bi < 2 ? "," : "");
        sg_close(rt);
    }
    printf("]\n");
    return failed;
}
