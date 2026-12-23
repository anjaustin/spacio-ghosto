/* For journal/native_fewest.md: how few wires a part needs. (A) The fewest wires for a counter to N with a carry, over every design
 * on every shape searched, by arithmetic that is necessary and is checked by running; and a rule that builds a counter from the
 * factors of N. (B) The fewest links, wires and wires put up that reset a line of sites. Its own few lines apply the rule of the grid,
 * the wires and the links; the runtime and a Python simulator check them.
 *
 *   fewest brute W H K TOP      every design of exactly K wires from every starting state with no clock, against the arithmetic; and
 *                               every design that carries, at every delay tried, against the run with no clock (at most 10 sites)
 *   fewest solve W H K TOP [E]  every design of exactly K wires by the arithmetic (entry port E only, if given); for each number up
 *                               to TOP, designs are run until one is confirmed
 *   fewest table TOP CUT        reads solve lines: for each N the fewest wires and the smallest grid, and a design line for each; and
 *                               for N up to CUT and above it the counts, the factor rule against the fewest, and the lower bounds
 *   fewest rule LO HI           the design the factor rule writes for each N, as design lines
 *   fewest run                  reads design lines: each run for N pulses by the clock: back at N, one carry, nothing refused or met
 *   fewest witness              reads design lines: each run cut into programs and put through the runtime, NEON and scalar
 *   fewest dump K               reads design lines: K drawn programs in words, for fewest.py
 *   fewest stand N K            every K wires standing at once on a column of N sites: the fewest states any pulses leave with the
 *                               far end dropped, which sets reset the column and in how few pulses; by running up to 7 sites, by
 *                               the arithmetic alone above. FEWEST_LIST=1 lists each set that resets
 *   fewest plan N               wires put up and taken down between pulses on a column of N sites: fewest pulses and fewest wires put
 *                               up, for any wires, one at a time, and one place only (at most 5 sites)
 *   fewest links N MODE [C]     the reset as a program with one link for each site, from every state or C drawn: MODE reset, chosen,
 *                               close (pulses one tick apart), sequencer (one driven pulse), carry (set off by a counter's carry),
 *                               late (the same from the counter's other states), standing (the same with a link for every tick).
 *                               FEWEST_DUMP=K writes K drawn programs in words for fewest.py instead
 *   fewest fan N                N - 1 wires standing at once and one pulse
 *   fewest ladder K MODE [C]    K wires standing at once on a column of 2^(K-1) + 1 sites: MODE first (one pulse) or each (one
 *                               pulse into every port)
 *
 * Sites are numbered from the south-west, east along each row; a second grid follows the first. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXS = 64, MAXW = 16, MAXK = 6, MAXQ = 64, MAXEP = 640, NONE = MAXS, TOP = 1024, CAP = 1 << 20, REST = 0, REFUSED, MET, UNREST };
typedef __int128 big;
typedef struct { unsigned src, dest, d; } wire;
typedef struct { unsigned w, h, n, entry, nw; uint8_t north[MAXS], east[MAXS]; wire wr[MAXW]; } net;
typedef struct { unsigned long act[MAXS], out[MAXS][2]; } tally; /* pulses at each site; pulses leaving north and east from it */
typedef struct { unsigned ticks; uint64_t active[MAXEP], bits[MAXEP]; } episode;

static int shape(net *g, unsigned w, unsigned h) {
    memset(g, 0, sizeof *g);
    if (!(w == 1 || w == 2 || w == 3 || w == 6) || !h || w * h > MAXS) return 1;
    g->w = w, g->h = h, g->n = w * h;
    for (unsigned k = 0; k < g->n; k++) g->north[k] = (uint8_t)(k + w < g->n ? k + w : NONE), g->east[k] = (uint8_t)(k % w + 1 < w ? k + 1 : NONE);
    return 0;
}
static int is_port(const net *g, unsigned s) { return s % g->w == 0 || s / g->w == 0; }

/* One pulse into a port by the clock. A site holding 0 sends north and holding 1 east, and flips. A wire puts a pulse at its
 * destination d ticks after any tick its source is active. A delivery onto an arriving pulse is refused. */
static int pulse(const net *g, uint64_t *st, unsigned port, tally *ty, episode *ep) {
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
            const unsigned s = (unsigned)__builtin_ctzll(u), east = *st >> s & 1, to = east ? g->east[s] : g->north[s];
            if (ty) ty->act[s]++, ty->out[s][east] += to == NONE;
            if (to != NONE) { if (next >> to & 1) return MET; next |= 1ull << to; }
        }
        for (unsigned k = 0; k < g->nw; k++)
            if (here >> g->wr[k].src & 1) { if (nq == MAXQ) return UNREST; qt[nq] = t + g->wr[k].d, qp[nq++] = g->wr[k].dest; }
        *st ^= here, cur = next;
        if (ep) ep->active[t] = here, ep->bits[t] = *st;
    }
}
/* The same pulse with no clock: each site takes all the pulses waiting at it at once, the first by its switch and the rest
 * alternating. Where nothing is refused and nothing meets, this is what every choice of delays gives. It never rests if the switches
 * come back as they were with at least as many pulses waiting at every site: then the same moves can be made again for ever. */
static unsigned long BACKSTOP, LIMIT = CAP;
static int settle(const net *g, uint64_t *st, unsigned port, tally *ty) {
    unsigned long wait[MAXS] = {0}, kept[MAXS] = {0}, total = 0, power = 1, lam = 0;
    uint64_t was = *st;
    wait[port] = kept[port] = 1;
    for (;;) {
        int busy = 0, more = 1;
        for (unsigned s = 0; s < g->n; s++) {
            const unsigned long c = wait[s], north = (c + !(*st >> s & 1)) / 2;
            if (!c) continue;
            if ((total += c) > LIMIT) { BACKSTOP++; return UNREST; }
            wait[s] = 0, busy = 1, *st ^= (uint64_t)(c & 1) << s;
            if (ty) ty->act[s] += c;
            if (g->north[s] != NONE) wait[g->north[s]] += north; else if (ty) ty->out[s][0] += north;
            if (g->east[s] != NONE) wait[g->east[s]] += c - north; else if (ty) ty->out[s][1] += c - north;
            for (unsigned k = 0; k < g->nw; k++) if (g->wr[k].src == s) wait[g->wr[k].dest] += c;
        }
        if (!busy) return REST;
        for (unsigned s = 0; s < g->n; s++) more &= wait[s] >= kept[s];
        if (more && *st == was) return UNREST;
        if (++lam == power) power *= 2, lam = 0, was = *st, memcpy(kept, wait, sizeof kept);
    }
}

/* The arithmetic. In one turn of a counter every site is active an even number of times and sends half north and half east. So the
 * numbers of pulses at the sites solve a set of linear equations, and a carry is an exit whose site is active exactly twice. rate[j][i]
 * is the pulses at site j for each pulse put in at site i in the bare grid, times 2^(w+h-2). */
static big rate[MAXS][MAXS];
static unsigned SCALE;
static void rates(const net *g) {
    SCALE = g->w + g->h - 2;
    for (unsigned i = 0; i < g->n; i++)
        for (unsigned j = 0; j < g->n; j++) {
            const int dx = (int)(j % g->w) - (int)(i % g->w), dy = (int)(j / g->w) - (int)(i / g->w);
            big ways = 1;
            for (int k = 1; k <= dx; k++) ways = ways * (dy + k) / k;
            rate[j][i] = dx < 0 || dy < 0 ? 0 : ways << (SCALE - (unsigned)(dx + dy));
        }
}
static big det(big m[MAXK][MAXK], unsigned k) {
    if (k == 0) return 1;
    if (k == 1) return m[0][0];
    big sum = 0, sub[MAXK][MAXK];
    for (unsigned c = 0; c < k; c++) {
        for (unsigned r = 1; r < k; r++) for (unsigned q = 0, at = 0; q < k; q++) if (q != c) sub[r - 1][at++] = m[r][q];
        sum += (c & 1 ? -m[0][c] : m[0][c]) * det(sub, k - 1);
    }
    return sum;
}
/* The number a design counts to with a carry, by the arithmetic alone; 0 if it has none, or a wire that never fires. */
static unsigned long arithmetic(const net *g, unsigned long top) {
    const unsigned k = g->nw;
    big m[MAXK][MAXK], sw[MAXK][MAXK], x[MAXK], r[MAXS], least = 0;
    for (unsigned a = 0; a < k; a++) for (unsigned b = 0; b < k; b++) m[a][b] = (a == b ? (big)1 << SCALE : 0) - rate[g->wr[a].src][g->wr[b].dest];
    const big d = det(m, k);
    if (d <= 0) return 0;
    for (unsigned b = 0; b < k; b++) {
        memcpy(sw, m, sizeof sw);
        for (unsigned a = 0; a < k; a++) sw[a][b] = rate[g->wr[a].src][g->entry];
        if ((x[b] = det(sw, k)) <= 0) return 0;
    }
    for (unsigned j = 0; j < g->n; j++) {
        r[j] = rate[j][g->entry] * d;
        for (unsigned b = 0; b < k; b++) r[j] += rate[j][g->wr[b].dest] * x[b];
        if (r[j] < 0) return 0;
        if (r[j] && (!least || r[j] < least)) least = r[j];
    }
    const big whole = d << (SCALE + 1);
    if (whole % least || whole / least < 2 || whole / least > (big)top) return 0;
    for (unsigned j = 0; j < g->n; j++) if (r[j] % least) return 0;
    for (unsigned j = 0; j < g->n; j++) if (r[j] == least && (g->north[j] == NONE || g->east[j] == NONE)) return (unsigned long)(whole / least);
    return 0;
}

enum { NO_REST, OTHER_TURN, NO_CARRY, NO_DELAYS, WHYS };
typedef struct { uint64_t start; unsigned site, dir; unsigned long turns, same, why[WHYS]; } found;
/* A design the arithmetic passes, run: the state it settles into from all 0, the turn through it, the carry, and the first delays of
 * at most maxd each at which nothing is refused and nothing meets. The delays are left in the design. Where it fails, why is counted:
 * a pulse never rests, the turn reached from all 0 is not of N pulses, no exit lets out one pulse a turn, or no delays serve. */
static int confirm(net *g, unsigned long N, unsigned maxd, found *f) {
    static uint64_t seen[TOP + 1];
    uint64_t slow = 0, fast = 0;
    unsigned long power = 1, lam = 1;
    tally ty, timed;
    if (settle(g, &fast, g->entry, NULL)) return f->why[NO_REST]++, 0;
    while (slow != fast) {
        if (power == lam) { if ((power *= 2) > CAP) return f->why[OTHER_TURN]++, 0; slow = fast, lam = 0; }
        if (settle(g, &fast, g->entry, NULL)) return f->why[NO_REST]++, 0;
        lam++;
    }
    if (lam != N || N > TOP) return f->why[OTHER_TURN]++, 0;
    memset(&ty, 0, sizeof ty), f->start = fast, f->site = NONE;
    for (unsigned long i = 0; i < N; i++) settle(g, &fast, g->entry, &ty), seen[i] = fast;
    for (unsigned s = 0; s < g->n && f->site == NONE; s++) for (unsigned dir = 0; dir < 2; dir++) if (ty.out[s][dir] == 1) { f->site = s, f->dir = dir; break; }
    if (f->site == NONE) return f->why[NO_CARRY]++, 0;
    for (unsigned k = 0; k < g->nw; k++) g->wr[k].d = 1;
    for (;;) {
        unsigned long i = 0, same = 1;
        unsigned k = 0;
        memset(&timed, 0, sizeof timed), fast = f->start;
        while (i < N && !pulse(g, &fast, g->entry, &timed, NULL)) same &= fast == seen[i++];
        if (i == N) { f->turns++, f->same += same && !memcmp(&ty, &timed, sizeof ty); return 1; }
        while (k < g->nw && g->wr[k].d == maxd) g->wr[k++].d = 1;
        if (k == g->nw) return f->why[NO_DELAYS]++, 0;
        g->wr[k].d++;
    }
}
static void words(const net *g, const found *f, char *to, size_t room) {
    int n = snprintf(to, room, "entry %u", g->entry);
    for (unsigned k = 0; k < g->nw; k++) n += snprintf(to + n, room - (size_t)n, " %u>%u/%u", g->wr[k].src, g->wr[k].dest, g->wr[k].d);
    snprintf(to + n, room - (size_t)n, " start %llx carry %s-exit-of-site %u", (unsigned long long)f->start, f->dir ? "east" : "north", f->site);
}
/* Every design of exactly k wires on the shape: the entry is a port; a wire runs from any site to a port that is not its source, not
 * the entry and not another wire's destination, as the runtime requires of wires that stand. */
static void each(net *g, unsigned k, unsigned from, void (*fn)(net *, void *), void *ctx) {
    if (k == g->nw) { fn(g, ctx); return; }
    for (unsigned d = from; d < g->n; d++) {
        if (!is_port(g, d) || d == g->entry) continue;
        for (unsigned s = 0; s < g->n; s++) if (s != d) g->wr[k] = (wire){s, d, 1}, each(g, k + 1, d + 1, fn, ctx);
    }
}
static void designs(net *g, unsigned k, int only, void (*fn)(net *, void *), void *ctx) {
    g->nw = k;
    for (unsigned e = 0; e < g->n; e++) if (is_port(g, e) && (only < 0 || e == (unsigned)only)) g->entry = e, each(g, 0, 0, fn, ctx);
}

/* solve: every design by the arithmetic; for each number, designs are run until one is confirmed. */
typedef struct { unsigned long top, designs, pass[TOP + 1], tried[TOP + 1]; unsigned maxd; int done[TOP + 1]; char how[TOP + 1][200]; found f; } solving;
static void solve_one(net *g, void *ctx) {
    solving *c = ctx;
    const unsigned long N = arithmetic(g, c->top);
    c->designs++;
    if (!N) return;
    c->pass[N]++;
    if (c->done[N]) return;
    net copy = *g;
    c->tried[N]++;
    if (confirm(&copy, N, c->maxd, &c->f)) c->done[N] = 1, words(&copy, &c->f, c->how[N], sizeof c->how[N]);
}
static int solve(unsigned w, unsigned h, unsigned k, unsigned long top, int only) {
    static solving c;
    net g;
    unsigned long numbers = 0, passes = 0, tried = 0, confirmed = 0;
    if (shape(&g, w, h) || k > MAXK || top > TOP || (k + 1) * (w + h - 2) + 8 > 126) return 1;
    rates(&g), c.top = top, c.maxd = w + h + 2;
    designs(&g, k, only, solve_one, &c);
    for (unsigned long N = 2; N <= top; N++) {
        if (!c.pass[N]) continue;
        numbers++, passes += c.pass[N], tried += c.tried[N], confirmed += (unsigned long)c.done[N];
        printf("need %u %u wires %u N %lu designs-by-arithmetic %lu run %lu %s %s\n", w, h, k, N, c.pass[N], c.tried[N], c.done[N] ? "confirmed" : "NONE-CONFIRMED", c.how[N]);
    }
    printf("solved %u %u wires %u to %lu designs %lu numbers-by-arithmetic %lu designs-passing %lu run %lu numbers-confirmed %lu timed-turns %lu same-as-with-no-clock %lu "
           "not-confirmed: never-rests %lu another-turn-from-all-0 %lu no-exit-with-one-pulse %lu no-delays-up-to-%u %lu\n", w, h, k, top, c.designs, numbers, passes, tried, confirmed, c.f.turns, c.f.same,
           c.f.why[NO_REST], c.f.why[OTHER_TURN], c.f.why[NO_CARRY], c.maxd, c.f.why[NO_DELAYS]);
    return 0;
}

/* brute: every design from every starting state with no clock, against the arithmetic; then every design that carries, at every
 * delay from 1 to maxd for each wire, against the run with no clock. */
typedef struct {
    unsigned long top, designs, both, neither, differ, mixed, carrying, some, none, vectors, legit, same, cnt[TOP + 1], timed[TOP + 1];
    unsigned maxd;
    uint64_t *map;
    uint8_t *ok, *mark;
} bruting;
static void brute_one(net *g, void *ctx) {
    bruting *c = ctx;
    const uint64_t states = 1ull << g->n;
    const unsigned long by_rule = arithmetic(g, states);
    unsigned long len_carry = 0, lens = 0, first_len = 0;
    uint64_t at_carry = 0;
    c->designs++;
    for (uint64_t st = 0; st < states; st++) { uint64_t to = st; c->ok[st] = settle(g, &to, g->entry, NULL) == REST, c->map[st] = to; }
    memset(c->mark, 0, states);
    for (uint64_t st = 0; st < states; st++) {
        uint64_t at = st;
        if (c->mark[st]) continue;
        while (!c->mark[at] && c->ok[at]) c->mark[at] = 1, at = c->map[at];
        if (c->mark[at] == 1 && c->ok[at]) {
            unsigned long len = 0, live = 1, carry = 0;
            uint64_t s = at;
            tally ty;
            memset(&ty, 0, sizeof ty);
            do len++, settle(g, &s, g->entry, &ty); while (s != at);
            for (unsigned k = 0; k < g->nw; k++) live &= ty.act[g->wr[k].src] > 0;
            for (unsigned q = 0; q < g->n; q++) carry |= ty.out[q][0] == 1 || ty.out[q][1] == 1;
            if (live) { if (!first_len) first_len = len; lens |= len != first_len; }
            if (live && carry && len > 1 && !len_carry) len_carry = len, at_carry = at;
        }
        for (at = st; c->mark[at] == 1; at = c->map[at]) c->mark[at] = 2;
    }
    c->mixed += lens;
    if (by_rule == len_carry) { if (by_rule) c->both++; else c->neither++; } else c->differ++;
    if (!len_carry || len_carry > TOP) return;
    c->carrying++, c->cnt[len_carry]++;
    /* every delay */
    static uint64_t seen[TOP + 1];
    tally ty, timed;
    uint64_t s = at_carry;
    unsigned long legit = 0;
    memset(&ty, 0, sizeof ty);
    for (unsigned long i = 0; i < len_carry; i++) settle(g, &s, g->entry, &ty), seen[i] = s;
    net copy = *g;
    for (;;) {
        unsigned long i = 0, same = 1;
        unsigned k = 0;
        memset(&timed, 0, sizeof timed), s = at_carry, c->vectors++;
        while (i < len_carry && !pulse(&copy, &s, copy.entry, &timed, NULL)) same &= s == seen[i++];
        if (i == len_carry) legit++, c->legit++, c->same += same && !memcmp(&ty, &timed, sizeof ty);
        while (k < copy.nw && copy.wr[k].d == c->maxd) copy.wr[k++].d = 1;
        if (k == copy.nw) break;
        copy.wr[k].d++;
    }
    if (legit) c->some++, c->timed[len_carry]++; else c->none++;
}
static int brute(unsigned w, unsigned h, unsigned k, unsigned long top) {
    static bruting c;
    net g;
    if (shape(&g, w, h) || g.n > 10 || k > MAXK || top > TOP) return 1;
    rates(&g), c.top = top, c.maxd = k < 3 ? w + h + 2 : 4;
    c.map = malloc(sizeof *c.map << g.n), c.ok = malloc(1u << g.n), c.mark = malloc(1u << g.n);
    if (!c.map || !c.ok || !c.mark) return 1;
    designs(&g, k, -1, brute_one, &c);
    for (unsigned long N = 2; N <= top; N++)
        if (c.cnt[N]) printf("count %u %u wires %u N %lu designs-with-a-carry %lu with-delays-that-work %lu\n", w, h, k, N, c.cnt[N], c.timed[N]);
    printf("brute %u %u wires %u designs %lu arithmetic-and-run-agree-on-a-number %lu agree-on-none %lu DISAGREE %lu designs-with-turns-of-two-lengths %lu designs-with-a-carry %lu "
           "with-some-delay-that-works %lu with-none-up-to-%u %lu delay-choices %lu nothing-refused-or-met %lu of-them-same-as-with-no-clock %lu\n", w, h, k, c.designs, c.both, c.neither,
           c.differ, c.mixed, c.carrying, c.some, c.maxd, c.none, c.vectors, c.legit, c.same);
    free(c.map), free(c.ok), free(c.mark);
    return 0;
}

/* A program as the runtime has it: grids, pulses driven into ports at ticks, and links. A link (tick, site, later, dest) puts a pulse
 * at dest on tick later if site is active on tick; it holds dest on that tick whether it fires or not. */
enum { UNBUILT = 4, PENDING = 5, MAXDRIVE = 2048 };
typedef struct { unsigned tick, site, later, dest; } link;
typedef struct { unsigned grids, gw[3], gh[3], n, ticks, nd, nl, dt[MAXDRIVE], dp[MAXDRIVE]; link l[SG_WIRES]; } program;
static int bit(const sg_plane *p, unsigned i) { return (int)(p->w[i / 64] >> i % 64 & 1); }
static void flip(sg_plane *p, unsigned i) { p->w[i / 64] ^= 1ull << i % 64; }
static int more_grid(program *p, unsigned w, unsigned h) {
    if (p->grids == 3 || !(w == 1 || w == 2 || w == 3 || w == 6) || !h || p->n + w * h > SG_SITES) return 1;
    p->gw[p->grids] = w, p->gh[p->grids++] = h, p->n += w * h;
    return 0;
}
static int drive(program *p, unsigned tick, unsigned port) {
    if (p->nd == MAXDRIVE) return 1;
    p->dt[p->nd] = tick, p->dp[p->nd++] = port;
    return 0;
}
static int join(program *p, unsigned tick, unsigned site, unsigned later, unsigned dest) {
    if (p->nl == SG_WIRES) return 1;
    p->l[p->nl++] = (link){tick, site, later, dest};
    return 0;
}
/* The whole program by the tool's own lines, tick by tick. UNBUILT if two things hold one port on one tick; REFUSED if a pulse is
 * put on a site a pulse is arriving at; PENDING if a pulse is still inside at the end. */
static int play(const program *p, sg_plane st, sg_step *trace) {
    static sg_plane in[SG_TICKS], held[SG_TICKS];
    static uint16_t north[SG_SITES], east[SG_SITES], first[SG_TICKS], then[SG_WIRES];
    sg_plane cur = {{0}};
    if (!p->ticks || p->ticks > SG_TICKS) return UNBUILT;
    memset(in, 0, p->ticks * sizeof *in), memset(held, 0, p->ticks * sizeof *held), memset(first, 0xff, sizeof first);
    for (unsigned g = 0, base = 0; g < p->grids; base += p->gw[g] * p->gh[g], g++)
        for (unsigned k = 0; k < p->gw[g] * p->gh[g]; k++) {
            north[base + k] = (uint16_t)(k + p->gw[g] < p->gw[g] * p->gh[g] ? base + k + p->gw[g] : SG_SITES);
            east[base + k] = (uint16_t)(k % p->gw[g] + 1 < p->gw[g] ? base + k + 1 : SG_SITES);
        }
    for (unsigned k = 0; k < p->nd; k++) {
        if (p->dt[k] >= p->ticks || p->dp[k] >= p->n || bit(&held[p->dt[k]], p->dp[k])) return UNBUILT;
        flip(&held[p->dt[k]], p->dp[k]), flip(&in[p->dt[k]], p->dp[k]);
    }
    for (unsigned k = 0; k < p->nl; k++) {
        const link *l = &p->l[k];
        if (l->tick >= l->later || l->later >= p->ticks || l->site >= p->n || l->dest >= p->n || bit(&held[l->later], l->dest)) return UNBUILT;
        flip(&held[l->later], l->dest), then[k] = first[l->tick], first[l->tick] = (uint16_t)k;
    }
    for (unsigned t = 0; t < p->ticks; t++) {
        sg_plane here, next = {{0}};
        for (unsigned k = 0; k < SG_WORDS; k++) { if (in[t].w[k] & cur.w[k]) return REFUSED; here.w[k] = in[t].w[k] | cur.w[k]; }
        for (unsigned k = 0; k < SG_WORDS; k++)
            for (uint64_t u = here.w[k]; u; u &= u - 1) {
                const unsigned s = 64 * k + (unsigned)__builtin_ctzll(u), to = bit(&st, s) ? east[s] : north[s];
                if (to != SG_SITES && !bit(&next, to)) flip(&next, to);
            }
        for (unsigned k = first[t]; k != 0xffff; k = then[k]) if (bit(&here, p->l[k].site)) flip(&in[p->l[k].later], p->l[k].dest);
        for (unsigned k = 0; k < SG_WORDS; k++) st.w[k] ^= here.w[k];
        trace[t].active = here, trace[t].bits = st, trace[t].pending = next, cur = next;
    }
    for (unsigned k = 0; k < SG_WORDS; k++) if (cur.w[k]) return PENDING;
    return REST;
}
/* The same program through the runtime. 1 if it says what the tool says: the same refusal, or the same active sites and switches on
 * every tick. */
static sg_runtime *RT[2];
static const char *RTNAME[2];
static unsigned NRT;
static int open_runtimes(void) {
#ifdef __aarch64__
    if (sg_open(&RT[NRT], SG_NEON) != SG_OK) return 1;
    RTNAME[NRT++] = "neon";
#endif
    if (sg_open(&RT[NRT], SG_SCALAR) != SG_OK) return 1;
    RTNAME[NRT++] = "scalar";
    return 0;
}
static int by_runtime(sg_runtime *rt, const program *p, const sg_plane *start, int kind, const sg_step *want) {
    static sg_step trace[SG_TICKS];
    sg_program *prog = sg_program_new(p->ticks);
    sg_error rc = prog ? SG_OK : SG_LIMIT;
    int same = 1;
    for (unsigned k = 0; !rc && k < p->grids; k++) rc = sg_grid(prog, p->gw[k], p->gh[k]);
    for (unsigned k = 0; !rc && k < p->nd; k++) rc = sg_drive(prog, p->dt[k], p->dp[k]);
    for (unsigned k = 0; !rc && k < p->nl; k++) rc = sg_wire(prog, p->l[k].tick, p->l[k].site, p->l[k].later, p->l[k].dest);
    if (rc) { if (prog) sg_program_free(prog); return kind == UNBUILT && rc == SG_COLLISION; }
    rc = sg_execute(rt, prog, start, trace, SG_TICKS, NULL);
    sg_program_free(prog);
    if (rc) return (rc == SG_COLLISION && kind == REFUSED) || (rc == SG_PENDING && kind == PENDING);
    for (unsigned t = 0; t < p->ticks; t++) same &= !memcmp(&trace[t].active, &want[t].active, sizeof trace[t].active) && !memcmp(&trace[t].bits, &want[t].bits, sizeof trace[t].bits);
    return kind == REST && same;
}
static void hex(const sg_plane *p) {
    int k = SG_WORDS - 1;
    while (k > 0 && !p->w[k]) k--;
    printf("%llx", (unsigned long long)p->w[k]);
    while (k-- > 0) printf("%016llx", (unsigned long long)p->w[k]);
}
/* A program in words for fewest.py: what the tool says it does, the final switches, and the pulses at every site. */
static void in_words(const program *p, const sg_plane *start, int kind, const sg_step *trace) {
    static const char *const names[] = {"rest", "refused", "met", "unrest", "unbuilt", "pending"};
    printf("prog %u", p->grids);
    for (unsigned k = 0; k < p->grids; k++) printf(" %u %u", p->gw[k], p->gh[k]);
    printf(" %u ", p->ticks), hex(start), printf(" %s ", names[kind]);
    if (kind == REST) hex(&trace[p->ticks - 1].bits); else printf("0");
    printf(" D");
    for (unsigned k = 0; k < p->nd; k++) printf(" %u:%u", p->dt[k], p->dp[k]);
    printf(" L");
    for (unsigned k = 0; k < p->nl; k++) printf(" %u:%u:%u:%u", p->l[k].tick, p->l[k].site, p->l[k].later, p->l[k].dest);
    printf(" A");
    for (unsigned s = 0; kind == REST && s < p->n; s++) { unsigned n = 0; for (unsigned t = 0; t < p->ticks; t++) n += (unsigned)bit(&trace[t].active, s); printf(" %u", n); }
    printf("\n");
}
/* One program from one state: by the tool, through every runtime open, and in words if asked. Returns what the tool says. */
typedef struct { unsigned long programs, agree[2], ticks, links, kinds[6]; int dump; } seen;
static sg_step TRACE[SG_TICKS];
static int show(const program *p, const sg_plane *start, seen *c) {
    const int kind = play(p, *start, TRACE);
    c->programs++, c->kinds[kind]++, c->ticks += p->ticks, c->links += p->nl;
    for (unsigned b = 0; b < NRT; b++) c->agree[b] += (unsigned long)by_runtime(RT[b], p, start, kind, TRACE);
    if (c->dump) in_words(p, start, kind, TRACE);
    return kind;
}
static void seen_words(const seen *c) {
    printf("programs %lu ticks %lu links %lu rest %lu refused %lu pending %lu unbuilt %lu", c->programs, c->ticks, c->links, c->kinds[REST], c->kinds[REFUSED], c->kinds[PENDING],
           c->kinds[UNBUILT]);
    for (unsigned b = 0; b < NRT; b++) printf(" %s-agrees %lu", RTNAME[b], c->agree[b]);
    printf("\n");
}

/* Design lines: design TAG N W H entry E start HEX carry north|east SITE wires K S>D/DELAY ... */
typedef struct { char tag[24]; unsigned long N; net g; uint64_t start; unsigned site, dir; } design;
static void design_words(const char *tag, unsigned long N, const net *g, uint64_t start, unsigned site, unsigned dir) {
    printf("design %s %lu %u %u entry %u start %llx carry %s %u wires %u", tag, N, g->w, g->h, g->entry, (unsigned long long)start, dir ? "east" : "north", site, g->nw);
    for (unsigned k = 0; k < g->nw; k++) printf(" %u>%u/%u", g->wr[k].src, g->wr[k].dest, g->wr[k].d);
    printf("\n");
}
static int read_design(const char *line, design *d) {
    unsigned w, h, nw;
    unsigned long long start;
    char dir[8];
    int at = 0, step = 0;
    if (sscanf(line, "design %23s %lu %u %u entry %u start %llx carry %7s %u wires %u%n", d->tag, &d->N, &w, &h, &d->g.entry, &start, dir, &d->site, &nw, &at) != 9) return 1;
    const unsigned entry = d->g.entry;
    if (shape(&d->g, w, h) || nw > MAXW || d->N < 2) return 1;
    d->g.entry = entry, d->g.nw = nw, d->start = start, d->dir = !strcmp(dir, "east");
    for (unsigned k = 0; k < nw; k++, at += step) if (sscanf(line + at, " %u>%u/%u%n", &d->g.wr[k].src, &d->g.wr[k].dest, &d->g.wr[k].d, &step) != 3) return 1;
    return 0;
}

/* table: reads the lines of solve. For each N the fewest wires with a confirmed design, the smallest grid that has it, and the same
 * for columns alone; then for the numbers up to CUT and those above, the counts, the factor rule's wires against the fewest, and the
 * two lower bounds: no wire only for a power of two, one wire in a column only for 2^v (2^T - 1). */
static unsigned any_wires(unsigned long N) {
    unsigned z = 0;
    while (!(N & 1)) N >>= 1;
    if (N == 1) return 0;
    for (; N > 1; N >>= 1) z += !(N & 1);
    return 1 + z;
}
static int rule(unsigned long N, net *g);
static int of_one_wire_form(unsigned long N) {
    while (!(N & 1)) N >>= 1;
    return N > 1 && !(N & (N + 1));
}
static int table(unsigned long top, unsigned long cut) {
    static struct { unsigned k, w, h, kc, hc, low[MAXK + 1]; unsigned long open; char how[200]; } best[TOP + 1];
    static char line[512], how[200], state[24];
    unsigned long by[MAXK + 2] = {0}, col[MAXK + 2] = {0}, jobs = 0, designs = 0, passing = 0, open = 0, sum[3] = {0}, ran[2] = {0}, held[2] = {0}, turns = 0, same = 0, why[4] = {0};
    if (top > TOP) return 1;
    for (unsigned long N = 0; N <= top; N++) { best[N].k = best[N].kc = MAXK + 1; for (unsigned k = 0; k <= MAXK; k++) best[N].low[k] = MAXS + 1; }
    while (fgets(line, sizeof line, stdin)) {
        unsigned w, h, k;
        unsigned long N, pass, tried, d, n, p, r, c, t, s, y[4];
        how[0] = 0;
        if (sscanf(line, "solved %u %u wires %u to %*u designs %lu numbers-by-arithmetic %lu designs-passing %lu run %lu numbers-confirmed %lu timed-turns %lu same-as-with-no-clock %lu not-confirmed: never-rests %lu another-turn-from-all-0 %lu no-exit-with-one-pulse %lu no-delays-up-to-%*u %lu",
                   &w, &h, &k, &d, &n, &p, &r, &c, &t, &s, &y[0], &y[1], &y[2], &y[3]) == 14) {
            jobs++, designs += d, passing += p, ran[w > 1] += r, held[w > 1] += c, turns += t, same += s;
            for (unsigned q = 0; q < 4; q++) why[q] += y[q];
            continue;
        }
        if (sscanf(line, "need %u %u wires %u N %lu designs-by-arithmetic %lu run %lu %23s %199[^\n]", &w, &h, &k, &N, &pass, &tried, state, how) < 7 || N > top || k > MAXK) continue;
        if (strcmp(state, "confirmed")) { best[N].open++, open++; continue; }
        if (w * h < best[N].low[k]) best[N].low[k] = w * h;
        if (k < best[N].k || (k == best[N].k && (w * h < best[N].w * best[N].h || (w * h == best[N].w * best[N].h && w < best[N].w)))) best[N].k = k, best[N].w = w, best[N].h = h, strcpy(best[N].how, how);
        if (w == 1 && (k < best[N].kc || (k == best[N].kc && h < best[N].hc))) best[N].kc = k, best[N].hc = h;
    }
    for (unsigned long N = 2; N <= top; N++) {
        design d;
        static char text[512];
        unsigned at = 0;
        int step = 0;
        by[best[N].k]++, col[best[N].kc]++;
        if (best[N].k > MAXK) { printf("fewest N %lu none-found any-wire-rule %u\n", N, any_wires(N)); continue; }
        sum[0] += best[N].k, sum[1] += best[N].kc > MAXK ? 0 : best[N].kc, sum[2] += any_wires(N);
        printf("fewest N %lu wires %u grid %u by %u sites %u", N, best[N].k, best[N].w, best[N].h, best[N].w * best[N].h);
        if (best[N].kc > MAXK) printf(" in-a-column none-found"); else printf(" in-a-column wires %u sites %u", best[N].kc, best[N].hc);
        printf(" any-wire-rule %u smallest-grid-by-wires", any_wires(N));
        for (unsigned k = 0; k <= MAXK; k++) if (best[N].low[k] <= MAXS) printf(" %u:%u", k, best[N].low[k]);
        printf(" designs-passing-but-not-confirmed %lu | %s\n", best[N].open, best[N].how);
        /* the design line: need lines say "entry E S>D/d ... start X carry DIR-exit-of-site S" */
        if (shape(&d.g, best[N].w, best[N].h) || sscanf(best[N].how, "entry %u%n", &d.g.entry, &step) != 1) return 1;
        for (at = (unsigned)step; sscanf(best[N].how + at, " %u>%u/%u%n", &d.g.wr[d.g.nw].src, &d.g.wr[d.g.nw].dest, &d.g.wr[d.g.nw].d, &step) == 3; at += (unsigned)step) d.g.nw++;
        unsigned long long start;
        char dir[8];
        if (sscanf(best[N].how + at, " start %llx carry %5[a-z]-exit-of-site %u", &start, dir, &d.site) != 3) return 1;
        snprintf(text, sizeof text, "table"), design_words(text, N, &d.g, start, d.site, !strcmp(dir, "east"));
    }
    printf("summary table to %lu jobs %lu designs %lu designs-passing-the-arithmetic %lu run-in-columns %lu confirmed %lu run-in-rectangles %lu confirmed %lu turns-by-the-clock %lu "
           "same-as-with-no-clock %lu not-confirmed: never-rests %lu another-turn-from-all-0 %lu no-exit-with-one-pulse %lu no-delays %lu numbers-with-none-confirmed-in-a-shape %lu "
           "numbers-by-fewest-wires", top, jobs, designs, passing, ran[0], held[0], ran[1], held[1], turns, same, why[0], why[1], why[2], why[3], open);
    for (unsigned k = 0; k <= MAXK + 1; k++) if (by[k]) { if (k > MAXK) printf(" none-found:%lu", by[k]); else printf(" %u:%lu", k, by[k]); }
    printf(" in-columns-alone");
    for (unsigned k = 0; k <= MAXK + 1; k++) if (col[k]) { if (k > MAXK) printf(" none-found:%lu", col[k]); else printf(" %u:%lu", k, col[k]); }
    printf(" wires-in-all fewest %lu in-columns %lu any-wire-rule %lu\n", sum[0], sum[1], sum[2]);
    for (unsigned long lo = 2, hi = cut < top ? cut : top; lo <= top; lo = hi + 1, hi = top) {
        unsigned long all[4] = {0}, over[2][MAXW + 1] = {{0}}, none = 0, bare_odd = 0, form = 0, form_one = 0, one_other = 0, one_rect = 0;
        memset(by, 0, sizeof by), memset(col, 0, sizeof col);
        for (unsigned long N = lo; N <= hi; N++) {
            net g;
            if (rule(N, &g)) return 1;
            if (best[N].k > MAXK || best[N].kc > MAXK) { none++; continue; }
            by[best[N].k]++, col[best[N].kc]++;
            all[0] += best[N].k, all[1] += best[N].kc, all[2] += any_wires(N), all[3] += g.nw;
            over[0][g.nw - best[N].k]++, over[1][g.nw - best[N].kc]++;
            bare_odd += best[N].k == 0 && (N & (N - 1)), form += (unsigned long)of_one_wire_form(N), form_one += of_one_wire_form(N) && best[N].kc == 1;
            one_other += best[N].kc == 1 && !of_one_wire_form(N), one_rect += best[N].k == 1 && best[N].kc > 1;
        }
        printf("summary range %lu to %lu without-a-design-or-a-column-design %lu numbers-by-fewest-wires", lo, hi, none);
        for (unsigned k = 0; k <= MAXK; k++) if (by[k]) printf(" %u:%lu", k, by[k]);
        printf(" in-columns-alone");
        for (unsigned k = 0; k <= MAXK; k++) if (col[k]) printf(" %u:%lu", k, col[k]);
        printf(" wires-in-all fewest %lu in-columns %lu any-wire-rule %lu factor-rule %lu factor-rule-wires-over-the-fewest", all[0], all[1], all[2], all[3]);
        for (unsigned k = 0; k <= MAXW; k++) if (over[0][k]) printf(" %u:%lu", k, over[0][k]);
        printf(" over-the-fewest-in-columns");
        for (unsigned k = 0; k <= MAXW; k++) if (over[1][k]) printf(" %u:%lu", k, over[1][k]);
        printf(" no-wire-and-not-a-power-of-two %lu of-the-one-wire-form %lu with-one-wire-in-a-column %lu one-wire-in-a-column-and-not-of-the-form %lu one-wire-in-a-rectangle-only %lu\n", bare_odd, form,
               form_one, one_other, one_rect);
    }
    return 0;
}

/* The factor rule. N = 2^v M with M odd. M is written as a product of odd numbers so that the sum over the factors of one plus the
 * number of 0 digits is least. The largest factor is the bottom stage, in the form of the any-wire rule of native_modulus.md with its
 * entry raised; each other factor is a stage of its own above, wired from its top site down; bare sites on top do the doubling. */
static unsigned digits(unsigned long x) { unsigned t = 0; while (x >> t) t++; return t; }
static unsigned split(unsigned long m, unsigned long *fac, unsigned *nf) {
    unsigned best = any_wires(m);
    fac[0] = m, *nf = 1;
    for (unsigned long d = 3; d * d <= m; d += 2) {
        unsigned long a[12], b[12];
        unsigned na, nb;
        if (m % d) continue;
        const unsigned c = split(d, a, &na) + split(m / d, b, &nb);
        if (c >= best) continue;
        best = c, *nf = na + nb, memcpy(fac, a, na * sizeof *a), memcpy(fac + na, b, nb * sizeof *b);
    }
    return best;
}
static int rule(unsigned long N, net *g) {
    unsigned long fac[24], M = N;
    unsigned v = 0, nf, e, base;
    if (N < 2) return 1;
    while (!(M & 1)) M >>= 1, v++;
    if (M == 1) return shape(g, 1, v);
    split(M, fac, &nf);
    for (unsigned i = 0; i < nf; i++) for (unsigned j = i + 1; j < nf; j++) if (fac[j] > fac[i]) { const unsigned long x = fac[i]; fac[i] = fac[j], fac[j] = x; }
    if (digits(fac[0]) + v < nf) fac[0] = M, nf = 1;
    const unsigned T = digits(fac[0]), r = nf - 1;
    for (e = r + 1 > v ? r + 1 - v : 1; e < T && !(fac[0] >> e & 1); e++) {}
    net tall;
    unsigned h = T + 1 + v + e - 1 - r, nw = 0;
    for (unsigned i = 1; i < nf; i++) h += digits(fac[i]) + 1;
    if (shape(&tall, 1, h)) return 1;
    tall.entry = e, tall.wr[nw++] = (wire){T, 0, 1};
    for (unsigned j = 1; j < T; j++) if (!(fac[0] >> j & 1)) tall.wr[nw++] = (wire){0, j, j == 1 ? 2 : 1};
    base = T + 1;
    for (unsigned i = 1; i < nf; base += digits(fac[i]) + 1, i++) {
        const unsigned B = digits(fac[i]);
        const unsigned long gap = (1ul << B) - fac[i];
        for (unsigned a = 0; a < B; a++) if (gap >> a & 1) { if (nw == MAXW) return 1; tall.wr[nw++] = (wire){base + B, base + a, 1}; }
    }
    tall.nw = nw, *g = tall;
    return 0;
}
static int rule_mode(unsigned long lo, unsigned long hi) {
    for (unsigned long N = lo; N <= hi; N++) {
        net g;
        if (rule(N, &g)) return 1;
        design_words("rule", N, &g, 0, g.n - 1, 0);
    }
    return 0;
}

/* run: each design for N pulses from its start, by the clock and with no clock. */
static int run_mode(void) {
    static char line[1024];
    static uint64_t seenst[TOP + 1];
    unsigned long count = 0, good = 0, same_all = 0, wires = 0, any = 0, fewer = 0, equal = 0, more = 0, by[MAXW + 1] = {0}, ticks_all = 0, most_sites = 0, first = 0;
    design d;
    char tag[24] = "";
    while (fgets(line, sizeof line, stdin)) {
        if (read_design(line, &d)) continue;
        unsigned long back = 0, carries = 0, on = 0, bad[4] = {0}, longest = 0, ticks = 0, same = 1;
        uint64_t st = d.start, free_st = d.start;
        tally ty, loose;
        episode ep;
        memset(&ty, 0, sizeof ty), memset(&loose, 0, sizeof loose);
        if (d.N <= TOP) for (unsigned long i = 0; i < d.N; i++) same &= settle(&d.g, &free_st, d.g.entry, &loose) == REST, seenst[i] = free_st;
        for (unsigned long i = 1; i <= d.N; i++) {
            const unsigned long before = ty.out[d.site][d.dir];
            const int kind = pulse(&d.g, &st, d.g.entry, &ty, &ep);
            if (kind) { bad[kind]++; break; }
            if (ty.out[d.site][d.dir] != before) carries += ty.out[d.site][d.dir] - before, on = i;
            if (st == d.start && !back) back = i;
            if (d.N <= TOP) same &= st == seenst[i - 1];
            if (ep.ticks > longest) longest = ep.ticks;
            ticks += ep.ticks;
        }
        same &= d.N <= TOP && !memcmp(&ty, &loose, sizeof ty);
        const int ok = back == d.N && carries == 1 && !bad[REFUSED] && !bad[MET] && !bad[UNREST];
        const unsigned a = any_wires(d.N);
        printf("ran %s N %lu grid %u by %u wires %u back-at %lu carries %lu on-pulse %lu refused %lu met %lu unrest %lu same-as-with-no-clock %s longest %lu ticks %lu any-wire-rule %u %s\n", d.tag,
               d.N, d.g.w, d.g.h, d.g.nw, back, carries, on, bad[REFUSED], bad[MET], bad[UNREST], same ? "yes" : "NO", longest, ticks, a, ok ? "works" : "FAILS");
        count++, good += (unsigned long)ok, same_all += same, wires += d.g.nw, any += a, fewer += d.g.nw < a, equal += d.g.nw == a, more += d.g.nw > a, by[d.g.nw]++, ticks_all += ticks;
        first += on == 1;
        if (d.g.n > most_sites) most_sites = d.g.n;
        snprintf(tag, sizeof tag, "%s", d.tag);
    }
    printf("summary run %s designs %lu work %lu same-as-with-no-clock %lu carry-on-the-first-pulse %lu wires-in-all %lu any-wire-rule-wires-in-all %lu fewer-wires-than-it %lu the-same %lu more %lu "
           "most-sites %lu ticks %lu designs-by-wires", tag, count, good, same_all, first, wires, any, fewer, equal, more, most_sites, ticks_all);
    for (unsigned k = 0; k <= MAXW; k++) if (by[k]) printf(" %u:%lu", k, by[k]);
    printf("\n");
    return 0;
}

/* The run of a design cut into programs the runtime can hold: each starts and ends at rest, and a standing wire is one link for
 * every tick. fn is given each program and its starting switches. */
static unsigned long walk(const design *d, void (*fn)(const program *, const sg_plane *, void *), void *ctx) {
    static program p;
    const unsigned limit = d->g.nw && SG_WIRES / d->g.nw < SG_TICKS ? SG_WIRES / d->g.nw : SG_TICKS;
    unsigned long chunks = 0;
    uint64_t st = d->start, start = d->start;
    episode ep;
    memset(&p, 0, sizeof p);
    if (more_grid(&p, d->g.w, d->g.h)) return 0;
    for (unsigned long i = 0; i <= d->N; i++) {
        const uint64_t before = st;
        if (i < d->N && (pulse(&d->g, &st, d->g.entry, NULL, &ep) || ep.ticks > limit)) return 0;
        if (i == d->N || p.ticks + ep.ticks > limit) {
            const sg_plane first = {{start}};
            for (unsigned k = 0; k < d->g.nw; k++) for (unsigned t = 0; t + d->g.wr[k].d < p.ticks; t++) join(&p, t, d->g.wr[k].src, t + d->g.wr[k].d, d->g.wr[k].dest);
            fn(&p, &first, ctx), chunks++, p.ticks = p.nd = p.nl = 0, start = before;
        }
        if (i < d->N) drive(&p, p.ticks, d->g.entry), p.ticks += ep.ticks;
    }
    return chunks;
}
static void to_runtime(const program *p, const sg_plane *start, void *ctx) { show(p, start, ctx); }
static int witness_mode(void) {
    static char line[1024];
    seen c = {0};
    design d;
    unsigned long count = 0, whole = 0;
    char tag[24] = "";
    if (open_runtimes()) return 1;
    while (fgets(line, sizeof line, stdin)) {
        if (read_design(line, &d)) continue;
        const unsigned long before = c.programs, rested = c.kinds[REST], a0 = c.agree[0], a1 = c.agree[NRT - 1], chunks = walk(&d, to_runtime, &c);
        count++, whole += chunks && c.programs - before == chunks && c.kinds[REST] - rested == chunks && c.agree[0] - a0 == chunks && c.agree[NRT - 1] - a1 == chunks;
        snprintf(tag, sizeof tag, "%s", d.tag);
    }
    printf("witness %s designs %lu agreeing-throughout %lu ", tag, count, whole), seen_words(&c);
    return 0;
}
typedef struct { unsigned long at, want; } pick;
static void one_in_words(const program *p, const sg_plane *start, void *ctx) {
    pick *c = ctx;
    if (c->at++ == c->want) in_words(p, start, play(p, *start, TRACE), TRACE);
}
static void count_only(const program *p, const sg_plane *start, void *ctx) { (void)p, (void)start, (void)ctx; }
static uint64_t rng = 0x9E3779B97F4A7C15ull ^ 20261223u;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }
static int dump_mode(unsigned long K) {
    static char line[1024];
    design *all = NULL;
    unsigned long n = 0, room = 0;
    for (design d; fgets(line, sizeof line, stdin);) {
        if (read_design(line, &d)) continue;
        if (n == room && !(all = realloc(all, (room = room ? 2 * room : 256) * sizeof *all))) return 1;
        all[n++] = d;
    }
    for (unsigned long k = 0; n && k < K; k++) {
        const design *d = &all[draw() % n];
        const unsigned long chunks = walk(d, count_only, NULL);
        pick c = {0, chunks ? draw() % chunks : 0};
        if (chunks) walk(d, one_in_words, &c);
    }
    free(all);
    return 0;
}

/* ---- A line of sites and its reset. The line is a column of n sites; the far end is the top site, which nothing can read. A state
 * with the far end dropped is the switches of the other n - 1 sites. ---- */
enum { LINE = 7, SPAN = 17, MAXLW = 6, MAXSEQ = 256 };
typedef struct { unsigned port, len, nw; wire w[MAXLW]; } phase;
/* Phases as one program: each is one pulse and the ticks given it; its wires are links for every tick of the phase whose delivery
 * still falls inside it. */
static int phases_program(program *p, unsigned n, const phase *ph, unsigned count) {
    unsigned at = 0;
    memset(p, 0, sizeof *p);
    if (more_grid(p, 1, n)) return 1;
    for (unsigned k = 0; k < count; at += ph[k++].len) {
        if (drive(p, at, ph[k].port)) return 1;
        for (unsigned i = 0; i < ph[k].nw; i++)
            for (unsigned t = 0; t + ph[k].w[i].d < ph[k].len; t++) if (join(p, at + t, ph[k].w[i].src, at + t + ph[k].w[i].d, ph[k].w[i].dest)) return 1;
    }
    p->ticks = at;
    return at > SG_TICKS;
}
/* Delays and lengths for a sequence of phases, so that from every state of the line every pulse rests by the clock with nothing refused
 * and ends as it does with no clock: the delays given, or with search each wire's delay from 1 to 3, the first choice that does. 0 if
 * some phase has none. */
static int time_phases(unsigned n, phase *ph, unsigned count, int search) {
    static uint64_t at[1u << SPAN];
    net g;
    if (n > SPAN || shape(&g, 1, n)) return 0;
    for (uint64_t st = 0; st < 1ull << n; st++) at[st] = st;
    for (unsigned k = 0; k < count; k++) {
        g.nw = ph[k].nw;
        for (unsigned i = 0; i < g.nw; i++) { g.wr[i] = ph[k].w[i]; if (search) g.wr[i].d = 1; }
        for (;;) {
            int ok = 1;
            unsigned i = 0;
            ph[k].len = 1;
            for (uint64_t st = 0; ok && st < 1ull << n; st++) {
                uint64_t a = at[st], b = at[st];
                episode ep;
                ok = !pulse(&g, &a, ph[k].port, NULL, &ep) && !settle(&g, &b, ph[k].port, NULL) && a == b;
                if (ok && ep.ticks > ph[k].len) ph[k].len = ep.ticks;
            }
            if (ok) break;
            if (!search) return 0;
            while (i < g.nw && g.wr[i].d == 3) g.wr[i++].d = 1;
            if (i == g.nw) return 0;
            g.wr[i].d++;
        }
        for (unsigned i = 0; i < g.nw; i++) ph[k].w[i] = g.wr[i];
        for (uint64_t st = 0; st < 1ull << n; st++) settle(&g, &at[st], ph[k].port, NULL);
    }
    return 1;
}
/* A sequence of phases from every state, by the tool's program lines and through the runtime: how many states end with every site
 * but the far end as in the first. */
static unsigned long reset_count(unsigned n, const phase *ph, unsigned count, seen *c) {
    static program p;
    unsigned long same = 0;
    uint64_t want = 0;
    if (phases_program(&p, n, ph, count)) return 0;
    for (uint64_t st = 0; st < 1ull << n; st++) {
        const sg_plane start = {{st}};
        if (show(&p, &start, c) != REST) continue;
        const uint64_t low = TRACE[p.ticks - 1].bits.w[0] & ((1ull << (n - 1)) - 1);
        if (!st) want = low;
        same += low == want;
    }
    return same;
}
static void phase_words(const phase *ph, unsigned count) {
    for (unsigned k = 0; k < count; k++) {
        printf(" [port %u", ph[k].port);
        for (unsigned i = 0; i < ph[k].nw; i++) printf(" %u>%u/%u", ph[k].w[i].src, ph[k].w[i].dest, ph[k].w[i].d);
        printf("]");
    }
}

/* Wires standing at once bring every pulse to rest from every state exactly when their equations have a solution for every input that
 * is nowhere negative: when every leading minor of the wires' own matrix is positive. */
static int sound_wires(const net *g) {
    big m[MAXK][MAXK];
    for (unsigned a = 0; a < g->nw; a++) for (unsigned b = 0; b < g->nw; b++) m[a][b] = (a == b ? (big)1 << SCALE : 0) - rate[g->wr[a].src][g->wr[b].dest];
    for (unsigned k = 1; k <= g->nw; k++) if (det(m, k) <= 0) return 0;
    return 1;
}
/* stand: every K wires standing at once. With wires standing every two pulses still give the same state in either order, so the
 * fewest states any sequence leaves is what is left by one pulse into every port, over and over. */
typedef struct { uint64_t w[2]; } states;
typedef struct {
    unsigned n, k;
    unsigned long sets, tame, sound, corner, agree, resets, fewest_left, fewest_pulses, capped, timed, untimed;
    phase best[MAXSEQ];
    seen run;
    unsigned long ran, ran_ok;
} standing;
static int has(const states *s, unsigned i) { return (int)(s->w[i / 64] >> i % 64 & 1); }
static unsigned size(const states *s) { return (unsigned)(__builtin_popcountll(s->w[0]) + __builtin_popcountll(s->w[1])); }
static states image(const states *s, const uint8_t *map, unsigned count) {
    states to = {{0, 0}};
    for (unsigned i = 0; i < count; i++) if (has(s, i)) to.w[map[i] / 64] |= 1ull << map[i] % 64;
    return to;
}
static void stand_one(net *g, void *ctx) {
    enum { NODES = 1 << 14 };
    static states node[NODES];
    static uint16_t parent[NODES];
    static uint8_t via[NODES], map[LINE][1u << LINE];
    standing *c = ctx;
    const unsigned n = g->n, count = 1u << n;
    states all = {{0, 0}}, left;
    const int sound = sound_wires(g);
    int tame = 1;
    c->sets++;
    for (unsigned p = 0; tame && p < n; p++)
        for (unsigned st = 0; tame && st < count; st++) { uint64_t to = st; tame = !settle(g, &to, p, NULL), map[p][st] = (uint8_t)to; }
    c->sound += sound == tame;
    if (!tame) return;
    c->tame++;
    for (unsigned p = 0; p < n; p++) for (unsigned st = 0; st < count / 2; st++) c->corner += (map[p][st + count / 2] ^ map[p][st]) != count / 2;
    for (unsigned st = 0; st < count; st++) all.w[st / 64] |= 1ull << st % 64;
    for (left = all;;) {
        states to = left;
        for (unsigned p = 0; p < n; p++) to = image(&to, map[p], count);
        if (size(&to) == size(&left)) break;
        left = to;
    }
    /* the arithmetic: the states left are 2^n times the determinant of the wires' equations */
    big m[MAXK][MAXK];
    for (unsigned a = 0; a < g->nw; a++) for (unsigned b = 0; b < g->nw; b++) m[a][b] = (a == b ? (big)1 << SCALE : 0) - rate[g->wr[a].src][g->wr[b].dest];
    c->agree += det(m, g->nw) << n == (big)size(&left) << SCALE * g->nw;
    if (size(&left) / 2 < c->fewest_left) c->fewest_left = size(&left) / 2;
    if (size(&left) != 2) return;
    c->resets++;
    if (getenv("FEWEST_LIST")) { printf("resets %u:", n); for (unsigned j = 0; j < g->nw; j++) printf(" %u>%u", g->wr[j].src, g->wr[j].dest); printf("\n"); }
    /* fewest pulses, breadth first over the sets of states left */
    unsigned nodes = 1, found = NODES;
    node[0] = all;
    for (unsigned at = 0; at < nodes && found == NODES; at++)
        for (unsigned p = 0; p < n && found == NODES; p++) {
            const states to = image(&node[at], map[p], count);
            unsigned q = 0;
            while (q < nodes && memcmp(&node[q], &to, sizeof to)) q++;
            if (q < nodes) continue;
            if (nodes == NODES) { c->capped++; return; }
            node[nodes] = to, parent[nodes] = (uint16_t)at, via[nodes] = (uint8_t)p;
            if (size(&to) == 2) found = nodes;
            nodes++;
        }
    if (found == NODES) return;
    phase seq[MAXSEQ];
    unsigned len = 0;
    for (unsigned q = found; q; q = parent[q]) len++;
    if (len > MAXSEQ || len > c->fewest_pulses) return;
    for (unsigned q = found, i = len; q; q = parent[q]) {
        seq[--i].port = via[q], seq[i].nw = g->nw;
        for (unsigned j = 0; j < g->nw; j++) seq[i].w[j] = g->wr[j];
    }
    if (len == c->fewest_pulses && c->timed) return;
    if (len < c->fewest_pulses) c->fewest_pulses = len, c->timed = c->untimed = 0;
    if (!time_phases(n, seq, len, 1)) { c->untimed++; return; }
    c->timed = 1, memcpy(c->best, seq, len * sizeof *seq);
}
/* A longer column, by the arithmetic alone: which sets of wires bring every pulse to rest, and how many states each leaves. */
typedef struct { unsigned long sets, sound, resets; big least; unsigned n; wire first[MAXLW]; } far;
static void far_one(net *g, void *ctx) {
    far *c = ctx;
    big m[MAXK][MAXK];
    c->sets++;
    if (!sound_wires(g)) return;
    for (unsigned a = 0; a < g->nw; a++) for (unsigned b = 0; b < g->nw; b++) m[a][b] = (a == b ? (big)1 << SCALE : 0) - rate[g->wr[a].src][g->wr[b].dest];
    const big d = det(m, g->nw);
    c->sound++;
    if (!c->least || d < c->least) c->least = d;
    if (d << g->n != (big)2 << SCALE * g->nw) return;
    if (!c->resets++) memcpy(c->first, g->wr, g->nw * sizeof *g->wr);
}
static int stand_far(unsigned n, unsigned k) {
    static far c;
    net g;
    if (n > 16 || k > MAXLW || k >= n || shape(&g, 1, n) || (k + 1) * (n - 1) + 8 > 126) return 1;
    rates(&g), g.nw = k, g.entry = NONE;
    each(&g, 0, 0, far_one, &c);
    /* states left with the far end dropped: 2^(n-1) times the least determinant, which is c.least over 2^(SCALE k) */
    const big left = (c.least << (n - 1)) >> SCALE * k;
    printf("standing column %u wires %u by-arithmetic-alone sets %lu at-rest-from-every-state-and-port %lu fewest-states-left %lu of %lu sets-that-reset %lu", n, k, c.sets, c.sound,
           (unsigned long)left, 1ul << (n - 1), c.resets);
    if (c.resets) {
        /* the first such set, run with no clock: one pulse into every port, over and over, from every state */
        unsigned long rounds = 0, apart = 1;
        static uint64_t at[1u << 16];
        memcpy(g.wr, c.first, k * sizeof *g.wr);
        for (uint64_t st = 0; st < 1ull << n; st++) at[st] = st;
        while (apart && rounds < 1ul << n) {
            rounds++, apart = 0;
            for (unsigned p = 0; p < n; p++) for (uint64_t st = 0; st < 1ull << n; st++) if (settle(&g, &at[st], p, NULL)) return 1;
            for (uint64_t st = 0; st < 1ull << n; st++) apart |= (at[st] ^ at[0]) & ((1ull << (n - 1)) - 1);
        }
        printf(" first");
        for (unsigned j = 0; j < k; j++) printf(" %u>%u", g.wr[j].src, g.wr[j].dest);
        printf(" run-with-no-clock-from-every-state: %s after %lu pulses-into-every-port", apart ? "NOT-RESET" : "reset", rounds);
    }
    printf("\n");
    return 0;
}
static int stand(unsigned n, unsigned k) {
    static standing c;
    net g;
    if (n > LINE) return stand_far(n, k);
    if (n < 2 || k > MAXLW || k >= n || shape(&g, 1, n) || open_runtimes()) return 1;
    rates(&g), g.nw = k, g.entry = NONE, c.n = n, c.k = k, c.fewest_left = 1ul << n, c.fewest_pulses = MAXSEQ + 1;
    each(&g, 0, 0, stand_one, &c);
    printf("standing column %u wires %u sets %lu at-rest-from-every-state-and-port %lu arithmetic-says-the-same-of %lu far-end-matters %lu states-left-as-the-arithmetic-says %lu fewest-states-left %lu of %lu "
           "sets-that-reset %lu searches-cut-short %lu", n, k, c.sets, c.tame, c.sound, c.corner, c.agree, c.fewest_left, 1ul << (n - 1), c.resets, c.capped);
    if (c.resets && c.fewest_pulses <= MAXSEQ) {
        printf(" fewest-pulses %lu sets-with-that-many-and-no-delays-up-to-3 %lu", c.fewest_pulses, c.untimed);
        if (c.timed) {
            const unsigned long same = reset_count(n, c.best, (unsigned)c.fewest_pulses, &c.run);
            printf(" example"), phase_words(c.best, (unsigned)c.fewest_pulses), printf(" resets-from %lu of %lu states ", same, 1ul << n), seen_words(&c.run);
            return 0;
        }
    }
    printf("\n");
    return 0;
}

/* plan: wires that are put up and taken down between pulses. A choice of wires is one source or none for each destination; an
 * act is a choice and a port. Everything here is with no clock, so what it finds impossible is impossible at every delay; each
 * sequence it settles on is then given delays and run. */
enum { PLAN = 5, CHOICES = 3125, HALF = 16, NOWHERE = 255, SETS = 1 << HALF };
static struct { unsigned n, choices, sets; uint8_t size[CHOICES], act[CHOICES][PLAN][HALF]; unsigned long corner; } PL;
static void choice_wires(unsigned id, wire *w, unsigned *nw) {
    *nw = 0;
    for (unsigned d = 0; d < PL.n; d++, id /= PL.n) if (id % PL.n) w[(*nw)++] = (wire){id % PL.n - 1 < d ? id % PL.n - 1 : id % PL.n, d, 1};
}
static void plan_acts(unsigned n) {
    net g;
    shape(&g, 1, n), PL.n = n, PL.choices = 1, PL.sets = 1u << (1u << (n - 1));
    for (unsigned d = 0; d < n; d++) PL.choices *= n;
    for (unsigned id = 0; id < PL.choices; id++) {
        choice_wires(id, g.wr, &g.nw), PL.size[id] = (uint8_t)g.nw;
        for (unsigned p = 0; p < n; p++)
            for (unsigned q = 0; q < 1u << (n - 1); q++) {
                uint64_t a = q, b = q | 1u << (n - 1);
                const int ra = settle(&g, &a, p, NULL), rb = settle(&g, &b, p, NULL);
                PL.corner += ra != rb || (!ra && (a ^ b) != 1u << (n - 1));
                PL.act[id][p][q] = ra ? NOWHERE : (uint8_t)(a & ((1u << (n - 1)) - 1));
            }
    }
}
static unsigned after(unsigned set, unsigned id, unsigned p) {
    unsigned to = 0;
    for (unsigned u = set; u; u &= u - 1) { const uint8_t q = PL.act[id][p][__builtin_ctz(u)]; if (q == NOWHERE) return 0; to |= 1u << q; }
    return to;
}
/* The fewest pulses that bring every state to one, using only the choices given. The acts are left in seq. */
static unsigned fewest_pulses(const uint16_t *ids, unsigned count, uint16_t *seq) {
    static uint32_t queue[SETS], parent[SETS];
    static uint16_t via[SETS], depth[SETS];
    static uint8_t seen_set[SETS];
    unsigned head = 0, tail = 0, found = 0;
    memset(seen_set, 0, PL.sets);
    queue[tail++] = PL.sets - 1, seen_set[PL.sets - 1] = 1, depth[PL.sets - 1] = 0;
    while (head < tail && !found) {
        const unsigned set = queue[head++];
        for (unsigned k = 0; k < count && !found; k++)
            for (unsigned p = 0; p < PL.n && !found; p++) {
                const unsigned to = after(set, ids[k], p);
                if (!to || seen_set[to]) continue;
                seen_set[to] = 1, parent[to] = set, via[to] = (uint16_t)(ids[k] * PL.n + p), depth[to] = (uint16_t)(depth[set] + 1), queue[tail++] = to;
                if (!(to & (to - 1))) found = to;
            }
    }
    if (!found) return 0;
    const unsigned len = depth[found];
    for (unsigned set = found, i = len; i; set = parent[set]) if (i <= MAXSEQ) seq[--i] = via[set]; else i--;
    return len;
}
/* The fewest wires put up, over every sequence that brings every state to one; taking a wire down is free. only: the choices allowed. */
static unsigned fewest_put_up(const uint8_t *allowed) {
    static uint8_t *done;
    static uint32_t *now, *next;
    const size_t room = (size_t)PL.sets * PL.choices;
    unsigned long n_now = 0, n_next = 0;
    if (!done && (!(done = malloc(room / 8 + 1)) || !(now = malloc(room * sizeof *now)) || !(next = malloc(room * sizeof *next)))) return NOWHERE;
    memset(done, 0, room / 8 + 1);
    now[n_now++] = (uint32_t)((PL.sets - 1) * PL.choices);
    for (unsigned cost = 0; n_now; cost++) {
        while (n_now) {
            const uint32_t at = now[--n_now];
            const unsigned set = at / PL.choices, id = at % PL.choices;
            if (done[at / 8] >> at % 8 & 1) continue;
            done[at / 8] |= (uint8_t)(1u << at % 8);
            if (!(set & (set - 1))) return cost;
            for (unsigned p = 0; p < PL.n; p++) {
                const unsigned to = after(set, id, p);
                if (to && !(done[(to * PL.choices + id) / 8] >> (to * PL.choices + id) % 8 & 1)) now[n_now++] = to * PL.choices + id;
            }
            for (unsigned d = 0, unit = 1; d < PL.n; d++, unit *= PL.n) {
                const unsigned digit = id / unit % PL.n, bare = id - digit * unit;
                if (digit) { if (!(done[(set * PL.choices + bare) / 8] >> (set * PL.choices + bare) % 8 & 1)) now[n_now++] = set * PL.choices + bare; continue; }
                for (unsigned c = 1; c < PL.n; c++) if (allowed[id + c * unit] && !(done[(set * PL.choices + id + c * unit) / 8] >> (set * PL.choices + id + c * unit) % 8 & 1)) next[n_next++] = set * PL.choices + id + c * unit;
            }
        }
        uint32_t *swap = now;
        now = next, next = swap, n_now = n_next, n_next = 0;
    }
    return NOWHERE;
}
static void plan_show(unsigned n, const uint16_t *seq, unsigned len, seen *c) {
    phase ph[MAXSEQ];
    if (len > MAXSEQ) { printf(" too-long-to-run\n"); return; }
    for (unsigned i = 0; i < len; i++) ph[i].port = seq[i] % n, choice_wires(seq[i] / n, ph[i].w, &ph[i].nw);
    if (!time_phases(n, ph, len, 1)) { printf(" no-delays-up-to-3\n"); return; }
    const unsigned long before = c->programs, same = reset_count(n, ph, len, c);
    printf(" resets-from %lu of %u states programs-run %lu example", same, 1u << n, c->programs - before), phase_words(ph, len), printf("\n");
}
static int plan(unsigned n) {
    static uint16_t ids[CHOICES], seq[MAXSEQ], best_seq[MAXSEQ];
    static uint8_t allowed[CHOICES];
    seen c = {0};
    if (n < 2 || n > PLAN || open_runtimes()) return 1;
    plan_acts(n);
    printf("plan column %u choices-of-wires %u acts %u far-end-matters %lu\n", n, PL.choices, PL.choices * n, PL.corner);
    /* at most S wires standing at once, any wires */
    for (unsigned s = 0; s < n; s++) {
        unsigned count = 0;
        for (unsigned id = 0; id < PL.choices; id++) if (PL.size[id] <= s) ids[count++] = (uint16_t)id;
        const unsigned len = fewest_pulses(ids, count, seq);
        printf("plan column %u at-most-at-once %u fewest-pulses ", n, s);
        if (!len) { printf("none: no sequence brings every state to one\n"); continue; }
        printf("%u", len), plan_show(n, seq, len, &c);
    }
    /* D places for a wire, fixed beforehand: any of them standing for each pulse, or at most one */
    const unsigned places = n * (n - 1);
    for (unsigned dn = 1; dn < n; dn++)
        for (unsigned one = 0; one < 2; one++) {
            unsigned best = 0, sets_tried = 0, sets_reset = 0;
            for (unsigned long mask = 0; mask < 1ul << places; mask++) {
                unsigned count = 0;
                if ((unsigned)__builtin_popcountl(mask) != dn) continue;
                for (unsigned id = 0; id < PL.choices; id++) {
                    unsigned ok = !one || PL.size[id] <= 1, rest = id;
                    for (unsigned d = 0; ok && d < n; d++, rest /= n) if (rest % n) ok = mask >> (d * (n - 1) + rest % n - 1) & 1;
                    if (ok) ids[count++] = (uint16_t)id;
                }
                const unsigned len = fewest_pulses(ids, count, seq);
                sets_tried++, sets_reset += len > 0;
                if (len && (!best || len < best)) best = len, memcpy(best_seq, seq, sizeof seq);
            }
            printf("plan column %u places-for-a-wire %u %s sets-of-places %u that-reset %u fewest-pulses ", n, dn, one ? "one-standing-at-a-time" : "any-standing-at-once", sets_tried, sets_reset);
            if (!best) { printf("none\n"); continue; }
            printf("%u", best), plan_show(n, best_seq, best, &c);
        }
    /* wires put up */
    memset(allowed, 1, sizeof allowed);
    const unsigned any = fewest_put_up(allowed);
    for (unsigned id = 0; id < PL.choices; id++) allowed[id] = PL.size[id] <= 1;
    const unsigned moved = fewest_put_up(allowed);
    unsigned lifted = NOWHERE;
    for (unsigned id = 0; id < PL.choices; id++) {
        if (PL.size[id] != 1) continue;
        memset(allowed, 0, sizeof allowed), allowed[id] = 1;
        const unsigned u = fewest_put_up(allowed);
        if (u < lifted) lifted = u;
    }
    printf("plan column %u fewest-wires-put-up any-wires %u one-standing-at-a-time %u one-place-only %u\n", n, any, moved, lifted);
    printf("plan column %u witness ", n), seen_words(&c);
    return 0;
}

/* links: the reset written as a program with one link for each site but the far end. For site j: a pulse into port j on tick 2j and
 * one link, from site j + 1 on tick 2j + 1 to port j on tick 2j + 2. Lines here may be as long as the runtime allows. */
static sg_plane line_start(unsigned n, unsigned long k, int every) {
    sg_plane p = {{every ? k : 0}};
    for (unsigned s = 0; !every && s < n; s++) if (draw() & 1) flip(&p, s);
    return p;
}
static int low_sites_hold(const sg_plane *got, const sg_plane *want, unsigned n) {
    for (unsigned s = 0; s + 1 < n; s++) if (bit(got, s) != bit(want, s)) return 0;
    return 1;
}
static int reset_links(program *p, unsigned n, unsigned first, unsigned gap) {
    for (unsigned j = 0; j + 1 < n; j++) if (drive(p, first + gap * j, j) || join(p, first + gap * j + 1, j + 1, first + gap * j + 2, j)) return 1;
    return 0;
}
/* Bare pulses that take the reset line to a chosen state. The line reads as a number that a pulse into port j adds 2^j to, a site
 * holding 0 being a 1 digit; so one pulse for each 1 digit of what must be added, the highest port first, one tick apart. Returns the
 * tick after the last. */
static unsigned choose_state(program *p, unsigned n, const sg_plane *want, unsigned at) {
    sg_plane add = {{0}};
    unsigned carry = 1;
    for (unsigned s = 0; s + 1 < n; s++) { const unsigned digit = (unsigned)!bit(want, s) + carry; if (digit & 1) flip(&add, s); carry = digit >> 1; }
    for (unsigned s = n - 1; s-- > 0;) if (bit(&add, s)) drive(p, at++, s);
    return at;
}
static int links(unsigned n, const char *mode, unsigned long cases) {
    static program p;
    seen c = {0};
    const sg_plane zero = {{0}};
    const char *dump = getenv("FEWEST_DUMP");
    const int every = !dump && n <= 12, chosen = !strcmp(mode, "chosen"), late = !strcmp(mode, "late"), beside = late || !strcmp(mode, "carry") || !strcmp(mode, "standing");
    const unsigned long starts = dump ? strtoul(dump, NULL, 10) : every ? 1ul << n : cases;
    unsigned long done = 0, good = 0;
    unsigned carry_tick = 0;
    uint64_t turn[5] = {0};
    net counter;
    memset(&p, 0, sizeof p);
    if (n < 2 || more_grid(&p, 1, n) || (!dump && open_runtimes())) return 1;
    c.dump = dump != NULL;
    if (!strcmp(mode, "reset") || chosen) { if (reset_links(&p, n, 0, 2)) return 1; p.ticks = 2 * n - 1; }
    else if (!strcmp(mode, "close")) { if (reset_links(&p, n, 0, 1)) return 1; p.ticks = 2 * n; }
    else if (!strcmp(mode, "sequencer")) {
        /* one pulse into a grid of one site, and a link from that site to each port of the line */
        if (more_grid(&p, 1, 1) || drive(&p, 0, n)) return 1;
        for (unsigned j = 0; j + 1 < n; j++) if (join(&p, 0, n, 1 + 2 * j, j) || join(&p, 2 + 2 * j, j + 1, 3 + 2 * j, j)) return 1;
        p.ticks = 2 * n;
    } else if (beside) {
        /* a counter to 5 by the factor rule beside the line, one pulse past its start; five pulses into its entry; the top site of the
         * counter is active when it carries, on the fifth, and links from it on that tick put the reset's pulses into the line */
        uint64_t st = 0;
        unsigned at = 0;
        episode ep;
        if (rule(5, &counter) || more_grid(&p, 1, counter.h) || n + counter.n > 64) return 1;
        for (unsigned i = 0; i < 5; i++) pulse(&counter, &st, counter.entry, NULL, NULL), turn[i] = st;
        st = turn[0];
        for (unsigned i = 0; i < 5; i++, at += ep.ticks) {
            if (drive(&p, at, n + counter.entry) || pulse(&counter, &st, counter.entry, NULL, &ep)) return 1;
            for (unsigned k = 0; k < counter.nw; k++)
                for (unsigned t = 0; t + counter.wr[k].d < ep.ticks; t++) if (join(&p, at + t, n + counter.wr[k].src, at + t + counter.wr[k].d, n + counter.wr[k].dest)) return 1;
            for (unsigned t = 0; i == 4 && t < ep.ticks && !carry_tick; t++) if (ep.active[t] >> (counter.n - 1) & 1) carry_tick = at + t;
        }
        p.ticks = carry_tick + 2 * n + 1 > at ? carry_tick + 2 * n + 1 : at;
        for (unsigned j = 0; j + 1 < n; j++)
            if (strcmp(mode, "standing")) { if (join(&p, carry_tick, n + counter.n - 1, carry_tick + 1 + 2 * j, j) || join(&p, carry_tick + 2 + 2 * j, j + 1, carry_tick + 3 + 2 * j, j)) return 1; }
            /* standing: the tick is not chosen when the program is written, so both links are written for every tick */
            else for (unsigned t = 0; t + 2 * j + 1 < p.ticks; t++) if (join(&p, t, n + counter.n - 1, t + 1 + 2 * j, j) || join(&p, t, j + 1, t + 1, j)) return 1;
    } else return 1;
    if (p.ticks > SG_TICKS) return 1;
    for (unsigned from = late ? 1 : 0; from < (late ? 5u : 1u); from++)
        for (unsigned long k = 0; k < starts; k++) {
            sg_plane start = line_start(n, k, every), want = zero;
            if (beside) start.w[0] |= turn[from] << n;
            if (chosen) {
                want = line_start(n, 0, 0), p.nd = n - 1, p.ticks = choose_state(&p, n, &want, 2 * n - 1) + n;
                if (p.ticks > SG_TICKS) return 1;
            }
            done++;
            if (show(&p, &start, &c) == REST) good += (unsigned long)low_sites_hold(&TRACE[p.ticks - 1].bits, &want, n);
        }
    if (dump) return 0;
    printf("links column %u %s: ticks %u pulses-driven %u links %u starts %lu %s %lu ", n, mode, p.ticks, p.nd, p.nl, done, chosen ? "reach-the-chosen-state" : "every-site-but-the-far-end-at-0", good);
    if (beside) printf("counter-sites %u carry-on-tick %u ", counter.n, carry_tick);
    seen_words(&c);
    return 0;
}
/* fan: n - 1 wires standing at once, one from the far end to the first site and one from the first site to each site between, and one
 * pulse into the first port. With no clock from every state; by the clock where the pulse rests inside the runtime's ticks. */
static int fan(unsigned n) {
    net g;
    unsigned long reset = 0, timed = 0, timed_reset = 0, longest = 0;
    if (n < 2 || n > 16 || shape(&g, 1, n)) return 1;
    g.wr[g.nw++] = (wire){n - 1, 0, n > 3 ? n - 3 : 1};
    for (unsigned j = 1; j + 1 < n; j++) g.wr[g.nw++] = (wire){0, j, j == 1 ? 2 : 1};
    for (uint64_t st = 0; st < 1ull << n; st++) {
        uint64_t a = st, b = st;
        episode ep;
        reset += !settle(&g, &a, 0, NULL) && !(a & ((1ull << (n - 1)) - 1));
        if (pulse(&g, &b, 0, NULL, &ep)) continue;
        timed++, timed_reset += b == a;
        if (ep.ticks > longest) longest = ep.ticks;
    }
    printf("fan column %u wires %u states %llu reset-with-no-clock %lu rest-by-the-clock-within-%u-ticks %lu of-them-the-same %lu longest %lu", n, g.nw, 1ull << n, reset, (unsigned)MAXEP, timed,
           timed_reset, longest);
    if (timed == 1ull << n && g.nw * longest <= SG_WIRES && !open_runtimes()) {
        /* short enough for the runtime: the one pulse as a program, from every state */
        phase ph = {0, (unsigned)longest, g.nw, {{0, 0, 0}}};
        seen c = {0};
        memcpy(ph.w, g.wr, g.nw * sizeof *g.wr);
        const unsigned long same = reset_count(n, &ph, 1, &c);
        printf(" as-a-program resets-from %lu ", same), seen_words(&c);
    } else printf(" too-long-for-the-runtime\n");
    return 0;
}

/* ladder: k wires standing at once on a column of 2^(k-1) + 1 sites: one from the far end to site 0, and one from site 2^i - 1 to
 * site 2^(i+1) - 1 for each i from 0 to k - 2, with delay 2^(i+1). MODE first: one pulse into port 0; each: one pulse into every port, lowest first. From
 * every state, or from C drawn. A run of more than 2^26 pulses is cut short and counted. */
static int ladder(unsigned k, const char *mode, unsigned long cases) {
    static phase ph[MAXS];
    const unsigned n = (1u << (k - 1)) + 1, each_port = !strcmp(mode, "each"), count = each_port ? n : 1;
    const int every = n <= SPAN && !cases;
    const unsigned long starts = every ? 1ul << n : cases;
    unsigned long same = 0, rested = 0;
    uint64_t first = 0;
    net g;
    big m[MAXK][MAXK];
    if (k < 1 || k > MAXLW || shape(&g, 1, n) || (strcmp(mode, "first") && !each_port)) return 1;
    g.wr[g.nw++] = (wire){n - 1, 0, 1};
    for (unsigned i = 0; i + 1 < k; i++) g.wr[g.nw++] = (wire){(1u << i) - 1, (2u << i) - 1, 2u << i};
    rates(&g);
    for (unsigned a = 0; a < k; a++) for (unsigned b = 0; b < k; b++) m[a][b] = (a == b ? (big)1 << SCALE : 0) - rate[g.wr[a].src][g.wr[b].dest];
    const int by_arithmetic = sound_wires(&g) && (SCALE * k < 120 ? det(m, k) << (n - 1) == (big)1 << SCALE * k : 0);
    LIMIT = 1ul << 26, BACKSTOP = 0;
    for (unsigned long i = 0; i < starts; i++) {
        uint64_t st = every ? i : draw() & ((1ull << n) - 1);
        int rest = 1;
        for (unsigned p = 0; p < count; p++) rest &= !settle(&g, &st, p, NULL);
        st &= (1ull << (n - 1)) - 1;
        if (!i) first = st;
        rested += (unsigned long)rest, same += rest && st == first;
    }
    printf("ladder wires %u column %u %s: pulses %u the-arithmetic-says-it-resets %s starts %lu%s with-no-clock: at-rest %lu cut-short %lu every-site-but-the-far-end-ends-the-same %lu ends-as %llx", k, n, mode,
           count, SCALE * k < 120 ? by_arithmetic ? "yes" : "no" : "too-long-for-it", starts, every ? "-every" : "-drawn", rested, BACKSTOP, same, (unsigned long long)first);
    LIMIT = CAP;
    for (unsigned p = 0; p < count; p++) ph[p].port = p, ph[p].nw = k, memcpy(ph[p].w, g.wr, k * sizeof *g.wr);
    if (every && time_phases(n, ph, count, 0) && !open_runtimes()) {
        static program p;
        seen c = {0};
        printf(" by-the-clock-with-delays"), phase_words(ph, 1);
        if (phases_program(&p, n, ph, count)) printf(" too-long-for-the-runtime: ticks %u links %u\n", p.ticks, p.nl);
        else { const unsigned long good = reset_count(n, ph, count, &c); printf(" as-a-program resets-from %lu ", good), seen_words(&c); }
    } else printf(" by-the-clock %s\n", every ? "from-some-state-refused-or-not-at-rest-in-640-ticks" : "not-run");
    return 0;
}

int main(int argc, char **argv) {
    const unsigned long a = argc > 2 ? strtoul(argv[2], NULL, 10) : 0, b = argc > 3 ? strtoul(argv[3], NULL, 10) : 0, c = argc > 4 ? strtoul(argv[4], NULL, 10) : 0,
                        d = argc > 5 ? strtoul(argv[5], NULL, 10) : 0;
    if ((argc == 6 || argc == 7) && !strcmp(argv[1], "solve")) return solve((unsigned)a, (unsigned)b, (unsigned)c, d, argc == 7 ? (int)strtoul(argv[6], NULL, 10) : -1);
    if (argc == 6 && !strcmp(argv[1], "brute")) return brute((unsigned)a, (unsigned)b, (unsigned)c, d);
    if (argc == 4 && !strcmp(argv[1], "table") && b >= 2) return table(a, b);
    if (argc == 4 && !strcmp(argv[1], "rule") && a >= 2 && a <= b) return rule_mode(a, b);
    if (argc == 2 && !strcmp(argv[1], "run")) return run_mode();
    if (argc == 2 && !strcmp(argv[1], "witness")) return witness_mode();
    if (argc == 3 && !strcmp(argv[1], "dump") && a) return dump_mode(a);
    if (argc == 4 && !strcmp(argv[1], "stand")) return stand((unsigned)a, (unsigned)b);
    if (argc == 3 && !strcmp(argv[1], "plan")) return plan((unsigned)a);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "links")) return links((unsigned)a, argv[3], c);
    if (argc == 3 && !strcmp(argv[1], "fan")) return fan((unsigned)a);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "ladder")) return ladder((unsigned)a, argv[3], c);
    fprintf(stderr, "usage: fewest brute W H K TOP | solve W H K TOP [E] | table TOP CUT | rule LO HI | run | witness | dump K | stand N K | plan N | links N MODE [C] | fan N | ladder K MODE [C]\n");
    return 2;
}
