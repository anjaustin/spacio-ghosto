/* The nested query of journal/nesting.md in the native runtime: 2^k layout-2
 * cells, every key from every state, on one backend.
 *
 *   nest_run NEST BACKEND [CASES]     CASES drawn by a fixed generator */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sg.h"

enum { OP = 12, TICKS = 24, D = 9, MAXN = 16, MAXK = 3 };
typedef struct { unsigned n, t[MAXN], s[MAXN]; } pulses;
static unsigned K, base, word[2];
static pulses gate, skip, qx[MAXK], qy[MAXK];

static int read_pulses(FILE *f, pulses *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > MAXN) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}
static sg_error wires_from(sg_program *p, unsigned cell, unsigned yes, const pulses *x, unsigned off) {
    sg_error e = SG_OK;
    for (unsigned k = 0; !e && k < x->n; k++) e = sg_wire(p, yes ? 0 : 4, D * cell + 1, OP + x->t[k], off + x->s[k]);
    return e;
}
static sg_program *build(unsigned key) {
    unsigned cells = 1u << K, in[1 + MAXK] = {key & 1};
    for (unsigned b = 0; b < K; b++) in[1 + b] = key >> (1 + b) & 1;
    sg_program *p = sg_program_new(TICKS);
    sg_error e = p ? SG_OK : SG_NOMEM;
    for (unsigned c = 0; !e && c < cells; c++) e = sg_grid(p, 3, 3);
    for (unsigned c = 0; c <= K; c++) {
        for (unsigned k = 0; !e && k < gate.n; k++) e = sg_drive(p, gate.t[k], D * c + gate.s[k]);
        if (!e) e = sg_drive(p, in[c] ? 0 : 4, D * c + 1);
    }
    for (unsigned c = 0; c < cells; c++) {
        for (unsigned b = 0; b < K; b++) {
            unsigned mine = c >> b & 1;
            if (!e) e = wires_from(p, 1 + b, mine, &qx[b], D * c);
            if (!e) e = wires_from(p, 1 + b, !mine, &qy[b], D * c);
        }
        if (!e) e = sg_wire(p, 0, 1, OP + 0, D * c + 1);
        if (!e) e = sg_wire(p, 4, 1, OP + 4, D * c + 1);
    }
    if (e) { fprintf(stderr, "build: %s\n", sg_error_text(e)); return NULL; }
    return p;
}
static void field(uint64_t state, sg_plane *out) {
    *out = (sg_plane){{0}};
    for (unsigned c = 0; c < 1u << K; c++) {
        unsigned m = state >> 2 * c & 3, v = base | (m & 1) << word[0] | (m >> 1 & 1) << word[1];
        for (unsigned x = 0; x < D; x++) if (v >> x & 1) out->w[(D * c + x) / 64] |= 1ull << (D * c + x) % 64;
    }
}
static unsigned bit(const sg_plane *x, unsigned i) { return x->w[i / 64] >> i % 64 & 1; }
static uint64_t rng = 20261222;
static uint64_t next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }

int main(int argc, char **argv) {
    if (argc != 3 && argc != 4) { fprintf(stderr, "usage: nest_run NEST BACKEND [CASES]\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    char name[24];
    unsigned nl, junk[8];
    while (fscanf(f, "%23s", name) == 1) {
        int ok;
        if (!strcmp(name, "bits")) ok = fscanf(f, "%u", &K) == 1 && K >= 2 && K <= MAXK;
        else if (!strcmp(name, "layout")) ok = fscanf(f, "%u %u %u", &base, &word[0], &word[1]) == 3;
        else if (!strcmp(name, "gate")) ok = read_pulses(f, &gate);
        else if (!strncmp(name, "query_x", 7)) ok = read_pulses(f, &qx[name[7] - '0']);
        else if (!strncmp(name, "query_y", 7)) ok = read_pulses(f, &qy[name[7] - '0']);
        else if (!strcmp(name, "links"))
            ok = fscanf(f, "%u %u %u %u %u %u %u %u %u", &nl, &junk[0], &junk[1], &junk[2], &junk[3], &junk[4], &junk[5], &junk[6], &junk[7]) == 9;
        else ok = read_pulses(f, &skip);
        if (!ok) { fprintf(stderr, "bad entry %s\n", name); return 2; }
    }
    fclose(f);
    sg_backend b = !strcmp(argv[2], "scalar") ? SG_SCALAR : !strcmp(argv[2], "neon") ? SG_NEON : SG_OPENCL;
    sg_runtime *rt;
    sg_error rc = sg_open(&rt, b);
    if (rc) { fprintf(stderr, "%s: %s\n", argv[2], sg_error_text(rc)); return 1; }
    unsigned cells = 1u << K, keys = 2 * cells;
    sg_program *prog[16];
    for (unsigned key = 0; key < keys; key++) if (!(prog[key] = build(key))) return 1;
    uint64_t states = 1ull << 2 * cells, total = keys * states, cases = argc == 4 ? strtoull(argv[3], NULL, 10) : total;
    unsigned long long good = 0, answered = 0, clean = 0, errors = 0, fired = 0, scheduled = 0;
    double t0 = now();
    for (uint64_t i = 0; i < cases; i++) {
        uint64_t pick = argc == 4 ? next() % total : i, state = pick % states;
        unsigned key = (unsigned)(pick / states), w = key & 1, r = key >> 1;
        sg_plane cur, want;
        sg_step tr[TICKS];
        sg_stats st = {0};
        field(state, &cur);
        want = cur;
        if (sg_execute(rt, prog[key], &cur, tr, TICKS, &st)) { errors++; continue; }
        fired += st.fired, scheduled = st.scheduled;
        good += !memcmp(&tr[TICKS - 1].bits, &want, sizeof want);
        unsigned any = 0, ok = 1;
        for (unsigned c = 0; c < cells; c++) any |= bit(&tr[OP + 6].active, D * c + 8);
        answered += any == (state >> 2 * r >> w & 1);
        for (unsigned c = 0; c <= K; c++) {
            unsigned a = c ? key >> c & 1 : w;
            ok &= bit(&tr[0].active, D * c + 1) == a && bit(&tr[4].active, D * c + 1) == 1 - a;
        }
        clean += ok;
    }
    double dt = now() - t0;
    printf("{\"backend\": \"%s\", \"address_bits\": %u, \"cases\": %llu, \"errors\": %llu, \"return_every_cell\": %llu, "
           "\"answer_right\": %llu, \"input_signals_clean\": %llu, \"links_scheduled\": %llu, \"links_fired_mean\": %.2f, "
           "\"us_per_query\": %.2f}\n",
           sg_backend_name(b), K, (unsigned long long)cases, errors, good, answered, clean, scheduled,
           (double)fired / (double)(cases - errors), 1e6 * dt / (double)cases);
    sg_close(rt);
    return 0;
}
