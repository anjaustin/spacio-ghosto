/* The routed memory of journal/routing.md in the native runtime. A router
 * rectangle (sites 0-8) reads its learned bit for an input; an inverter
 * (sites 18 and 19) turns its "yes" into a "no"; fixed links from both pick
 * the lesson in a memory rectangle (sites 9-17). One execution, no host
 * decision.
 *
 *   router COMPOSITE MEMORY    files written by experiments/routing/both.c
 *                              and experiments/links/verify.py */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sg.h"

enum { T = 12, D = 9, X = 18, Y = 19, PROBE_TICK = 6, PROBE_SITE = 8, MAXN = 16, MAXT = 64 };
typedef struct { unsigned n, t[MAXN], s[MAXN], m, lk[4][4]; } frame;
static uint32_t base;
static unsigned site[2], record[2], route_ii, delta, yes[2], no[2], ticks;
static int inv = -1;
static frame rd[2], ls[2], router, cbase, clinks, ryes, rno;
static sg_program *comp[2], *pread[2][2], *plesson[2][2];

static int read_pulses(FILE *f, frame *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > MAXN) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}
static int read_links(FILE *f, frame *x) {
    if (fscanf(f, "%u", &x->m) != 1 || x->m > 4) return 0;
    for (unsigned k = 0; k < x->m; k++)
        if (fscanf(f, "%u %u %u %u", &x->lk[k][0], &x->lk[k][1], &x->lk[k][2], &x->lk[k][3]) != 4) return 0;
    return 1;
}

/* Every program has the same three rectangles, so they share one field. */
static sg_program *shape(unsigned n) {
    sg_program *p = sg_program_new(n);
    if (!p) return NULL;
    if (sg_grid(p, 3, 3) || sg_grid(p, 3, 3) || sg_grid(p, 1, 2)) { sg_program_free(p); return NULL; }
    return p;
}

static sg_program *single(const frame *x, unsigned r) {
    sg_program *p = shape(T);
    sg_error e = p ? SG_OK : SG_NOMEM;
    for (unsigned k = 0; !e && k < x->n; k++) e = sg_drive(p, x->t[k], r * D + x->s[k]);
    for (unsigned k = 0; !e && k < x->m; k++)
        e = sg_wire(p, x->lk[k][0], r * D + x->lk[k][1], x->lk[k][2], r * D + x->lk[k][3]);
    if (e) { fprintf(stderr, "frame: %s\n", sg_error_text(e)); return NULL; }
    return p;
}

static sg_program *composite(unsigned a) {
    sg_program *p = shape(ticks);
    sg_error e = p ? SG_OK : SG_NOMEM;
    for (unsigned k = 0; !e && k < router.n; k++) e = sg_drive(p, router.t[k], router.s[k]);
    if (!e) e = sg_drive(p, a ? 0 : 4, 1); /* the gate's input */
    for (unsigned k = 0; !e && k < cbase.n; k++) e = sg_drive(p, delta + cbase.t[k], D + cbase.s[k]);
    for (unsigned k = 0; !e && k < clinks.m; k++)
        e = sg_wire(p, delta + clinks.lk[k][0], D + clinks.lk[k][1], delta + clinks.lk[k][2], D + clinks.lk[k][3]);
    for (unsigned k = 0; !e && k < ryes.n; k++) e = sg_wire(p, yes[0], yes[1], delta + ryes.t[k], D + ryes.s[k]);
    for (unsigned k = 0; !e && k < rno.n; k++) e = sg_wire(p, no[0], no[1], delta + rno.t[k], D + rno.s[k]);
    if (inv >= 0) {
        unsigned t = (unsigned)inv;
        if (!e) e = sg_drive(p, t + 1, X);
        if (!e) e = sg_drive(p, t + 3, X);
        if (!e) e = sg_wire(p, yes[0], yes[1], t, X);
        if (!e) e = sg_wire(p, yes[0], yes[1], t + 2, X);
        if (!e) e = sg_wire(p, t + 2, Y, t + 4, Y);
    }
    if (e) { fprintf(stderr, "composite: %s\n", sg_error_text(e)); return NULL; }
    return p;
}

static uint64_t field1(const unsigned e[2]) { return base | (uint64_t)e[0] << site[0] | (uint64_t)e[1] << site[1]; }
/* The inverter holds 0 at both sites. */
static uint64_t field(const unsigned u[2], const unsigned d[2]) { return field1(u) | field1(d) << D; }
static unsigned route_key(unsigned ans) { return route_ii ? 1 - ans : ans; }

typedef struct { unsigned long long ops, routed, queries, lessons, mismatches, errors, fired, new_routed; } tally;

static int exec(sg_runtime *rt, const sg_program *p, unsigned n, sg_plane *cur, sg_step *trace, sg_stats *st) {
    if (sg_execute(rt, p, cur, trace, MAXT, st)) return 0;
    *cur = trace[n - 1].bits;
    return 1;
}
static int same(const sg_plane *x, uint64_t want) {
    sg_plane w = {{0}};
    w.w[0] = want;
    return !memcmp(x, &w, sizeof w);
}

/* kind 0: routed lesson with input k; 1: memory query; 2: router query; 3: router lesson. */
static void op(sg_runtime *rt, unsigned kind, unsigned k, sg_plane *cur, unsigned u[2], unsigned d[2], tally *c) {
    sg_step trace[MAXT];
    sg_stats st;
    const sg_program *p = kind == 0 ? comp[k] : kind == 1 ? pread[1][k] : kind == 2 ? pread[0][k] : plesson[0][k];
    c->ops++;
    if (!exec(rt, p, kind ? T : ticks, cur, trace, &st)) { c->errors++; return; }
    int ok = 1;
    if (kind == 0) {
        c->routed++;
        c->fired += st.fired;
        unsigned key = route_key(u[k]);
        c->new_routed += d[key] != record[key];
        d[key] = record[key];
        ok = (trace[yes[0]].active.w[0] >> yes[1] & 1) == u[k] && (trace[no[0]].active.w[0] >> no[1] & 1) == 1 - u[k];
    } else if (kind == 1) {
        c->queries++;
        ok = (trace[PROBE_TICK].active.w[0] >> (D + PROBE_SITE) & 1) == d[k];
    } else if (kind == 2) {
        c->queries++;
        ok = (trace[PROBE_TICK].active.w[0] >> PROBE_SITE & 1) == u[k];
    } else {
        c->lessons++;
        u[k] = record[k];
    }
    ok &= same(cur, field(u, d));
    c->mismatches += !ok;
}

static uint64_t rng;
static uint64_t next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "usage: router COMPOSITE MEMORY\n"); return 2; }
    char word[16], rname[8];
    unsigned k, b0, cb, s0, s1, invt;
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    while (fscanf(f, "%15s", word) == 1) {
        int ok = 1;
        if (!strcmp(word, "layout")) ok = fscanf(f, "%u %u %u", &cb, &s0, &s1) == 3;
        else if (!strcmp(word, "route")) { ok = fscanf(f, "%7s", rname) == 1; route_ii = !strcmp(rname, "ii"); }
        else if (!strcmp(word, "offset")) ok = fscanf(f, "%u", &delta) == 1;
        else if (!strcmp(word, "router")) ok = read_pulses(f, &router);
        else if (!strcmp(word, "yes")) ok = fscanf(f, "%u %u", &yes[0], &yes[1]) == 2;
        else if (!strcmp(word, "no")) ok = fscanf(f, "%u %u", &no[0], &no[1]) == 2;
        else if (!strcmp(word, "inverter")) { ok = fscanf(f, "%u", &invt) == 1; inv = (int)invt; }
        else if (!strcmp(word, "base")) ok = read_pulses(f, &cbase);
        else if (!strcmp(word, "links")) ok = read_links(f, &clinks);
        else if (!strcmp(word, "routed_yes")) ok = read_pulses(f, &ryes);
        else if (!strcmp(word, "routed_no")) ok = read_pulses(f, &rno);
        else ok = 0;
        if (!ok) { fprintf(stderr, "bad composite at %s\n", word); return 2; }
    }
    fclose(f);
    if (!(f = fopen(argv[2], "r"))) { perror(argv[2]); return 2; }
    while (fscanf(f, "%15s", word) == 1) {
        if (!strcmp(word, "layout")) { if (fscanf(f, "%u %u %u", &base, &site[0], &site[1]) != 3) return 2; }
        else if (!strcmp(word, "read")) { if (fscanf(f, "%u", &k) != 1 || k > 1 || !read_pulses(f, &rd[k])) return 2; }
        else if (!strcmp(word, "lesson")) {
            if (fscanf(f, "%u %u", &k, &b0) != 2 || k > 1 || !read_pulses(f, &ls[k]) || !read_links(f, &ls[k])) return 2;
            record[k] = b0;
        } else return 2;
    }
    fclose(f);
    ticks = delta + T;
    if (inv >= 0 && (unsigned)inv + 5 > ticks) ticks = (unsigned)inv + 5;
    if (base != cb || site[0] != s0 || site[1] != s1 || ticks > MAXT) { fprintf(stderr, "layouts differ\n"); return 2; }
    for (k = 0; k < 2; k++) {
        if (!(comp[k] = composite(k))) return 1;
        for (unsigned r = 0; r < 2; r++)
            if (!(pread[r][k] = single(&rd[k], r)) || !(plesson[r][k] = single(&ls[k], r))) return 1;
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
        unsigned passed = 0;
        for (unsigned a = 0; a < 2; a++)
            for (unsigned uv = 0; uv < 4; uv++)
                for (unsigned dv = 0; dv < 4; dv++) {
                    unsigned u[2] = {uv & 1, uv >> 1}, d[2] = {dv & 1, dv >> 1};
                    sg_plane cur = {{0}};
                    cur.w[0] = field(u, d);
                    tally c = {0};
                    op(rt, 0, a, &cur, u, d, &c);
                    passed += !c.errors && !c.mismatches;
                }
        rng = 20261228;
        tally e = {0};
        while (e.ops < length[bi]) {
            unsigned u[2] = {next() & 1, next() & 1}, d[2] = {next() & 1, next() & 1}, len = 1 + next() % 8;
            sg_plane cur = {{0}};
            cur.w[0] = field(u, d);
            for (unsigned i = 0; i < len && e.ops < length[bi]; i++) {
                uint64_t x = next();
                op(rt, (unsigned)(x >> 1) % 4, x & 1, &cur, u, d, &e);
            }
        }
        /* Routed lessons timed: one composite execution, against the host loop
         * (router read, host decision, the memory's own lesson frame). */
        double tc = 0, th = 0;
        unsigned long long disagree = 0, terr = 0;
        rng = 20261229;
        for (int pass = 0; pass < 2; pass++) {
            uint64_t seed = rng;
            unsigned u[2] = {0, 0}, d[2] = {0, 0};
            sg_plane cur = {{0}};
            double t0 = now();
            for (unsigned long long i = 0; i < timed[bi]; i++) {
                if (i % 16 == 0) {
                    u[0] = next() & 1, u[1] = next() & 1, d[0] = next() & 1, d[1] = next() & 1;
                    cur = (sg_plane){{0}};
                    cur.w[0] = field(u, d);
                }
                unsigned a = next() & 1;
                sg_step trace[MAXT];
                sg_stats st;
                if (pass == 0) {
                    if (!exec(rt, comp[a], ticks, &cur, trace, &st)) { terr++; continue; }
                } else {
                    if (!exec(rt, pread[0][a], T, &cur, trace, &st)) { terr++; continue; }
                    unsigned ans = trace[PROBE_TICK].active.w[0] >> PROBE_SITE & 1;
                    if (!exec(rt, plesson[1][route_key(ans)], T, &cur, trace, &st)) { terr++; continue; }
                }
                unsigned key = route_key(u[a]);
                d[key] = record[key];
                disagree += !same(&cur, field(u, d));
            }
            if (pass) th = now() - t0;
            else tc = now() - t0;
            if (pass == 0) rng = seed;
        }
        failed |= passed != 32 || e.mismatches || e.errors || disagree || terr;
        printf("  {\"backend\": \"%s\", \"device\": \"%s\", \"opened\": true, \"composite_cases\": \"%u/32\",\n"
               "   \"episodes\": {\"ops\": %llu, \"routed_lessons\": %llu, \"routed_new\": %llu, \"queries\": %llu,\n"
               "     \"router_lessons\": %llu, \"mismatches\": %llu, \"errors\": %llu, \"links_fired_in_routed\": %llu},\n"
               "   \"timed_routed_lessons\": %llu, \"composite_us_each\": %.2f, \"host_loop_us_each\": %.2f,\n"
               "   \"timed_disagreements\": %llu, \"timed_errors\": %llu}%s\n",
               sg_backend_name(backends[bi]), sg_device_name(rt), passed, e.ops, e.routed, e.new_routed, e.queries,
               e.lessons, e.mismatches, e.errors, e.fired, timed[bi], 1e6 * tc / timed[bi], 1e6 * th / timed[bi], disagree,
               terr, bi < 2 ? "," : "");
        sg_close(rt);
    }
    printf("]\n");
    return failed;
}
