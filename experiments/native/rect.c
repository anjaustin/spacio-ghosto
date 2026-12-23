/* For journal/native_rect.md: the number system of a bare rectangle, and wired rectangles designed by arithmetic. Its own few
 * lines apply the rule of the grid and the wires; the runtime and a Python simulator check them.
 *
 *   rect group W H            the counters of a bare W by H grid by the matrix rule, what a pulse at each port adds, each site's weight
 *   rect bare W H K           the number system against the tool's own stepping: every state if at most 20 sites, and K drawn cases
 *   rect bare-witness W H K   K drawn runs of pulses through the runtime, every tick, and the end against arithmetic; RECT_BACKEND=scalar
 *   rect bare-dump W H K      K drawn runs in words, for rect.py
 *   rect explore W H          exploration: every design of at most two wires on a shape of at most 12 sites, every state, against the law
 *   rect scan W H HI          the law alone, no stepping: for each number up to HI the first design on this shape that counts to it
 *                             with a carry, and the first that gives every share of it
 *   rect family LO HI         the designs of the one closed family found, 2 by K + 4 counting to 5 x 2^K - 3, for K from LO to HI
 *   rect run                  designs on standard input, as scan wrote them: each built, started and delayed by rule and stepped
 *   rect witness              the same runs through the runtime as programs, every tick compared; RECT_BACKEND=scalar for scalar
 *   rect dump K               one drawn program from each of the first K designs on standard input, in words, for rect.py
 *
 * Sites are numbered from the south-west, east along each row. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned __int128 u128;
typedef __int128 i128;
enum { MAXS = 64, MAXD = 6, MAXQ = 64, MAXEP = 4096, NONE = MAXS, MAXN = 1025, STACK = 4096, REST = 0, REFUSED, MET, UNREST };
typedef struct { unsigned src, dest, d; } wire;
typedef struct { unsigned w, h, n, entry, nw; wire wr[2]; } net;
typedef struct { unsigned long act[MAXS], out[MAXS][2]; } tally; /* pulses at each site; pulses leaving north and east from it */
typedef struct { unsigned ticks; uint64_t active[MAXEP], bits[MAXEP]; } episode;
static uint64_t rng = 0x9E3779B97F4A7C15ull ^ 20261223u;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }
static unsigned north_of(const net *g, unsigned s) { return s + g->w < g->n ? s + g->w : NONE; }
static unsigned east_of(const net *g, unsigned s) { return s % g->w + 1 < g->w ? s + 1 : NONE; }
static int shape(net *g, unsigned w, unsigned h) {
    if (!(w == 1 || w == 2 || w == 3 || w == 6) || !h || w * h > MAXS) return 1;
    *g = (net){w, h, w * h, 0, 0, {{0, 0, 0}, {0, 0, 0}}};
    return 0;
}
static unsigned ports(const net *g, unsigned *port) {
    unsigned np = 0;
    for (unsigned s = 0; s < g->n; s++) if (s % g->w == 0 || s / g->w == 0) port[np++] = s;
    return np;
}

/* The rule, in step. A site holding 0 sends north and holding 1 east, and flips. A wire puts a pulse at its destination d ticks
 * after any tick its source is active. One pulse into a port, followed until nothing moves and nothing is on a wire. */
static int pulse(const net *g, unsigned port, uint64_t *st, tally *ty, episode *ep) {
    uint64_t cur = 0;
    unsigned qt[MAXQ], qp[MAXQ], nq = 0;
    for (unsigned t = 0;; t++) {
        uint64_t in = t ? 0 : 1ull << port, next = 0;
        for (unsigned k = 0; k < nq;)
            if (qt[k] == t) {
                if (in >> qp[k] & 1) return REFUSED;
                in |= 1ull << qp[k], nq--, qt[k] = qt[nq], qp[k] = qp[nq];
            } else k++;
        if (!cur && !in && !nq) { if (ep) ep->ticks = t; return REST; }
        if (in & cur) return REFUSED;
        if (t == MAXEP) return UNREST;
        const uint64_t here = cur | in;
        for (uint64_t u = here; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctzll(u), east = *st >> s & 1, to = east ? east_of(g, s) : north_of(g, s);
            if (ty) ty->act[s]++, ty->out[s][east] += to == NONE;
            if (to != NONE) { if (next >> to & 1) return MET; next |= 1ull << to; }
        }
        for (unsigned k = 0; k < g->nw; k++)
            if (here >> g->wr[k].src & 1) { if (nq == MAXQ) return UNREST; qt[nq] = t + g->wr[k].d, qp[nq++] = g->wr[k].dest; }
        *st ^= here, cur = next;
        if (ep) ep->active[t] = here, ep->bits[t] = *st;
    }
}
/* The rule with no clock: one pulse at a time, each followed to its exit, the pulses the wires owe kept waiting. */
static int pulse_alone(const net *g, uint64_t *st, tally *ty) {
    unsigned stack[STACK], top = 0;
    unsigned long steps = 0;
    stack[top++] = g->entry;
    while (top)
        for (unsigned s = stack[--top]; s != NONE;) {
            const unsigned east = *st >> s & 1, to = east ? east_of(g, s) : north_of(g, s);
            if (++steps > 200000) return UNREST;
            for (unsigned k = 0; k < g->nw; k++) if (g->wr[k].src == s) { if (top == STACK) return UNREST; stack[top++] = g->wr[k].dest; }
            if (ty) ty->act[s]++, ty->out[s][east] += to == NONE;
            *st ^= 1ull << s, s = to;
        }
    return REST;
}

/* PART ONE. The number system of a bare grid. A pulse at the site x east and y north adds x^X (2 - x)^Y in the whole numbers with
 * a letter x, where x^W = 0 and (2 - x)^H = 0. Those two rules are the rows of a W by W matrix; putting it in diagonal form, with
 * every step kept, gives the counters and the digits of anything. All arithmetic is in 64 bits, which is enough for 64 sites. */
typedef struct { unsigned w, h, n, bits[MAXD]; uint64_t V[MAXD][MAXD], Vi[MAXD][MAXD], weight[MAXS][MAXD], amount[MAXS][MAXD]; } numsys;
static uint64_t inverse(uint64_t a) { uint64_t x = a; for (int i = 0; i < 6; i++) x *= 2 - a * x; return x; }
static unsigned twos(uint64_t a) { return a ? (unsigned)__builtin_ctzll(a) : 64; }
static uint64_t below(unsigned bits) { return bits == 64 ? ~0ull : (1ull << bits) - 1; }
static void digits(const numsys *ns, const uint64_t *c, uint64_t *dig) {
    for (unsigned i = 0; i < ns->w; i++) {
        dig[i] = 0;
        for (unsigned k = 0; k < ns->w; k++) dig[i] += c[k] * ns->V[k][i];
        dig[i] &= below(ns->bits[i]);
    }
}
static void numbers(numsys *ns, unsigned w, unsigned h) {
    uint64_t P[MAXS + 1][MAXD] = {{1}}, M[MAXD][MAXD] = {{0}}, c[MAXD], up[MAXD];
    memset(ns, 0, sizeof *ns), ns->w = w, ns->h = h, ns->n = w * h;
    for (unsigned j = 0; j < h; j++) for (unsigned k = 0; k < w; k++) P[j + 1][k] = 2 * P[j][k] - (k ? P[j][k - 1] : 0);
    for (unsigned i = 0; i < w; i++) {
        ns->V[i][i] = ns->Vi[i][i] = 1;
        for (unsigned k = i; k < w; k++) M[i][k] = P[h][k - i];
    }
    for (unsigned s = 0; s < w; s++) {
        unsigned v = 65, bi = s, bj = s;
        for (unsigned i = s; i < w; i++) for (unsigned j = s; j < w; j++) if (twos(M[i][j]) < v) v = twos(M[i][j]), bi = i, bj = j;
        for (unsigned k = 0; k < w; k++) {
            uint64_t t = M[s][k]; M[s][k] = M[bi][k], M[bi][k] = t;
            t = ns->Vi[s][k], ns->Vi[s][k] = ns->Vi[bj][k], ns->Vi[bj][k] = t;
        }
        for (unsigned k = 0; k < w; k++) {
            uint64_t t = M[k][s]; M[k][s] = M[k][bj], M[k][bj] = t;
            t = ns->V[k][s], ns->V[k][s] = ns->V[k][bj], ns->V[k][bj] = t;
        }
        ns->bits[s] = v;
        if (v == 64) continue;
        const uint64_t u = inverse(M[s][s] >> v);
        for (unsigned i = s + 1; i < w; i++) {
            const uint64_t f = (M[i][s] >> v) * u;
            for (unsigned k = s; k < w; k++) M[i][k] -= f * M[s][k];
        }
        for (unsigned j = s + 1; j < w; j++) {
            const uint64_t f = (M[s][j] >> v) * u;
            M[s][j] = 0;
            for (unsigned k = 0; k < w; k++) ns->V[k][j] -= f * ns->V[k][s], ns->Vi[s][k] += f * ns->Vi[j][k];
        }
    }
    for (unsigned a = 0; a < w; a++) /* largest counter first */
        for (unsigned b = a + 1; b < w; b++)
            if (ns->bits[b] > ns->bits[a]) {
                const unsigned t = ns->bits[a];
                ns->bits[a] = ns->bits[b], ns->bits[b] = t;
                for (unsigned k = 0; k < w; k++) {
                    uint64_t x = ns->V[k][a]; ns->V[k][a] = ns->V[k][b], ns->V[k][b] = x;
                    x = ns->Vi[a][k], ns->Vi[a][k] = ns->Vi[b][k], ns->Vi[b][k] = x;
                }
            }
    for (unsigned s = 0; s < ns->n; s++) {
        const unsigned x = s % w, y = s / w;
        for (unsigned k = 0; k < w; k++) c[k] = k >= x ? P[y][k - x] : 0, up[k] = k >= x ? P[y + 1][k - x] : 0;
        digits(ns, c, ns->amount[s]), digits(ns, up, c);
        for (unsigned i = 0; i < w; i++) ns->weight[s][i] = (ns->amount[s][i] - c[i]) & below(ns->bits[i]);
    }
}
/* READING. The number a state holds is the sum of the weights of the sites holding 1. */
static void read_state(const numsys *ns, uint64_t st, uint64_t *dig) {
    memset(dig, 0, MAXD * sizeof *dig);
    for (; st; st &= st - 1) for (unsigned i = 0; i < ns->w; i++) dig[i] += ns->weight[__builtin_ctzll(st)][i];
    for (unsigned i = 0; i < ns->w; i++) dig[i] &= below(ns->bits[i]);
}
/* Pulses waiting at sites, settled in one pass from the south-west: a site passes on half of what reaches it each way, the odd
 * one by its switch, and keeps the parity. No pulse is stepped. */
static uint64_t sweep(const net *g, uint64_t st, const u128 *waiting, u128 *left) {
    u128 in[MAXS];
    memcpy(in, waiting, g->n * sizeof *in), memset(left, 0, (g->w + g->h) * sizeof *left);
    for (unsigned s = 0; s < g->n; s++) {
        const unsigned b = st >> s & 1, n = north_of(g, s), e = east_of(g, s);
        const u128 north = (in[s] + 1 - b) / 2, east = in[s] - north;
        st ^= (uint64_t)(in[s] & 1) << s;
        if (n != NONE) in[n] += north; else left[s % g->w] += north;
        if (e != NONE) in[e] += east; else left[g->w + s / g->w] += east;
    }
    return st;
}
/* WRITING. Digits to a state: the digits as pulses waiting at the south ports of an empty grid, settled. */
static uint64_t write_state(const numsys *ns, const net *g, const uint64_t *dig) {
    u128 waiting[MAXS] = {0}, left[MAXS];
    for (unsigned k = 0; k < ns->w; k++) { uint64_t c = 0; for (unsigned i = 0; i < ns->w; i++) c += dig[i] * ns->Vi[i][k]; waiting[k] = c; }
    return sweep(g, 0, waiting, left);
}
static uint64_t pack(const numsys *ns, const uint64_t *dig) {
    uint64_t at = 0;
    for (unsigned i = 0, sh = 0; i < ns->w && ns->bits[i]; sh += ns->bits[i++]) at |= sh < 64 ? dig[i] << sh : 0;
    return at;
}
static void unpack(const numsys *ns, uint64_t at, uint64_t *dig) {
    for (unsigned i = 0, sh = 0; i < ns->w; sh += ns->bits[i++]) dig[i] = sh < 64 ? at >> sh & below(ns->bits[i]) : 0;
}
/* the counters for widths 1, 2 and 3 in closed form, as powers of two; 0 if this width has none */
static int closed(unsigned w, unsigned h, unsigned *bits) {
    static const unsigned three[8][3] = {{0, 0, 0}, {3, 0, 0}, {4, 2, 0}, {4, 4, 1}, {5, 4, 3}, {7, 4, 4}, {8, 6, 4}, {8, 8, 5}};
    if (w == 1) bits[0] = h;
    else if (w == 2) bits[0] = h + h % 2, bits[1] = h - h % 2;
    else if (w == 3) for (unsigned i = 0; i < 3; i++) bits[i] = 8 * (h / 8) + three[h % 8][i];
    return w <= 3;
}
static unsigned order_bits(const numsys *ns, const uint64_t *dig) {
    unsigned most = 0;
    for (unsigned i = 0; i < ns->w; i++) if (dig[i] && ns->bits[i] - twos(dig[i]) > most) most = ns->bits[i] - twos(dig[i]);
    return most;
}
static int group(unsigned w, unsigned h) {
    numsys ns;
    net g;
    unsigned port[MAXS];
    if (shape(&g, w, h)) return 1;
    const unsigned np = ports(&g, port);
    numbers(&ns, w, h);
    printf("group %ux%u counters", w, h);
    for (unsigned i = 0; i < w; i++) if (ns.bits[i]) printf(" 2^%u", ns.bits[i]);
    printf("\n");
    for (unsigned p = 0; p < np; p++) {
        printf("group %ux%u port %u adds", w, h, port[p]);
        for (unsigned i = 0; i < w; i++) if (ns.bits[i]) printf(" %llu", (unsigned long long)ns.amount[port[p]][i]);
        printf(" comes-round-in 2^%u\n", order_bits(&ns, ns.amount[port[p]]));
    }
    for (unsigned s = 0; s < g.n; s++) {
        printf("group %ux%u site %u weighs", w, h, s);
        for (unsigned i = 0; i < w; i++) if (ns.bits[i]) printf(" %llu", (unsigned long long)ns.weight[s][i]);
        printf("\n");
    }
    return 0;
}
static int same_left(const net *g, const tally *ty, const u128 *left) {
    int same = 1;
    for (unsigned s = 0; s < g->n; s++) {
        if (north_of(g, s) == NONE) same &= left[s % g->w] == ty->out[s][0];
        if (east_of(g, s) == NONE) same &= left[g->w + s / g->w] == ty->out[s][1];
    }
    return same;
}
static int bare(unsigned w, unsigned h, unsigned long K) {
    numsys ns;
    net g;
    unsigned port[MAXS], cf[MAXD] = {0};
    uint64_t dig[MAXD], to[MAXD];
    unsigned long x[20] = {0};
    if (shape(&g, w, h)) return 1;
    const unsigned np = ports(&g, port), n = g.n;
    numbers(&ns, w, h);
    const int has = closed(w, h, cf);
    int as_closed = 1, whole = 0;
    for (unsigned i = 0; i < w; i++) as_closed &= cf[i] == ns.bits[i], whole += (int)ns.bits[i];
    printf("bare %ux%u sites %u counters", w, h, n);
    for (unsigned i = 0; i < w; i++) if (ns.bits[i]) printf(" 2^%u", ns.bits[i]);
    printf(" product-is-2^sites %s closed-form %s", whole == (int)n ? "yes" : "NO", !has ? "none" : as_closed ? "same" : "DIFFERS");
    if (n <= 20) {
        const uint64_t states = 1ull << n;
        uint32_t *at = malloc(sizeof *at << n);
        uint8_t *seen = calloc(states, 1);
        if (!at || !seen) return 1;
        for (uint64_t st = 0; st < states; st++) {
            read_state(&ns, st, dig);
            const uint64_t idx = pack(&ns, dig);
            x[0] += !seen[idx], seen[idx] = 1, at[idx] = (uint32_t)st, x[1] += write_state(&ns, &g, dig) == st;
            for (unsigned p = 0; p < np; p++) {
                uint64_t next = st;
                int same = pulse(&g, port[p], &next, NULL, NULL) == REST;
                read_state(&ns, next, to);
                for (unsigned i = 0; i < w; i++) same &= to[i] == ((dig[i] + ns.amount[port[p]][i]) & below(ns.bits[i]));
                x[2]++, x[3] += (unsigned long)same;
            }
        }
        for (int neg = 0; neg < 2; neg++) /* is a site's switch the sum mod 2 of fixed binary digits of the number, or of minus the number */
            for (unsigned s = 0; s < n; s++) {
                uint64_t mask = 0;
                int affine = 1;
                const unsigned f0 = at[0] >> s & 1;
                for (unsigned i = 0; i < n; i++) {
                    uint64_t idx = 1ull << i;
                    if (neg) { unpack(&ns, idx, dig); for (unsigned k = 0; k < w; k++) dig[k] = (0 - dig[k]) & below(ns.bits[k]); idx = pack(&ns, dig); }
                    mask |= (uint64_t)((at[idx] >> s & 1) ^ f0) << i;
                }
                for (uint64_t idx = 0; idx < states && affine; idx++) {
                    uint64_t j = idx;
                    if (neg) { unpack(&ns, idx, dig); for (unsigned k = 0; k < w; k++) dig[k] = (0 - dig[k]) & below(ns.bits[k]); j = pack(&ns, dig); }
                    affine = (at[j] >> s & 1) == (f0 ^ ((unsigned)__builtin_popcountll(idx & mask) & 1));
                }
                x[4 + neg] += (unsigned long)affine;
            }
        printf(" every-state: states %llu numbers-distinct %lu written-back %lu pulses %lu add-as-rule %lu sites-read-by-digits %lu of-minus %lu",
               (unsigned long long)states, x[0], x[1], x[2], x[3], x[4], x[5]);
        free(at), free(seen);
    }
    for (unsigned p = 0; p < np; p++) { /* how many pulses into a port bring a state back, where that can be stepped */
        const unsigned ob = order_bits(&ns, ns.amount[port[p]]);
        if (ob > 22) { x[6]++; continue; }
        for (unsigned k = 0; k < 3; k++) {
            const uint64_t start = k ? draw() & below(n) : 0;
            uint64_t st = start, count = 0;
            do pulse(&g, port[p], &st, NULL, NULL), count++; while (st != start && count <= 1ull << ob);
            x[7]++, x[8] += count == 1ull << ob;
        }
    }
    for (unsigned long k = 0; k < K; k++) {
        const uint64_t start = draw() & below(n);
        uint64_t st = start, sum[MAXD];
        u128 waiting[MAXS] = {0}, left[MAXS], far[MAXS] = {0};
        tally ty;
        memset(&ty, 0, sizeof ty), read_state(&ns, start, dig), memcpy(sum, dig, sizeof sum);
        x[9]++, x[10] += write_state(&ns, &g, dig) == start;
        for (unsigned i = 0; i < 200; i++) {
            const unsigned p = port[draw() % np];
            pulse(&g, p, &st, &ty, NULL), waiting[p]++;
            for (unsigned d = 0; d < w; d++) sum[d] = (sum[d] + ns.amount[p][d]) & below(ns.bits[d]);
        }
        x[11] += write_state(&ns, &g, sum) == st, x[12] += sweep(&g, start, waiting, left) == st && same_left(&g, &ty, left);
        memcpy(sum, dig, sizeof sum); /* counts too large to step: the two ways of arithmetic against each other */
        for (unsigned p = 0; p < np; p++) {
            const uint64_t many = draw() >> 24;
            far[port[p]] = many;
            for (unsigned d = 0; d < w; d++) sum[d] = (sum[d] + many * ns.amount[port[p]][d]) & below(ns.bits[d]);
        }
        x[13] += write_state(&ns, &g, sum) == sweep(&g, start, far, left);
    }
    printf(" ports %u come-round: too-long-to-step %lu stepped %lu as-rule %lu drawn: cases %lu written-back %lu 200-pulses-by-digits %lu by-one-pass-with-exits %lu "
           "large-counts-both-ways-agree %lu\n", np, x[6], x[7], x[8], x[9], x[10], x[11], x[12], x[13]);
    return 0;
}

/* The run cut into programs the runtime can hold: each starts and ends at rest, a standing wire is one link for every tick. */
typedef void chunk(const net *g, uint64_t start, unsigned ticks, const unsigned *at, const unsigned *site, unsigned nd, const uint64_t *active, const uint64_t *bits, void *ctx);
static unsigned long walk(const net *g, uint64_t st, const unsigned *port, unsigned long pulses, chunk *fn, void *ctx) {
    static uint64_t active[SG_TICKS], bits[SG_TICKS];
    static unsigned at[SG_TICKS], site[SG_TICKS];
    unsigned ticks = 0, nd = 0;
    unsigned long chunks = 0;
    uint64_t start = st;
    episode ep;
    for (unsigned long i = 0; i < pulses; i++) {
        const unsigned p = port ? port[i] : g->entry;
        if (pulse(g, p, &st, NULL, &ep) || ep.ticks > SG_TICKS) return 0; /* refused, or one pulse outlasts a program */
        if (ticks + ep.ticks > SG_TICKS) { if (fn) fn(g, start, ticks, at, site, nd, active, bits, ctx); chunks++, ticks = nd = 0, start = ep.active[0] ^ ep.bits[0]; }
        at[nd] = ticks, site[nd++] = p;
        memcpy(active + ticks, ep.active, ep.ticks * sizeof *active), memcpy(bits + ticks, ep.bits, ep.ticks * sizeof *bits), ticks += ep.ticks;
    }
    if (fn) fn(g, start, ticks, at, site, nd, active, bits, ctx);
    return chunks + 1;
}
typedef struct { sg_runtime *rt; unsigned long programs, agree, ticks, links; uint64_t last; } seen;
static void by_runtime(const net *g, uint64_t start, unsigned ticks, const unsigned *at, const unsigned *site, unsigned nd, const uint64_t *active, const uint64_t *bits, void *ctx) {
    static sg_step trace[SG_TICKS];
    seen *c = ctx;
    const sg_plane first = {{start}};
    sg_program *prog = sg_program_new(ticks);
    sg_error rc = prog ? sg_grid(prog, g->w, g->h) : SG_LIMIT;
    int same = 1;
    for (unsigned k = 0; !rc && k < nd; k++) rc = sg_drive(prog, at[k], site[k]);
    for (unsigned k = 0; k < g->nw; k++)
        for (unsigned t = 0; !rc && t + g->wr[k].d < ticks; t++) rc = sg_wire(prog, t, g->wr[k].src, t + g->wr[k].d, g->wr[k].dest), c->links++;
    if (!rc) rc = sg_execute(c->rt, prog, &first, trace, SG_TICKS, NULL);
    sg_program_free(prog);
    for (unsigned t = 0; !rc && t < ticks; t++) {
        same &= trace[t].active.w[0] == active[t] && trace[t].bits.w[0] == bits[t];
        for (unsigned k = 1; k < SG_WORDS; k++) same &= !trace[t].active.w[k] && !trace[t].bits.w[k];
    }
    c->programs++, c->ticks += ticks, c->agree += !rc && same, c->last = rc ? ~0ull : trace[ticks - 1].bits.w[0];
}
static int open_runtime(seen *c, const char **name) {
#ifdef __aarch64__
    const char *want = getenv("RECT_BACKEND");
    const sg_backend backend = want && !strcmp(want, "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
#endif
    memset(c, 0, sizeof *c), *name = backend == SG_SCALAR ? "scalar" : "neon";
    return sg_open(&c->rt, backend) != SG_OK;
}
typedef struct { unsigned long at, want; } pick;
static void in_words(const net *g, uint64_t start, unsigned ticks, const unsigned *at, const unsigned *site, unsigned nd, const uint64_t *active, const uint64_t *bits, void *ctx) {
    pick *c = ctx;
    if (c->at++ != c->want) return;
    printf("prog %u %u %u %llx %u", g->w, g->h, ticks, (unsigned long long)start, nd);
    for (unsigned k = 0; k < nd; k++) printf(" %u %u", at[k], site[k]);
    printf(" %u", g->nw);
    for (unsigned k = 0; k < g->nw; k++) printf(" %u %u %u", g->wr[k].src, g->wr[k].dest, g->wr[k].d);
    printf(" %llx", (unsigned long long)bits[ticks - 1]);
    for (unsigned s = 0; s < g->n; s++) { unsigned n = 0; for (unsigned t = 0; t < ticks; t++) n += active[t] >> s & 1; printf(" %u", n); }
    printf("\n");
}
/* drawn runs of 24 pulses at drawn ports of a bare grid: through the runtime with the end against arithmetic, or in words */
static int bare_runs(unsigned w, unsigned h, unsigned long K, int words) {
    numsys ns;
    net g;
    seen c;
    const char *name = "";
    unsigned port[MAXS], run[24];
    unsigned long whole = 0, ends = 0;
    if (shape(&g, w, h) || (!words && open_runtime(&c, &name))) return 1;
    const unsigned np = ports(&g, port);
    numbers(&ns, w, h);
    for (unsigned long k = 0; k < K; k++) {
        const uint64_t start = draw() & below(g.n);
        uint64_t sum[MAXD];
        read_state(&ns, start, sum);
        for (unsigned i = 0; i < 24; i++) {
            run[i] = port[draw() % np];
            for (unsigned d = 0; d < w; d++) sum[d] = (sum[d] + ns.amount[run[i]][d]) & below(ns.bits[d]);
        }
        if (words) { pick one = {0, 0}; walk(&g, start, run, 24, in_words, &one); continue; }
        const unsigned long before = c.programs, agreed = c.agree, chunks = walk(&g, start, run, 24, by_runtime, &c);
        whole += chunks && c.programs - before == chunks && c.agree - agreed == chunks, ends += c.last == write_state(&ns, &g, sum);
    }
    if (!words) {
        printf("bare-witness %s %ux%u runs %lu programs %lu ticks %lu agree %lu runs-agreeing-throughout %lu ends-as-arithmetic %lu\n", name, w, h, K, c.programs, c.ticks,
               c.agree, whole, ends);
        sg_close(c.rt);
    }
    return 0;
}

/* PART TWO. The law of a wired grid, by arithmetic. Over one turn every site sends half its pulses each way and a wire's source
 * sends one more to the wire's destination for every pulse it has. The part of a pulse at a that reaches b through the grid is the
 * number of paths over 2 to their length. That gives the pulses at every site for each pulse put in; the turn is the fewest pulses
 * in for which every site has an even number. */
static u128 gcd(u128 a, u128 b) { while (b) { const u128 r = a % b; a = b, b = r; } return a; }
static u128 part(const net *g, unsigned a, unsigned b) {
    const unsigned ax = a % g->w, ay = a / g->w, bx = b % g->w, by = b / g->w, m = g->w + g->h - 2;
    u128 paths = 1;
    if (bx < ax || by < ay) return 0;
    for (unsigned i = 0; i < bx - ax; i++) paths = paths * (bx - ax + by - ay - i) / (i + 1);
    return paths << (m - (bx - ax + by - ay));
}
typedef struct { int tame, live, cross; unsigned long N, k[MAXS]; } law; /* the turn, and the times each site sends each way in it */
static law the_law(const net *g, unsigned long limit) {
    law r = {0, 0, 0, 0, {0}};
    const u128 S = (u128)1 << (g->w + g->h - 2);
    u128 q[2] = {0}, T[2][2] = {{0}}, num[2] = {0}, k[MAXS];
    i128 det = 1;
    for (unsigned i = 0; i < g->nw; i++) {
        q[i] = part(g, g->entry, g->wr[i].src);
        for (unsigned j = 0; j < g->nw; j++) T[i][j] = part(g, g->wr[j].dest, g->wr[i].src);
    }
    /* a wire no pulse can reach does nothing: it is left out */
    int live[2] = {q[0] != 0, q[1] != 0};
    live[0] |= live[1] && T[0][1], live[1] |= live[0] && T[1][0];
    for (unsigned i = 0; i < 2; i++) if (!live[i]) q[i] = T[i][0] = T[i][1] = T[0][i] = T[1][i] = 0;
    r.live = (g->nw < 1 || live[0]) && (g->nw < 2 || live[1]), r.cross = T[0][1] && T[1][0];
    det = (i128)((S - T[0][0]) * (S - T[1][1])) - (i128)(T[0][1] * T[1][0]);
    num[0] = q[0] * (S - T[1][1]) + T[0][1] * q[1], num[1] = (S - T[0][0]) * q[1] + T[1][0] * q[0];
    if (det <= 0) return r;
    r.tame = 1;
    const u128 den = 2 * S * (u128)det;
    u128 all = den;
    for (unsigned pass = 0; pass < 2; pass++) { /* the wires' sources first: they bound the turn from below */
        for (unsigned v = 0; v < g->n; v++) {
            if ((int)pass == (g->nw && (v == g->wr[0].src || (g->nw > 1 && v == g->wr[1].src)))) continue;
            k[v] = part(g, g->entry, v) * (u128)det;
            for (unsigned j = 0; j < g->nw; j++) k[v] += part(g, g->wr[j].dest, v) * num[j];
            all = gcd(all, k[v]);
        }
        if (den / all > limit) return r;
    }
    for (unsigned v = 0; v < g->n; v++) r.k[v] = (unsigned long)(k[v] / all);
    r.N = (unsigned long)(den / all);
    return r;
}
/* The rule for delays. A pulse keeps (tick less its distance from the south-west corner) all its life; wire k adds W + H + k
 * to that for the pulse it makes, so pulses of different descent are never on one site on one tick. */
static void set_delays(net *g) {
    for (unsigned k = 0; k < g->nw; k++) {
        const unsigned s = g->wr[k].src, d = g->wr[k].dest;
        g->wr[k].d = g->w + g->h + k + d % g->w + d / g->w - s % g->w - s / g->w;
    }
}
/* The rule for the start. Every site holds 1, as if it last sent north, unless the site north of it is a wire's source: then 0, as
 * if it last sent east. A site with one source to its north and the other to its east is boxed: it has to point at a source. */
static uint64_t start_state(const net *g, int *boxed) {
    uint64_t source = 0, st = 0;
    for (unsigned k = 0; k < g->nw; k++) source |= 1ull << g->wr[k].src;
    *boxed = 0;
    for (unsigned s = 0; s < g->n; s++) {
        const unsigned n = north_of(g, s), e = east_of(g, s);
        const int nc = n != NONE && (source >> n & 1), ec = e != NONE && (source >> e & 1);
        *boxed |= nc && ec;
        if (!nc) st |= 1ull << s;
    }
    return st;
}
/* which exit carries: the first site with an exit that sends once each way in a turn; north if it is in the top row */
static int carry_site(const net *g, const law *L) {
    for (unsigned v = 0; v < g->n; v++) if (L->k[v] == 1 && (north_of(g, v) == NONE || east_of(g, v) == NONE)) return (int)v;
    return -1;
}
/* how many p from 1 to N - 1 are the sum of the turn's counts at some set of exits */
static unsigned long shares(const net *g, const unsigned long *k, unsigned long N) {
    uint8_t can[MAXN] = {1};
    unsigned long got = 0;
    if (N >= MAXN) return 0;
    for (unsigned v = 0; v < g->n; v++)
        for (unsigned side = 0; side < 2; side++)
            if ((side ? east_of(g, v) : north_of(g, v)) == NONE && k[v] && k[v] < N)
                for (unsigned long s = N - 1; s >= k[v]; s--) can[s] |= can[s - k[v]];
    for (unsigned long p = 1; p < N; p++) got += can[p];
    return got;
}

typedef int visit(net *g, void *ctx);
/* Every design of at most two wires on one shape. A wire's destination is a port, not its source and not the entry port, and two
 * wires do not share a destination: the runtime would refuse the others. */
static int designs(net *g, visit *fn, void *ctx) {
    unsigned port[MAXS];
    const unsigned np = ports(g, port);
    for (unsigned nw = 0; nw <= 2; nw++)
        for (unsigned e = 0; e < np; e++)
            for (unsigned s1 = 0; s1 < (nw ? g->n : 1); s1++)
                for (unsigned d1 = 0; d1 < (nw ? np : 1); d1++)
                    for (unsigned s2 = s1; s2 < (nw > 1 ? g->n : s1 + 1); s2++)
                        for (unsigned d2 = 0; d2 < (nw > 1 ? np : 1); d2++) {
                            if (nw && (port[d1] == port[e] || port[d1] == s1)) continue;
                            if (nw > 1 && (port[d2] == port[e] || port[d2] == s2 || d2 == d1 || (s2 == s1 && d2 < d1))) continue;
                            g->entry = port[e], g->nw = nw, g->wr[0] = (wire){s1, port[d1], 1}, g->wr[1] = (wire){s2, port[d2], 1};
                            if (fn(g, ctx)) return 1;
                        }
    return 0;
}

/* EXPLORATION. Each design against the law over every state. */
typedef struct { uint64_t *map; uint8_t *mark; unsigned long x[3][20]; uint64_t law_carry[3], works[3], safe_works[3]; } explored;
static int explore_one(net *g, void *ctx) {
    explored *c = ctx;
    const uint64_t states = 1ull << g->n;
    const law L = the_law(g, ~0ul);
    unsigned long *x = c->x[g->nw];
    int unrest = 0;
    x[0]++, x[1] += (unsigned long)L.tame;
    for (uint64_t st = 0; st < states; st++) { uint64_t to = st; unrest |= pulse_alone(g, &to, NULL) != REST, c->map[st] = to; }
    x[2] += !unrest, x[3] += (!unrest) == L.tame;
    if (unrest || !L.tame) return 0;
    memset(c->mark, 0, states);
    for (uint64_t st = 0; st < states; st++) {
        uint64_t at = st;
        if (c->mark[st]) continue;
        while (!c->mark[at]) c->mark[at] = 1, at = c->map[at];
        if (c->mark[at] == 1) {
            tally ty;
            unsigned long len = 0;
            uint64_t cs = at;
            int same = 1;
            memset(&ty, 0, sizeof ty);
            do len++, pulse_alone(g, &cs, &ty); while (cs != at);
            for (unsigned v = 0; v < g->n; v++) same &= ty.act[v] == 2 * L.k[v] && ty.out[v][0] == (north_of(g, v) == NONE) * L.k[v] && ty.out[v][1] == (east_of(g, v) == NONE) * L.k[v];
            x[4]++, x[5] += len == L.N, x[6] += (unsigned long)same;
        }
        for (at = st; c->mark[at] == 1; at = c->map[at]) c->mark[at] = 2;
    }
    /* the start and the delays by rule: on a cycle, and one turn in step with nothing refused and no two arriving together */
    int boxed, clean = 1;
    const uint64_t start = start_state(g, &boxed);
    uint64_t st = start, timed = start;
    const int safe = !L.cross && !boxed;
    for (unsigned long i = 0; i < L.N; i++) st = c->map[st];
    set_delays(g);
    for (unsigned long i = 0; i < L.N && clean; i++) clean = pulse(g, g->entry, &timed, NULL, NULL) == REST;
    const int back = st == start, works = back && clean && timed == start, carry = carry_site(g, &L) >= 0;
    x[7]++, x[8] += (unsigned long)back, x[9] += (unsigned long)clean, x[10] += (unsigned long)safe, x[11] += safe && back, x[12] += safe && clean, x[13] += (unsigned long)carry,
    x[14] += carry && works, x[15] += carry && safe, x[16] += carry && safe && works;
    if (carry && L.N <= 64) c->law_carry[g->nw] |= 1ull << (L.N - 1), c->works[g->nw] |= (uint64_t)works << (L.N - 1), c->safe_works[g->nw] |= (uint64_t)(works && safe) << (L.N - 1);
    return 0;
}
static int explore(unsigned w, unsigned h) {
    net g;
    explored c;
    if (shape(&g, w, h) || g.n > 12) return 1;
    memset(&c, 0, sizeof c), c.map = malloc(sizeof *c.map << g.n), c.mark = malloc(1u << g.n);
    if (!c.map || !c.mark || designs(&g, explore_one, &c)) return 1;
    for (unsigned nw = 0; nw <= 2; nw++) {
        const unsigned long *x = c.x[nw];
        printf("explore %ux%u wires %u designs %lu tame-by-law %lu every-state-rests %lu the-two-agree %lu | tame: cycles %lu length-as-law %lu counts-as-law %lu | designs %lu "
               "start-on-a-cycle %lu a-turn-clean %lu | safe %lu start-on-a-cycle %lu a-turn-clean %lu | with-a-carry-by-law %lu work %lu safe %lu work %lu | "
               "to-64: carry-by-law %llx work %llx safe-work %llx\n", w, h, nw, x[0], x[1], x[2], x[3], x[4], x[5], x[6], x[7], x[8], x[9], x[10], x[11], x[12], x[13], x[14],
               x[15], x[16], (unsigned long long)c.law_carry[nw], (unsigned long long)c.works[nw], (unsigned long long)c.safe_works[nw]);
    }
    free(c.map), free(c.mark);
    return 0;
}

/* THE DESIGN RULE. The law alone on every design of a shape: for each number, the first design in the order of the rule. */
typedef struct { unsigned key, entry, nw; wire wr[2]; } choice; /* key: wires, then safe or not; 0 for none yet */
typedef struct { unsigned long hi, tried, in_range; choice best[2][MAXN]; } scanned;
static int scan_one(net *g, void *ctx) {
    scanned *c = ctx;
    const law L = the_law(g, c->hi);
    c->tried++;
    if (!L.tame || !L.live || !L.N) return 0;
    c->in_range++;
    int boxed;
    start_state(g, &boxed);
    const unsigned key = 1 + 2 * g->nw + (unsigned)(L.cross || boxed);
    const int kinds[2] = {carry_site(g, &L) >= 0, L.N > 1 && shares(g, L.k, L.N) == L.N - 1};
    for (int kind = 0; kind < 2; kind++)
        if (kinds[kind] && (!c->best[kind][L.N].key || key < c->best[kind][L.N].key)) c->best[kind][L.N] = (choice){key, g->entry, g->nw, {g->wr[0], g->wr[1]}};
    return 0;
}
static int scan(unsigned w, unsigned h, unsigned long hi) {
    static scanned c;
    net g;
    if (shape(&g, w, h) || w + h > 34 || hi >= MAXN) return 1;
    c.hi = hi;
    if (designs(&g, scan_one, &c)) return 1;
    for (int kind = 0; kind < 2; kind++)
        for (unsigned long N = 2; N <= hi; N++) {
            const choice *b = &c.best[kind][N];
            if (b->key) printf("cand %s %s %lu %u %u %u %u %u %u %u %u %u %u\n", kind ? "shares" : "counter", w == 1 || h == 1 ? "line" : "rect", N, b->nw, (b->key - 1) & 1, g.n, w, h,
                               b->entry, b->nw ? b->wr[0].src : 0, b->nw ? b->wr[0].dest : 0, b->nw > 1 ? b->wr[1].src : 0, b->nw > 1 ? b->wr[1].dest : 0);
        }
    printf("scanned %ux%u up-to %lu designs %lu with-a-turn-in-range %lu\n", w, h, hi, c.tried, c.in_range);
    return 0;
}

/* The family: entry in the west column two below the top; a wire from the east column three below the top to the south-east
 * corner, and one from the north-east corner to the west column three below the top. */
static int family(unsigned lo, unsigned hi) {
    for (unsigned k = lo; k <= hi && k <= 7; k++) {
        const unsigned h = k + 4;
        printf("cand counter family %lu 2 1 %u 2 %u %u %u 1 %u %u\n", (5ul << k) - 3, 2 * h, h, 2 * (h - 2), 2 * (h - 3) + 1, 2 * h - 1, 2 * (h - 3));
    }
    return 0;
}
/* A design from a line of scan, built with the delays and the start of the rule. */
typedef struct { char kind[16], cls[16]; unsigned long N; unsigned unsafe; net g; uint64_t start; } design;
static int next_design(design *d) {
    char line[256];
    unsigned nw, sites, w, h, e, s1, d1, s2, d2;
    int boxed;
    while (fgets(line, sizeof line, stdin))
        if (sscanf(line, "cand %15s %15s %lu %u %u %u %u %u %u %u %u %u %u", d->kind, d->cls, &d->N, &nw, &d->unsafe, &sites, &w, &h, &e, &s1, &d1, &s2, &d2) == 13
            && !shape(&d->g, w, h) && nw <= 2 && d->N < MAXN) {
            d->g.entry = e, d->g.nw = nw, d->g.wr[0] = (wire){s1, d1, 1}, d->g.wr[1] = (wire){s2, d2, 1};
            set_delays(&d->g), d->start = start_state(&d->g, &boxed);
            return 1;
        }
    return 0;
}
/* Two turns in step from the start. Works: nothing refused, no two arriving together, every pulse rests, back first at pulse N and
 * again at 2N, every exit sends in every window of N pulses what the law says; a counter's carry leaves once in each turn. */
static int run(void) {
    static unsigned long cum[2 * MAXN][2 * MAXS];
    design d;
    unsigned long sum[2][2][2][2] = {{{{0}}}}, came_back = 0, as_law = 0, most = 0; /* held out or not; counter or shares; safe or not; all and working */
    while (next_design(&d)) {
        const net *g = &d.g;
        const law L = the_law(g, ~0ul);
        const int cs = carry_site(g, &L), shares_kind = !strcmp(d.kind, "shares");
        unsigned long bad[4] = {0}, back = 0, again = 0, longest = 0, ticks = 0, windows = 0, exact = 0, odd = 0;
        uint64_t st = d.start;
        tally ty;
        episode ep;
        memset(&ty, 0, sizeof ty), memset(cum[0], 0, sizeof cum[0]);
        for (unsigned long i = 1; i <= 2 * d.N; i++) {
            const int kind = pulse(g, g->entry, &st, &ty, &ep);
            if (kind) { bad[kind]++; break; }
            if (st == d.start) { if (!back) back = i; else if (!again) again = i; }
            if (ep.ticks > longest) longest = ep.ticks;
            ticks += ep.ticks;
            for (unsigned v = 0; v < g->n; v++) cum[i][2 * v] = ty.out[v][0], cum[i][2 * v + 1] = ty.out[v][1];
            if (i == d.N) for (unsigned v = 0; v < g->n; v++) odd += ty.act[v] != 2 * L.k[v];
        }
        const int clean = !bad[REFUSED] && !bad[MET] && !bad[UNREST];
        for (unsigned v = 0; clean && v < g->n; v++)
            for (unsigned side = 0; side < 2; side++) {
                const unsigned long want = (side ? east_of(g, v) : north_of(g, v)) == NONE ? L.k[v] : 0;
                for (unsigned long i = 0; i <= d.N; i++) windows++, exact += cum[i + d.N][2 * v + side] - cum[i][2 * v + side] == want;
            }
        const unsigned long got = shares(g, L.k, d.N);
        const int turns = clean && L.N == d.N && back == d.N && again == 2 * d.N && exact == windows && !odd,
                  ok = turns && (shares_kind ? got == d.N - 1 : cs >= 0);
        printf("run %s %s N %lu %ux%u entry %u wires %u", d.kind, d.cls, d.N, g->w, g->h, g->entry, g->nw);
        for (unsigned k = 0; k < g->nw; k++) printf(" %u>%u/%u", g->wr[k].src, g->wr[k].dest, g->wr[k].d);
        const int held = g->w == 1 || g->h == 1 ? g->n > 9 : g->n > 12;
        printf(" %s %s start %llx carry %s-exit-of-site %d back-at %lu again-at %lu refused %lu met %lu unrest %lu sites-not-as-law %lu exit-windows %lu exact %lu shares %lu of %lu "
               "longest %lu ticks %lu %s\n", held ? "held-out" : "explored", d.unsafe ? "not-safe" : "safe", (unsigned long long)d.start, cs >= 0 && north_of(g, (unsigned)cs) != NONE ? "east" : "north", cs,
               back, again, bad[REFUSED], bad[MET], bad[UNREST], odd, windows, exact, got, d.N - 1, longest, ticks, ok ? "works" : "FAILS");
        sum[held][shares_kind][!d.unsafe][0]++, sum[held][shares_kind][!d.unsafe][1] += (unsigned long)ok;
        came_back += clean && back, as_law += clean && back && turns;
        if (longest > most) most = longest;
    }
    for (int held = 0; held < 2; held++)
        for (int kind = 0; kind < 2; kind++)
            printf("summary run %s %s safe %lu work %lu not-safe %lu work %lu\n", held ? "held-out" : "explored", kind ? "shares" : "counters", sum[held][kind][1][0], sum[held][kind][1][1],
                   sum[held][kind][0][0], sum[held][kind][0][1]);
    printf("summary run clean-and-back-at-all %lu of-them-first-at-N-with-every-count-the-law's %lu longest-pulse %lu\n", came_back, as_law, most);
    return 0;
}
static int witness(void) {
    seen c;
    const char *name;
    design d;
    unsigned long n = 0, whole = 0, not_run = 0;
    if (open_runtime(&c, &name)) return 1;
    while (next_design(&d)) {
        const unsigned long before = c.programs, agreed = c.agree, chunks = walk(&d.g, d.start, NULL, 2 * d.N, by_runtime, &c);
        n++, not_run += !chunks, whole += chunks && c.programs - before == chunks && c.agree - agreed == chunks;
    }
    printf("witness %s designs %lu not-run-by-the-tool %lu programs %lu ticks %lu links %lu agree %lu designs-agreeing-throughout %lu\n", name, n, not_run, c.programs, c.ticks,
           c.links, c.agree, whole);
    sg_close(c.rt);
    return 0;
}
static int dump(unsigned long K) {
    design d;
    for (unsigned long k = 0; k < K && next_design(&d); k++) {
        const unsigned long chunks = walk(&d.g, d.start, NULL, 2 * d.N, NULL, NULL);
        if (!chunks) continue;
        pick one = {0, draw() % chunks};
        walk(&d.g, d.start, NULL, 2 * d.N, in_words, &one);
    }
    return 0;
}

int main(int argc, char **argv) {
    const unsigned long a = argc > 2 ? strtoul(argv[2], NULL, 10) : 0, b = argc > 3 ? strtoul(argv[3], NULL, 10) : 0, c = argc > 4 ? strtoul(argv[4], NULL, 10) : 0;
    if (argc == 4 && !strcmp(argv[1], "group")) return group((unsigned)a, (unsigned)b);
    if (argc == 5 && !strcmp(argv[1], "bare")) return bare((unsigned)a, (unsigned)b, c);
    if (argc == 5 && !strcmp(argv[1], "bare-witness")) return bare_runs((unsigned)a, (unsigned)b, c, 0);
    if (argc == 5 && !strcmp(argv[1], "bare-dump")) return bare_runs((unsigned)a, (unsigned)b, c, 1);
    if (argc == 4 && !strcmp(argv[1], "explore")) return explore((unsigned)a, (unsigned)b);
    if (argc == 5 && !strcmp(argv[1], "scan")) return scan((unsigned)a, (unsigned)b, c);
    if (argc == 4 && !strcmp(argv[1], "family") && a >= 2 && a <= b) return family((unsigned)a, (unsigned)b);
    if (argc == 2 && !strcmp(argv[1], "run")) return run();
    if (argc == 2 && !strcmp(argv[1], "witness")) return witness();
    if (argc == 3 && !strcmp(argv[1], "dump") && a) return dump(a);
    fprintf(stderr, "usage: rect group W H | bare W H K | bare-witness W H K | bare-dump W H K | explore W H | scan W H HI | family LO HI | run | witness | dump K\n");
    return 2;
}
