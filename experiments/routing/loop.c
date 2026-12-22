/* The closed loop of journal/closed_loop.md in the native runtime. Router
 * (sites 0-8), memory (9-17) and inverter (18, 19) share one field. Every
 * operation is a fixed program chosen only by its kind and its input:
 * queries of either rectangle, routed lessons (the router's answer picks the
 * memory's lesson) and router lessons (the input's own pulse picks the
 * router's lesson). Traces are read only to check them.
 *
 *   loop ROUTED TEACH MEMORY   composites from experiments/routing/both.c,
 *                              memory frames from experiments/links/verify.py */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sg.h"

enum { T = 12, D = 9, X = 18, Y = 19, PROBE_TICK = 6, PROBE_SITE = 8, MAXN = 16, MAXT = 64 };
typedef struct { unsigned n, t[MAXN], s[MAXN], m, lk[4][4]; } frame;
typedef struct {
    unsigned base, site[2], route_ii, delta, yes[2], no[2], target, by_input, ticks;
    int inv;
    frame router, cbase, links, ryes, rno;
} composite;
static uint32_t base;
static unsigned site[2], record[2];
static frame rd[2], ls[2];
static composite routed, teach;
static sg_program *proute[2], *pteach[2], *pread[2][2], *plesson[2][2];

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

static int load(const char *path, composite *c) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 0; }
    memset(c, 0, sizeof *c);
    c->inv = -1;
    c->target = 1;
    char word[16], val[8];
    unsigned invt;
    while (fscanf(f, "%15s", word) == 1) {
        int ok = 1;
        if (!strcmp(word, "layout")) ok = fscanf(f, "%u %u %u", &c->base, &c->site[0], &c->site[1]) == 3;
        else if (!strcmp(word, "route")) { ok = fscanf(f, "%7s", val) == 1; c->route_ii = !strcmp(val, "ii"); }
        else if (!strcmp(word, "offset")) ok = fscanf(f, "%u", &c->delta) == 1;
        else if (!strcmp(word, "target")) ok = fscanf(f, "%u", &c->target) == 1 && c->target < 2;
        else if (!strcmp(word, "source")) { ok = fscanf(f, "%7s", val) == 1; c->by_input = !strcmp(val, "input"); }
        else if (!strcmp(word, "router")) ok = read_pulses(f, &c->router);
        else if (!strcmp(word, "yes")) ok = fscanf(f, "%u %u", &c->yes[0], &c->yes[1]) == 2;
        else if (!strcmp(word, "no")) ok = fscanf(f, "%u %u", &c->no[0], &c->no[1]) == 2;
        else if (!strcmp(word, "inverter")) { ok = fscanf(f, "%u", &invt) == 1; c->inv = (int)invt; }
        else if (!strcmp(word, "base")) ok = read_pulses(f, &c->cbase);
        else if (!strcmp(word, "links")) ok = read_links(f, &c->links);
        else if (!strcmp(word, "routed_yes")) ok = read_pulses(f, &c->ryes);
        else if (!strcmp(word, "routed_no")) ok = read_pulses(f, &c->rno);
        else ok = 0;
        if (!ok) { fprintf(stderr, "%s: bad entry %s\n", path, word); fclose(f); return 0; }
    }
    fclose(f);
    c->ticks = c->delta + T;
    if (c->inv >= 0 && (unsigned)c->inv + 5 > c->ticks) c->ticks = (unsigned)c->inv + 5;
    return c->ticks <= MAXT;
}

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
static sg_program *build(const composite *c, unsigned a) {
    sg_program *p = shape(c->ticks);
    sg_error e = p ? SG_OK : SG_NOMEM;
    unsigned off = c->target * D, d = c->delta;
    for (unsigned k = 0; !e && k < c->router.n; k++) e = sg_drive(p, c->router.t[k], c->router.s[k]);
    if (!e) e = sg_drive(p, a ? 0 : 4, 1); /* the gate's input */
    for (unsigned k = 0; !e && k < c->cbase.n; k++) e = sg_drive(p, d + c->cbase.t[k], off + c->cbase.s[k]);
    for (unsigned k = 0; !e && k < c->links.m; k++)
        e = sg_wire(p, d + c->links.lk[k][0], off + c->links.lk[k][1], d + c->links.lk[k][2], off + c->links.lk[k][3]);
    for (unsigned k = 0; !e && k < c->ryes.n; k++) e = sg_wire(p, c->yes[0], c->yes[1], d + c->ryes.t[k], off + c->ryes.s[k]);
    for (unsigned k = 0; !e && k < c->rno.n; k++) e = sg_wire(p, c->no[0], c->no[1], d + c->rno.t[k], off + c->rno.s[k]);
    if (c->inv >= 0) {
        unsigned t = (unsigned)c->inv;
        if (!e) e = sg_drive(p, t + 1, X);
        if (!e) e = sg_drive(p, t + 3, X);
        if (!e) e = sg_wire(p, c->yes[0], c->yes[1], t, X);
        if (!e) e = sg_wire(p, c->yes[0], c->yes[1], t + 2, X);
        if (!e) e = sg_wire(p, t + 2, Y, t + 4, Y);
    }
    if (e) { fprintf(stderr, "composite: %s\n", sg_error_text(e)); return NULL; }
    return p;
}

static uint64_t field1(const unsigned e[2]) { return base | (uint64_t)e[0] << site[0] | (uint64_t)e[1] << site[1]; }
static uint64_t field(const unsigned u[2], const unsigned d[2]) { return field1(u) | field1(d) << D; }

typedef struct {
    unsigned long long ops, kinds[4], mismatches, errors, fired_routed, fired_teach, new_routed, new_teach;
} tally;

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
static int signals(const composite *c, const sg_step *trace, unsigned value) {
    return (trace[c->yes[0]].active.w[0] >> c->yes[1] & 1) == value && (trace[c->no[0]].active.w[0] >> c->no[1] & 1) == 1 - value;
}

/* kind 0: routed lesson, input k; 1: memory query; 2: router query; 3: router lesson, input k.
 * The program depends on kind and k only. */
static void op(sg_runtime *rt, unsigned kind, unsigned k, sg_plane *cur, unsigned u[2], unsigned d[2], tally *c) {
    sg_step trace[MAXT];
    sg_stats st;
    const sg_program *p = kind == 0 ? proute[k] : kind == 1 ? pread[1][k] : kind == 2 ? pread[0][k] : pteach[k];
    unsigned n = kind == 0 ? routed.ticks : kind == 3 ? teach.ticks : T;
    c->ops++;
    c->kinds[kind]++;
    if (!exec(rt, p, n, cur, trace, &st)) { c->errors++; return; }
    int ok = 1;
    if (kind == 0) {
        unsigned ans = u[k], key = routed.route_ii ? 1 - ans : ans;
        ok = signals(&routed, trace, ans);
        c->fired_routed += st.fired;
        c->new_routed += d[key] != record[key];
        d[key] = record[key];
    } else if (kind == 1) {
        ok = (trace[PROBE_TICK].active.w[0] >> (D + PROBE_SITE) & 1) == d[k];
    } else if (kind == 2) {
        ok = (trace[PROBE_TICK].active.w[0] >> PROBE_SITE & 1) == u[k];
    } else {
        unsigned key = teach.route_ii ? 1 - k : k;
        ok = signals(&teach, trace, k);
        c->fired_teach += st.fired;
        c->new_teach += u[key] != record[key];
        u[key] = record[key];
    }
    ok &= same(cur, field(u, d));
    c->mismatches += !ok;
}

static uint64_t rng;
static uint64_t next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }

int main(int argc, char **argv) {
    if (argc != 4) { fprintf(stderr, "usage: loop ROUTED TEACH MEMORY\n"); return 2; }
    if (!load(argv[1], &routed) || !load(argv[2], &teach)) return 2;
    if (routed.by_input || routed.target != 1 || !teach.by_input || teach.target != 0) { fprintf(stderr, "wrong composites\n"); return 2; }
    char word[16];
    unsigned k, rv;
    FILE *f = fopen(argv[3], "r");
    if (!f) { perror(argv[3]); return 2; }
    while (fscanf(f, "%15s", word) == 1) {
        if (!strcmp(word, "layout")) { if (fscanf(f, "%u %u %u", &base, &site[0], &site[1]) != 3) return 2; }
        else if (!strcmp(word, "read")) { if (fscanf(f, "%u", &k) != 1 || k > 1 || !read_pulses(f, &rd[k])) return 2; }
        else if (!strcmp(word, "lesson")) {
            if (fscanf(f, "%u %u", &k, &rv) != 2 || k > 1 || !read_pulses(f, &ls[k]) || !read_links(f, &ls[k])) return 2;
            record[k] = rv;
        } else return 2;
    }
    fclose(f);
    for (unsigned i = 0; i < 2; i++) {
        const composite *c = i ? &teach : &routed;
        if (c->base != base || c->site[0] != site[0] || c->site[1] != site[1]) { fprintf(stderr, "layouts differ\n"); return 2; }
    }
    for (k = 0; k < 2; k++) {
        if (!(proute[k] = build(&routed, k)) || !(pteach[k] = build(&teach, k))) return 1;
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
        unsigned passed[2] = {0, 0};
        for (unsigned which = 0; which < 2; which++)
            for (unsigned a = 0; a < 2; a++)
                for (unsigned uv = 0; uv < 4; uv++)
                    for (unsigned dv = 0; dv < 4; dv++) {
                        unsigned u[2] = {uv & 1, uv >> 1}, d[2] = {dv & 1, dv >> 1};
                        sg_plane cur = {{0}};
                        cur.w[0] = field(u, d);
                        tally c = {0};
                        op(rt, which ? 3 : 0, a, &cur, u, d, &c);
                        passed[which] += !c.errors && !c.mismatches;
                    }
        rng = 20261230;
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
        /* Router lessons timed: the 24-tick program, against the host-picked
         * 12-tick lesson frame (one decision on the key). */
        double tp = 0, th = 0;
        unsigned long long disagree = 0, terr = 0;
        rng = 20261231;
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
                unsigned key = next() & 1;
                sg_step trace[MAXT];
                sg_stats st;
                int ok = pass == 0 ? exec(rt, pteach[key], teach.ticks, &cur, trace, &st)
                                   : exec(rt, plesson[0][key], T, &cur, trace, &st);
                if (!ok) { terr++; continue; }
                u[key] = record[key];
                disagree += !same(&cur, field(u, d));
            }
            if (pass) th = now() - t0;
            else tp = now() - t0;
            if (pass == 0) rng = seed;
        }
        failed |= passed[0] != 32 || passed[1] != 32 || e.mismatches || e.errors || disagree || terr;
        printf("  {\"backend\": \"%s\", \"device\": \"%s\", \"opened\": true,\n"
               "   \"routed_lesson_cases\": \"%u/32\", \"router_lesson_cases\": \"%u/32\",\n"
               "   \"episodes\": {\"ops\": %llu, \"routed_lessons\": %llu, \"memory_queries\": %llu, \"router_queries\": %llu,\n"
               "     \"router_lessons\": %llu, \"routed_new\": %llu, \"router_lessons_new\": %llu, \"mismatches\": %llu, \"errors\": %llu,\n"
               "     \"links_fired_routed\": %llu, \"links_fired_router_lessons\": %llu},\n"
               "   \"timed_router_lessons\": %llu, \"program_us_each\": %.2f, \"host_picked_us_each\": %.2f,\n"
               "   \"timed_disagreements\": %llu, \"timed_errors\": %llu}%s\n",
               sg_backend_name(backends[bi]), sg_device_name(rt), passed[0], passed[1], e.ops, e.kinds[0], e.kinds[1],
               e.kinds[2], e.kinds[3], e.new_routed, e.new_teach, e.mismatches, e.errors, e.fired_routed, e.fired_teach,
               timed[bi], 1e6 * tp / timed[bi], 1e6 * th / timed[bi], disagree, terr, bi < 2 ? "," : "");
        sg_close(rt);
    }
    printf("]\n");
    return failed;
}
