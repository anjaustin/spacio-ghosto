/* A two-key memory in the native runtime. The gate frame reads a key's bit;
 * a one-link frame records a lesson. See journal/return_links.md.
 *
 *   memory MEMORY       MEMORY as written by experiments/links/verify.py
 *
 * Every frame runs from every stored state on each backend that opens, then
 * a random sequence of lessons and queries is compared with a reference. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sg.h"

enum { T = 12, PROBE_TICK = 6, PROBE_SITE = 8, MAXN = 16 };
typedef struct { unsigned n, t[MAXN], s[MAXN], m, lk[4][4]; } frame;
static uint32_t base;
static unsigned site[2], record[2];
static frame rd[2], ls[2];
static sg_program *prd[2], *pls[2];

static int read_frame(FILE *f, frame *x, int links) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > MAXN) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    x->m = 0;
    if (links) {
        if (fscanf(f, "%u", &x->m) != 1 || x->m > 4) return 0;
        for (unsigned k = 0; k < x->m; k++)
            if (fscanf(f, "%u %u %u %u", &x->lk[k][0], &x->lk[k][1], &x->lk[k][2], &x->lk[k][3]) != 4) return 0;
    }
    return 1;
}

static sg_program *build(const frame *x) {
    sg_program *p = sg_program_new(T);
    if (!p) return NULL;
    sg_error e = sg_grid(p, 3, 3);
    for (unsigned k = 0; !e && k < x->n; k++) e = sg_drive(p, x->t[k], x->s[k]);
    for (unsigned k = 0; !e && k < x->m; k++) e = sg_wire(p, x->lk[k][0], x->lk[k][1], x->lk[k][2], x->lk[k][3]);
    if (e) { fprintf(stderr, "build: %s\n", sg_error_text(e)); sg_program_free(p); return NULL; }
    return p;
}

static uint64_t field(const unsigned e[2]) { return base | (uint64_t)e[0] << site[0] | (uint64_t)e[1] << site[1]; }

typedef struct {
    unsigned long long ops, queries, lessons, repeats, mismatches, errors, fired, visits, ticks;
    unsigned long long fired_new, fired_repeat; /* links fired in lessons, by whether the bit was already recorded */
} tally;

/* One operation from the runtime's own field. Checks it against the reference
 * model e, then advances both. */
static void op(sg_runtime *rt, int lesson, unsigned k, sg_plane *cur, unsigned e[2], tally *c) {
    sg_step trace[T];
    sg_stats st;
    sg_error rc = sg_execute(rt, lesson ? pls[k] : prd[k], cur, trace, T, &st);
    c->ops++;
    if (rc) { c->errors++; return; }
    c->fired += st.fired;
    c->visits += st.visits;
    c->ticks += st.ticks;
    int ok = 1;
    if (lesson) {
        c->lessons++;
        if (e[k] == record[k]) { c->repeats++; c->fired_repeat += st.fired; }
        else c->fired_new += st.fired;
        e[k] = record[k];
    } else {
        c->queries++;
        ok = (trace[PROBE_TICK].active.w[0] >> PROBE_SITE & 1) == e[k];
    }
    sg_plane want = {{0}};
    want.w[0] = field(e);
    ok &= !memcmp(&trace[T - 1].bits, &want, sizeof want);
    c->mismatches += !ok;
    *cur = trace[T - 1].bits;
}

static uint64_t rng;
static uint64_t next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "usage: memory MEMORY\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    char word[16];
    unsigned k, have = 0;
    while (fscanf(f, "%15s", word) == 1) {
        if (!strcmp(word, "layout")) { if (fscanf(f, "%u %u %u", &base, &site[0], &site[1]) != 3) return 2; have |= 1; }
        else if (!strcmp(word, "read")) { if (fscanf(f, "%u", &k) != 1 || k > 1 || !read_frame(f, &rd[k], 0)) return 2; have |= 2u << k; }
        else if (!strcmp(word, "lesson")) {
            if (fscanf(f, "%u", &k) != 1 || k > 1 || fscanf(f, "%u", &record[k]) != 1 || !read_frame(f, &ls[k], 1)) return 2;
            have |= 8u << k;
        } else return 2;
    }
    fclose(f);
    if (have != 31) { fprintf(stderr, "incomplete memory file\n"); return 2; }
    for (k = 0; k < 2; k++) if (!(prd[k] = build(&rd[k])) || !(pls[k] = build(&ls[k]))) return 1;

    const sg_backend backends[3] = {SG_SCALAR, SG_NEON, SG_OPENCL};
    const unsigned long long length[3] = {100000, 100000, 10000};
    int failed = 0;
    printf("[\n");
    for (unsigned b = 0; b < 3; b++) {
        sg_runtime *rt;
        sg_error rc = sg_open(&rt, backends[b]);
        if (rc) {
            printf("  {\"backend\": \"%s\", \"opened\": false, \"reason\": \"%s\"}%s\n", sg_backend_name(backends[b]),
                   sg_error_text(rc), b < 2 ? "," : "");
            if (b < 2) failed = 1;
            continue;
        }
        /* Every frame from every stored state. */
        unsigned checks = 0, passed = 0;
        for (k = 0; k < 2; k++)
            for (int lesson = 0; lesson < 2; lesson++)
                for (unsigned v = 0; v < 4; v++) {
                    unsigned e[2] = {v & 1, v >> 1};
                    sg_plane cur = {{0}};
                    cur.w[0] = field(e);
                    tally c = {0};
                    op(rt, lesson, k, &cur, e, &c);
                    checks++;
                    passed += !c.errors && !c.mismatches;
                }
        /* The same random sequence on every backend, from a random start. */
        rng = 20261226;
        unsigned e[2] = {next() & 1, next() & 1};
        sg_plane cur = {{0}};
        cur.w[0] = field(e);
        tally c = {0};
        for (unsigned long long i = 0; i < length[b]; i++) {
            uint64_t x = next();
            op(rt, x >> 1 & 1, x & 1, &cur, e, &c);
        }
        /* Added after the run above: that sequence began in the recorded state, so
         * no lesson changed anything. Episodes of 1 to 8 operations, each from a
         * random stored state, make first lessons happen. */
        rng = 20261227;
        tally d = {0};
        while (d.ops < length[b]) {
            unsigned g[2] = {next() & 1, next() & 1}, len = 1 + next() % 8;
            sg_plane at = {{0}};
            at.w[0] = field(g);
            for (unsigned i = 0; i < len && d.ops < length[b]; i++) {
                uint64_t x = next();
                op(rt, x >> 1 & 1, x & 1, &at, g, &d);
            }
        }
        failed |= passed != checks || c.mismatches || c.errors || d.mismatches || d.errors;
        printf("  {\"backend\": \"%s\", \"device\": \"%s\", \"opened\": true, \"every_frame_every_state\": \"%u/%u\",\n"
               "   \"ops\": %llu, \"queries\": %llu, \"lessons\": %llu, \"lessons_already_recorded\": %llu,\n"
               "   \"mismatches\": %llu, \"errors\": %llu, \"links_fired\": %llu, \"visits\": %llu, \"ticks\": %llu,\n"
               "   \"episodes\": {\"ops\": %llu, \"queries\": %llu, \"lessons\": %llu, \"lessons_already_recorded\": %llu,\n"
               "     \"mismatches\": %llu, \"errors\": %llu, \"links_fired_new_lessons\": %llu, \"links_fired_repeats\": %llu,\n"
               "     \"visits\": %llu, \"ticks\": %llu}}%s\n",
               sg_backend_name(backends[b]), sg_device_name(rt), passed, checks, c.ops, c.queries, c.lessons, c.repeats,
               c.mismatches, c.errors, c.fired, c.visits, c.ticks, d.ops, d.queries, d.lessons, d.repeats, d.mismatches,
               d.errors, d.fired_new, d.fired_repeat, d.visits, d.ticks, b < 2 ? "," : "");
        sg_close(rt);
    }
    printf("]\n");
    for (k = 0; k < 2; k++) { sg_program_free(prd[k]); sg_program_free(pls[k]); }
    return failed;
}
