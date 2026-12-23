/* For journal/native_modulus.md: a counter to any number, designed to order. One column, wires from a site back to a port, and a
 * rule that writes the design down from the number. Its own few lines apply the rule of the grid and the wires; the runtime and a
 * Python simulator check them.
 *
 *   modulus explore W H          exploration: every design of at most two wires on one shape, every start state; which numbers up to 64
 *                                it counts to, with a carry and without
 *   modulus columns H            every design of at most two wires on a column of H sites: each number it counts to with a carry,
 *                                and whether the two-wire rule claims that number
 *   modulus rule N               the design the rule writes for N: within two wires if it can, and with as many wires as it needs
 *   modulus test LO HI           build each N by rule and run it: comes to rest, returns at N and not before, carries once
 *   modulus witness LO HI        the same runs through the runtime as programs, every tick compared; MODULUS_BACKEND=scalar for scalar
 *   modulus chain LO HI          every ordered pair in the range chained by the carry, run and put through the runtime
 *   modulus chain-drawn LO HI K  K drawn pairs from the range, the same
 *   modulus dump LO HI K         K drawn programs of single counters and K of chained pairs, in words, for modulus.py
 *
 * Sites are numbered from the south-west, east along each row; a second grid follows the first. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXS = 64, MAXW = 24, MAXQ = 32, MAXEP = 512, NONE = MAXS, MAXN = 4097, REST = 0, REFUSED, MET, UNREST };
typedef struct { unsigned src, dest, d; } wire;
typedef struct { unsigned n, grids, gw[2], gh[2], entry, nw; uint8_t north[MAXS], east[MAXS]; wire w[MAXW]; } net;
typedef struct { unsigned long act[MAXS], out[MAXS][2]; } tally; /* pulses at each site; pulses leaving north and east from it */
typedef struct { unsigned ticks; uint64_t active[MAXEP], bits[MAXEP]; } episode;
static uint64_t rng = 0x9E3779B97F4A7C15ull ^ 20261223u;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }

static int add_grid(net *g, unsigned w, unsigned h) {
    const unsigned base = g->n;
    if (g->grids == 2 || !w || !h || base + w * h > MAXS) return 1;
    g->gw[g->grids] = w, g->gh[g->grids++] = h;
    for (unsigned k = 0; k < w * h; k++) {
        g->north[base + k] = (uint8_t)(k + w < w * h ? base + k + w : NONE);
        g->east[base + k] = (uint8_t)(k % w + 1 < w ? base + k + 1 : NONE);
    }
    g->n += w * h;
    return 0;
}
/* One pulse into the entry port, followed until nothing moves and nothing is on a wire. A site holding 0 sends north and holding 1
 * east, and flips. A wire puts a pulse at its destination d ticks after any tick its source is active. */
static int pulse(const net *g, uint64_t *st, tally *ty, episode *ep) {
    uint64_t cur = 0;
    unsigned qt[MAXQ], qp[MAXQ], nq = 0;
    for (unsigned t = 0;; t++) {
        uint64_t in = t ? 0 : 1ull << g->entry, next = 0;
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
            const unsigned s = (unsigned)__builtin_ctzll(u), east = *st >> s & 1, to = east ? g->east[s] : g->north[s];
            if (ty) ty->act[s]++, ty->out[s][east] += to == NONE;
            if (to != NONE) { if (next >> to & 1) return MET; next |= 1ull << to; }
        }
        for (unsigned k = 0; k < g->nw; k++)
            if (here >> g->w[k].src & 1) { if (nq == MAXQ) return UNREST; qt[nq] = t + g->w[k].d, qp[nq++] = g->w[k].dest; }
        *st ^= here, cur = next;
        if (ep) ep->active[t] = here, ep->bits[t] = *st;
    }
}

/* The rule. N = 2^v M with M odd; T is the number of binary digits of M; J is the set of 1 digits of 2^T - 1 - M. */
typedef struct { unsigned h, entry, nw; wire w[MAXW]; const char *family; } plan;
static int rule(unsigned long N, int any, plan *p) {
    unsigned v = 0, T = 0, e = 1;
    if (N < 2) return 1;
    while (!(N >> v & 1)) v++;
    const unsigned long M = N >> v;
    while (M >> T) T++;
    const unsigned long gap = (1ul << T) - 1 - M;
    memset(p, 0, sizeof *p);
    if (M == 1) { p->h = v, p->family = "bare"; return 0; }
    if (!any && __builtin_popcountl(gap) > 1) {
        for (unsigned a = 2; a < T; a++)
            for (unsigned b = a; a + b <= T + 1; b++)
                if (((1ul << a) - 1) * ((1ul << b) - 1) == M) {
                    p->h = a + b + 2 + v, p->entry = 2, p->nw = 2, p->family = "product";
                    p->w[0] = (wire){a, 0, 1}, p->w[1] = (wire){a + 1 + b, a + 1, 1};
                    return 0;
                }
        return 1;
    }
    while (gap >> e & 1) e++;
    p->h = T + e + v, p->entry = e, p->family = !gap ? "all-ones" : __builtin_popcountl(gap) == 1 ? "one-zero" : "more-wires";
    p->w[p->nw++] = (wire){T, 0, 1};
    for (unsigned j = 1; j < T; j++) if (gap >> j & 1) p->w[p->nw++] = (wire){0, j, j == 1 ? 2 : 1};
    return 0;
}
static int build(const plan *p, net *g) {
    const unsigned base = g->n;
    if (g->nw + p->nw + 1 > MAXW || add_grid(g, 1, p->h)) return 1;
    for (unsigned k = 0; k < p->nw; k++) g->w[g->nw++] = (wire){base + p->w[k].src, base + p->w[k].dest, p->w[k].d};
    return 0;
}
static void words(const plan *p) {
    printf("%s column-of %u entry %u wires %u", p->family, p->h, p->entry, p->nw);
    for (unsigned k = 0; k < p->nw; k++) printf(" %u>%u/%u", p->w[k].src, p->w[k].dest, p->w[k].d);
}

/* count pulses from all switches at 0: when the start first comes back, how often the carry leaves, and what went wrong if anything. */
typedef struct { unsigned long back, carries, on, bad[4], odd, top, longest, ticks; } outcome;
static outcome count(const net *g, unsigned long pulses, unsigned carry) {
    outcome r = {0};
    tally ty;
    episode ep;
    uint64_t st = 0;
    memset(&ty, 0, sizeof ty);
    for (unsigned long i = 1; i <= pulses; i++) {
        const unsigned long before = ty.out[carry][0];
        const int kind = pulse(g, &st, &ty, &ep);
        if (kind) { r.bad[kind]++; break; }
        if (ty.out[carry][0] != before) r.carries += ty.out[carry][0] - before, r.on = i;
        if (!st && !r.back) r.back = i;
        if (ep.ticks > r.longest) r.longest = ep.ticks;
        r.ticks += ep.ticks;
    }
    for (unsigned s = 0; s < g->n; s++) r.odd += ty.act[s] & 1;
    r.top = ty.act[carry];
    return r;
}
static int works(const outcome *r, unsigned long N) { return r->back == N && r->carries == 1 && !r->bad[REFUSED] && !r->bad[MET] && !r->bad[UNREST]; }

static int rule_mode(unsigned long N) {
    for (int any = 0; any < 2; any++) {
        plan p;
        printf("rule %lu %s: ", N, any ? "any-wires" : "two-wires");
        if (rule(N, any, &p)) { printf("not covered\n"); continue; }
        words(&p);
        printf(" start all-0 carry north-exit-of-site %u\n", p.h - 1);
    }
    return 0;
}
static int test(unsigned long lo, unsigned long hi) {
    unsigned long sum[2][9] = {{0}}, with[2][MAXW] = {{0}};
    for (unsigned long N = lo; N <= hi; N++)
        for (int any = 0; any < 2; any++) {
            plan p;
            net g = {0};
            sum[any][0]++;
            if (rule(N, any, &p)) { printf("%s N %lu not covered\n", any ? "any" : "two", N); continue; }
            if (build(&p, &g)) return 1;
            g.entry = p.entry;
            const outcome r = count(&g, N, p.h - 1);
            const int ok = works(&r, N);
            printf("%s N %lu ", any ? "any" : "two", N), words(&p);
            printf(" back-at %lu carries %lu on-pulse %lu refused %lu met %lu unrest %lu sites-with-odd-count %lu pulses-at-top %lu longest %lu ticks %lu %s\n",
                   r.back, r.carries, r.on, r.bad[REFUSED], r.bad[MET], r.bad[UNREST], r.odd, r.top, r.longest, r.ticks, ok ? "works" : "FAILS");
            sum[any][1]++, sum[any][2] += (unsigned long)ok, sum[any][3] += r.odd == 0 && r.top == 2, sum[any][4] += r.ticks, sum[any][8] += r.on == 1, with[any][p.nw]++;
            if (p.nw > sum[any][5]) sum[any][5] = p.nw;
            if (p.h > sum[any][6]) sum[any][6] = p.h;
            if (r.longest > sum[any][7]) sum[any][7] = r.longest;
        }
    for (int any = 0; any < 2; any++) {
        printf("summary %s from %lu to %lu numbers %lu covered %lu work %lu every-site-even-and-top-twice %lu carry-on-the-first-pulse %lu ticks %lu most-wires %lu most-sites %lu "
               "longest-pulse %lu designs-by-wires", any ? "any-wires" : "two-wires", lo, hi, sum[any][0], sum[any][1], sum[any][2], sum[any][3], sum[any][8], sum[any][4], sum[any][5],
               sum[any][6], sum[any][7]);
        for (unsigned k = 0; k < MAXW; k++) if (with[any][k]) printf(" %u:%lu", k, with[any][k]);
        printf("\n");
    }
    return 0;
}

/* The run cut into programs the runtime can hold: each starts and ends at rest, a standing wire is one link for every tick. */
typedef void chunk(const net *g, uint64_t start, unsigned ticks, const unsigned *drives, unsigned nd, const uint64_t *active, const uint64_t *bits, void *ctx);
static unsigned long walk(const net *g, unsigned long pulses, chunk *fn, void *ctx) {
    static uint64_t active[SG_TICKS], bits[SG_TICKS];
    static unsigned drives[SG_TICKS];
    const unsigned limit = g->nw && SG_WIRES / g->nw < SG_TICKS ? SG_WIRES / g->nw : SG_TICKS;
    unsigned ticks = 0, nd = 0;
    unsigned long chunks = 0;
    uint64_t st = 0, start = 0;
    episode ep;
    for (unsigned long i = 0; i < pulses; i++) {
        if (pulse(g, &st, NULL, &ep) || ep.ticks > limit) return 0;
        if (ticks + ep.ticks > limit) { if (fn) fn(g, start, ticks, drives, nd, active, bits, ctx); chunks++, ticks = nd = 0, start = ep.active[0] ^ ep.bits[0]; }
        drives[nd++] = ticks;
        memcpy(active + ticks, ep.active, ep.ticks * sizeof *active), memcpy(bits + ticks, ep.bits, ep.ticks * sizeof *bits), ticks += ep.ticks;
    }
    if (fn) fn(g, start, ticks, drives, nd, active, bits, ctx);
    return chunks + 1;
}
typedef struct { sg_runtime *rt; unsigned long programs, agree, ticks, links; } seen;
static void by_runtime(const net *g, uint64_t start, unsigned ticks, const unsigned *drives, unsigned nd, const uint64_t *active, const uint64_t *bits, void *ctx) {
    static sg_step trace[SG_TICKS];
    seen *c = ctx;
    const sg_plane first = {{start}};
    sg_program *prog = sg_program_new(ticks);
    sg_error rc = prog ? SG_OK : SG_LIMIT;
    int same = 1;
    for (unsigned k = 0; !rc && k < g->grids; k++) rc = sg_grid(prog, g->gw[k], g->gh[k]);
    for (unsigned k = 0; !rc && k < nd; k++) rc = sg_drive(prog, drives[k], g->entry);
    for (unsigned k = 0; k < g->nw; k++)
        for (unsigned t = 0; !rc && t + g->w[k].d < ticks; t++) rc = sg_wire(prog, t, g->w[k].src, t + g->w[k].d, g->w[k].dest), c->links++;
    if (!rc) rc = sg_execute(c->rt, prog, &first, trace, SG_TICKS, NULL);
    sg_program_free(prog);
    for (unsigned t = 0; !rc && t < ticks; t++) {
        same &= trace[t].active.w[0] == active[t] && trace[t].bits.w[0] == bits[t];
        for (unsigned k = 1; k < SG_WORDS; k++) same &= !trace[t].active.w[k] && !trace[t].bits.w[k];
    }
    c->programs++, c->ticks += ticks, c->agree += !rc && same;
}
static int open_runtime(seen *c, const char **name) {
#ifdef __aarch64__
    const char *want = getenv("MODULUS_BACKEND");
    const sg_backend backend = want && !strcmp(want, "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
#endif
    memset(c, 0, sizeof *c), *name = backend == SG_SCALAR ? "scalar" : "neon";
    return sg_open(&c->rt, backend) != SG_OK;
}
static int witness(unsigned long lo, unsigned long hi) {
    seen c;
    const char *name;
    unsigned long counters = 0, whole = 0;
    if (open_runtime(&c, &name)) return 1;
    for (unsigned long N = lo; N <= hi; N++)
        for (int any = 0; any < 2; any++) {
            plan p, q;
            net g = {0};
            if (rule(N, any, &p) || (any && !rule(N, 0, &q) && !memcmp(&p, &q, sizeof p))) continue; /* the same design is run once */
            if (build(&p, &g)) return 1;
            g.entry = p.entry;
            const unsigned long before = c.programs, agreed = c.agree, chunks = walk(&g, N, by_runtime, &c);
            counters++, whole += chunks && c.programs - before == chunks && c.agree - agreed == chunks;
        }
    printf("witness %s from %lu to %lu designs %lu programs %lu ticks %lu links %lu agree %lu designs-agreeing-throughout %lu\n", name, lo, hi, counters, c.programs,
           c.ticks, c.links, c.agree, whole);
    sg_close(c.rt);
    return 0;
}

/* Two counters in one program: the top site of the first linked to the entry port of the second. The top site is active twice
 * in each turn of the first, so the second is built to count to twice B. */
static int chained(unsigned long A, unsigned long B, net *g, unsigned *carry) {
    plan p, q;
    if (rule(A, 1, &p) || rule(2 * B, 1, &q) || build(&p, g) || build(&q, g)) return 1;
    g->entry = p.entry, g->w[g->nw++] = (wire){p.h - 1, p.h + q.entry, 1}, *carry = p.h + q.h - 1;
    return 0;
}
static void chain_one(unsigned long A, unsigned long B, seen *c, const char *name, unsigned long *sum) {
    net g = {0};
    unsigned carry;
    if (chained(A, B, &g, &carry)) { printf("chain %lu %lu cannot be built\n", A, B); sum[0]++; return; }
    const outcome r = count(&g, A * B, carry);
    const unsigned long before = c->programs, agreed = c->agree, chunks = walk(&g, A * B, by_runtime, c);
    const int ok = works(&r, A * B), same = chunks && c->programs - before == chunks && c->agree - agreed == chunks;
    printf("chain %lu %lu product %lu sites %u wires %u back-at %lu carries %lu on-pulse %lu refused %lu met %lu unrest %lu longest %lu ticks %lu %s runtime %s programs %lu agree %lu\n",
           A, B, A * B, g.n, g.nw, r.back, r.carries, r.on, r.bad[REFUSED], r.bad[MET], r.bad[UNREST], r.longest, r.ticks, ok ? "works" : "FAILS", name, chunks,
           c->agree - agreed);
    sum[0]++, sum[1] += (unsigned long)ok, sum[2] += (unsigned long)same;
}
static int chain(unsigned long lo, unsigned long hi, unsigned long drawn) {
    seen c;
    const char *name;
    unsigned long sum[3] = {0};
    if (open_runtime(&c, &name)) return 1;
    if (drawn) for (unsigned long k = 0; k < drawn; k++) { const unsigned long A = lo + draw() % (hi - lo + 1), B = lo + draw() % (hi - lo + 1); chain_one(A, B, &c, name, sum); }
    else for (unsigned long A = lo; A <= hi; A++) for (unsigned long B = lo; B <= hi; B++) chain_one(A, B, &c, name, sum);
    printf("summary chain %s %s from %lu to %lu pairs %lu count-to-the-product-and-carry-once %lu runtime-agrees-throughout %lu programs %lu ticks %lu agree %lu\n",
           drawn ? "drawn" : "every", name, lo, hi, sum[0], sum[1], sum[2], c.programs, c.ticks, c.agree);
    sg_close(c.rt);
    return 0;
}

typedef struct { unsigned long at, want; } pick;
static void in_words(const net *g, uint64_t start, unsigned ticks, const unsigned *drives, unsigned nd, const uint64_t *active, const uint64_t *bits, void *ctx) {
    pick *c = ctx;
    if (c->at++ != c->want) return;
    printf("prog %u", g->grids);
    for (unsigned k = 0; k < g->grids; k++) printf(" %u %u", g->gw[k], g->gh[k]);
    printf(" %u %llx %u %u", ticks, (unsigned long long)start, g->entry, nd);
    for (unsigned k = 0; k < nd; k++) printf(" %u", drives[k]);
    printf(" %u", g->nw);
    for (unsigned k = 0; k < g->nw; k++) printf(" %u %u %u", g->w[k].src, g->w[k].dest, g->w[k].d);
    printf(" %llx", (unsigned long long)bits[ticks - 1]);
    for (unsigned s = 0; s < g->n; s++) { unsigned n = 0; for (unsigned t = 0; t < ticks; t++) n += active[t] >> s & 1; printf(" %u", n); }
    printf("\n");
}
static int dump(unsigned long lo, unsigned long hi, unsigned long K) {
    for (unsigned long k = 0; k < 2 * K; k++) {
        net g = {0};
        plan p;
        unsigned carry;
        unsigned long pulses;
        if (k < K) {
            pulses = lo + draw() % (hi - lo + 1);
            if (rule(pulses, (int)(k & 1), &p) && rule(pulses, 1, &p)) return 1;
            if (build(&p, &g)) return 1;
            g.entry = p.entry;
        } else {
            const unsigned long A = 2 + draw() % 23, B = 2 + draw() % 23;
            if (chained(A, B, &g, &carry)) return 1;
            pulses = A * B;
        }
        const unsigned long chunks = walk(&g, pulses, NULL, NULL);
        if (!chunks) return 1;
        pick c = {0, draw() % chunks};
        walk(&g, pulses, in_words, &c);
    }
    return 0;
}

/* Every design of at most two wires on one shape. A wire's destination is a port, not its source and not the entry port, and two
 * wires do not share a destination: the runtime would refuse the others. Delays tried: 1, 2 and W + H for each wire. */
static void try_design(net *g, int all, unsigned long (*cnt)[4][MAXN], char (*example)[MAXN][200], unsigned long *longer, uint64_t *map, uint8_t *ok, uint8_t *mark) {
    static uint8_t found[4][MAXN];
    const uint64_t states = 1ull << g->n;
    const unsigned del[3] = {1, 2, g->gw[0] + g->gh[0]}, top = all ? MAXN - 1 : 64;
    memset(found, 0, sizeof found);
    for (unsigned a = 0; a < (g->nw > 0 ? 3u : 1u); a++)
        for (unsigned b = 0; b < (g->nw > 1 ? 3u : 1u); b++) {
            g->w[0].d = del[a], g->w[1].d = del[b];
            for (uint64_t st = 0; st < states; st++) { uint64_t to = st; ok[st] = pulse(g, &to, NULL, NULL) == REST, map[st] = to; }
            memset(mark, 0, states);
            for (uint64_t st = 0; st < states; st++) {
                uint64_t at = st;
                if (mark[st]) continue;
                while (!mark[at] && ok[at]) mark[at] = 1, at = map[at];
                if (mark[at] == 1 && ok[at]) {
                    unsigned long len = 0, in_one = 0, once = 0, pulses_in[MAXS] = {0};
                    uint64_t c = at;
                    int exit_site = -1, exit_dir = 0;
                    tally ty, was;
                    memset(&ty, 0, sizeof ty);
                    do {
                        was = ty, len++, pulse(g, &c, &ty, NULL);
                        for (unsigned s = 0; s < g->n; s++) pulses_in[s] += ty.act[s] != was.act[s];
                    } while (c != at);
                    for (unsigned s = 0; s < g->n; s++) {
                        in_one |= pulses_in[s] == 1, once |= ty.act[s] == 1;
                        for (int dir = 0; dir < 2; dir++) if (ty.out[s][dir] == 1 && exit_site < 0) exit_site = (int)s, exit_dir = dir;
                    }
                    if (len > top) { if (!found[0][0]) found[0][0] = 1, longer[g->nw]++; }
                    else {
                        const int kinds[4] = {1, exit_site >= 0, in_one != 0, once != 0};
                        for (int k = 0; k < 4; k++) if (kinds[k] && !found[k][len]) found[k][len] = 1, cnt[g->nw][k][len]++;
                        if (kinds[1] && !example[g->nw][len][0]) {
                            int n = snprintf(example[g->nw][len], 200, "entry %u", g->entry);
                            for (unsigned k = 0; k < g->nw; k++) n += snprintf(example[g->nw][len] + n, 200 - (size_t)n, " %u>%u/%u", g->w[k].src, g->w[k].dest, g->w[k].d);
                            snprintf(example[g->nw][len] + n, 200 - (size_t)n, " start %llx carry %s-exit-of-site %d", (unsigned long long)at, exit_dir ? "east" : "north", exit_site);
                        }
                    }
                }
                for (at = st; mark[at] == 1; at = map[at]) mark[at] = 2;
            }
        }
}
static int explore(unsigned w, unsigned h, int all) {
    static unsigned long cnt[3][4][MAXN], longer[3], designs[3];
    static char example[3][MAXN][200];
    net g = {0};
    unsigned port[MAXS], np = 0;
    if (w * h > 12 || add_grid(&g, w, h)) return 1;
    uint64_t *map = malloc(sizeof *map << g.n);
    uint8_t *ok = malloc(1u << g.n), *mark = malloc(1u << g.n);
    if (!map || !ok || !mark) return 1;
    for (unsigned s = 0; s < g.n; s++) if (s % w == 0 || s / w == 0) port[np++] = s;
    for (unsigned e = 0; e < np; e++) {
        g.entry = port[e], g.nw = 0, designs[0]++, try_design(&g, all, cnt, example, longer, map, ok, mark);
        for (unsigned s1 = 0; s1 < g.n; s1++)
            for (unsigned d1 = 0; d1 < np; d1++) {
                if (port[d1] == g.entry || port[d1] == s1) continue;
                g.w[0].src = s1, g.w[0].dest = port[d1], g.nw = 1, designs[1]++, try_design(&g, all, cnt, example, longer, map, ok, mark);
                for (unsigned s2 = s1; s2 < g.n; s2++)
                    for (unsigned d2 = 0; d2 < np; d2++) {
                        if (port[d2] == g.entry || port[d2] == s2 || d2 == d1 || (s2 == s1 && d2 < d1)) continue;
                        g.w[1].src = s2, g.w[1].dest = port[d2], g.nw = 2, designs[2]++, try_design(&g, all, cnt, example, longer, map, ok, mark);
                    }
            }
    }
    if (!all) {
        for (unsigned k = 0; k < 3; k++) {
            for (unsigned n = 1; n <= 64; n++)
                if (cnt[k][0][n]) printf("reach %ux%u wires %u N %u designs-that-cycle %lu with-an-exit-once-a-cycle %lu with-a-site-active-in-one-pulse-only %lu with-a-site-active-once %lu | %s\n",
                                         w, h, k, n, cnt[k][0][n], cnt[k][1][n], cnt[k][2][n], cnt[k][3][n], example[k][n]);
            printf("designs %ux%u wires %u tried %lu with-a-cycle-longer-than-64 %lu\n", w, h, k, designs[k], longer[k]);
        }
    } else {
        unsigned long found = 0, claimed = 0, fit = 0, fit_found = 0;
        plan p;
        for (unsigned n = 2; n < MAXN; n++) {
            const unsigned long with = cnt[0][1][n] + cnt[1][1][n] + cnt[2][1][n];
            const int in = !rule(n, 0, &p), fits = in && p.h <= h;
            if (with) {
                const unsigned k = cnt[0][1][n] ? 0 : cnt[1][1][n] ? 1 : 2;
                printf("column %u N %u designs-with-a-carry %lu rule %s | %s\n", h, n, with, in ? "claims" : "does-not-claim", example[k][n]), found++, claimed += (unsigned long)in;
            }
            fit += (unsigned long)fits, fit_found += fits && with;
        }
        printf("summary column %u designs %lu numbers-counted-with-a-carry %lu the-rule-claims %lu does-not %lu rule-designs-that-fit %lu of-them-found %lu\n", h,
               designs[0] + designs[1] + designs[2], found, claimed, found - claimed, fit, fit_found);
    }
    free(map), free(ok), free(mark);
    return 0;
}

int main(int argc, char **argv) {
    const unsigned long a = argc > 2 ? strtoul(argv[2], NULL, 10) : 0, b = argc > 3 ? strtoul(argv[3], NULL, 10) : 0, c = argc > 4 ? strtoul(argv[4], NULL, 10) : 0;
    if (argc == 4 && !strcmp(argv[1], "explore") && (a == 1 || a == 2 || a == 3 || a == 6)) return explore((unsigned)a, (unsigned)b, 0);
    if (argc == 3 && !strcmp(argv[1], "columns")) return explore(1, (unsigned)a, 1);
    if (argc == 3 && !strcmp(argv[1], "rule")) return rule_mode(a);
    if (argc == 4 && !strcmp(argv[1], "test") && a >= 2 && a <= b) return test(a, b);
    if (argc == 4 && !strcmp(argv[1], "witness") && a >= 2 && a <= b) return witness(a, b);
    if (argc == 4 && !strcmp(argv[1], "chain") && a >= 2 && a <= b) return chain(a, b, 0);
    if (argc == 5 && !strcmp(argv[1], "chain-drawn") && a >= 2 && a <= b && c) return chain(a, b, c);
    if (argc == 5 && !strcmp(argv[1], "dump") && a >= 2 && a <= b && c) return dump(a, b, c);
    fprintf(stderr, "usage: modulus explore W H | columns H | rule N | test LO HI | witness LO HI | chain LO HI | chain-drawn LO HI K | dump LO HI K\n");
    return 2;
}
