/* For journal/native_anyshare.md: a p in q divider for every q, and a distributor for any list of shares. The divider is an
 * Two rules write one. RULE is "column": the any-wire counter of journal/native_modulus.md with exits named largest first; or "even": an
 * accumulator, a column that adds p for every pulse and takes q away each time it runs off the top, so that it runs off the top on
 * exactly p of every q pulses. Its own few lines apply the rule of the grid and the wires; the runtime and a Python simulator check them.
 *
 *   anyshare exits QLO QHI            EXPLORATION: the any-wire counter for each q: what each exit sends of every q pulses, which p in
 *                                     q some set of exits gives, and which some set of sites being active gives
 *   anyshare split W H K Q S1 S2 ...  EXPLORATION: every grid of that shape with exactly K wires, every entry port: whether separate
 *                                     sets of exits give S1, S2, ... of every Q pulses
 *   anyshare design RULE P Q          the rule's divider for P in Q, in words, and what it measures from every state
 *   anyshare test RULE QLO QHI [NP]   every q in the range and every p (or NP drawn p): clean, works, warm-up, evenness, cost
 *   anyshare distribute Q S1 S2 ...   the distributor rule for shares S1, S2, ... of every Q, and what it measures
 *   anyshare lists QLO QHI R N        N drawn lists of R shares summing to a drawn q: each run from 2 drawn states
 *   anyshare cost RULE TLO THI        the most sites, wires, links and ticks over every p in q with 2^(T-1) < q <= 2^T
 *   anyshare witness RULE QLO QHI N [NP]  the dividers through the runtime from N drawn states; ANYSHARE_BACKEND=scalar for scalar
 *   anyshare witness-lists QLO QHI R N  the drawn lists through the runtime
 *   anyshare witness-one RULE P Q N   N pulses of one divider through the runtime from a drawn state, windows not counted
 *   anyshare dump RULE QLO QHI N      N drawn pulses for a drawn p of each q, in words, for anyshare.py
 *   anyshare dump-lists QLO QHI R N   one drawn pulse for each drawn list, in words, for anyshare.py
 *
 * A program holds several grids. Sites are numbered through the grids in the order they are made, in each from the south-west, east
 * along each row. Every site has a north exit if it is in the top row of its grid and an east exit if it is in the east column. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXS = 64, MAXG = 16, MAXW = 96, RING = 128, CAP = 4096, NONE = 255, REST = 0, STUCK = 1, REFUSED = 2, MAXOUT = 8, NORTH = 0, EAST = 1, ACTIVE = 2, COLUMN = 0, EVEN = 1 };
typedef unsigned long long big;
typedef struct { uint8_t src, dst, del; } wire;
typedef struct { unsigned n, grids, gw[MAXG], gh[MAXG], entry, nw; uint8_t north[MAXS], east[MAXS]; uint64_t sources; wire w[MAXW]; } net;
typedef struct { int kind, met; uint64_t state; unsigned ticks; uint8_t act[MAXS], out[2][MAXS]; } end;
typedef struct { uint8_t kind, site; } channel;
/* What a net does to every state: the state after one pulse, what each channel counted, and how far each state is from one that is
 * never left for good. */
typedef struct { uint32_t n, *map, *height; uint8_t *sig, *recur; unsigned nch, ticks, clean, deepest; big all_ticks; } machine;

static unsigned add_grid(net *g, unsigned w, unsigned h) {
    const unsigned base = g->n;
    g->gw[g->grids] = w, g->gh[g->grids++] = h;
    for (unsigned y = 0; y < h; y++)
        for (unsigned x = 0; x < w; x++, g->n++) g->north[g->n] = (uint8_t)(y + 1 < h ? g->n + w : NONE), g->east[g->n] = (uint8_t)(x + 1 < w ? g->n + 1 : NONE);
    return base;
}
static void add_wire(net *g, unsigned src, unsigned dst, unsigned del) {
    g->w[g->nw++] = (wire){(uint8_t)src, (uint8_t)dst, (uint8_t)del}, g->sources |= 1ull << src;
}

/* THE RULE OF THE GRID AND THE WIRES. One pulse into the entry port, tick by tick, until every grid rests. A site holding 0 sends its
 * pulse north and one holding 1 sends it east; the site flips. A wire puts a pulse at its destination del ticks after its source is
 * active. REFUSED if a pulse is put on a site one is arriving at, or two wires put one on the same port on one tick; met if two
 * arrive at one site on one tick. */
static end pulse(const net *g, uint64_t st) {
    end r = {0};
    uint64_t pend = 0, ring[RING] = {0};
    unsigned due = 0, t = 0;
    for (;; t++) {
        const uint64_t put = ring[t % RING], in = put | (t ? 0 : 1ull << g->entry), here = pend | in;
        uint64_t next = 0;
        ring[t % RING] = 0, due -= (unsigned)__builtin_popcountll(put);
        if (!here && !due) break;
        if (t == CAP) { r.kind = STUCK; break; }
        if (in & pend) { r.kind = REFUSED; break; }
        for (uint64_t u = here; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctzll(u), way = st >> s & 1, to = way ? g->east[s] : g->north[s];
            r.act[s]++;
            if (to == NONE) r.out[way][s]++;
            else { if (next >> to & 1) r.met = 1; next |= 1ull << to; }
        }
        if (here & g->sources)
            for (unsigned k = 0; k < g->nw; k++)
                if (here >> g->w[k].src & 1) {
                    uint64_t *slot = &ring[(t + g->w[k].del) % RING];
                    if (*slot >> g->w[k].dst & 1) { r.kind = REFUSED; return r; }
                    *slot |= 1ull << g->w[k].dst, due++;
                }
        st ^= here, pend = next;
    }
    r.ticks = t, r.state = st;
    return r;
}

static void drop(machine *m) { free(m->map), free(m->height), free(m->sig), free(m->recur); }
/* clean is 0 if from any state a pulse is refused, two arrive together or there is no rest. */
static int build(const net *g, const channel *ch, unsigned nch, machine *m) {
    m->n = 1u << g->n, m->nch = nch, m->ticks = 0, m->clean = 1, m->deepest = 0, m->all_ticks = 0;
    m->map = malloc(m->n * sizeof *m->map), m->height = calloc(m->n, sizeof *m->height);
    m->sig = malloc((size_t)m->n * nch), m->recur = malloc(m->n);
    uint32_t *deg = calloc(m->n, sizeof *deg), *stack = malloc(m->n * sizeof *stack), top = 0;
    if (!m->map || !m->height || !m->sig || !m->recur || !deg || !stack) exit(1);
    for (uint32_t st = 0; st < m->n && m->clean; st++) {
        const end r = pulse(g, st);
        if (r.kind != REST || r.met) m->clean = 0;
        m->map[st] = (uint32_t)r.state, m->all_ticks += r.ticks;
        for (unsigned c = 0; c < nch; c++) m->sig[(size_t)st * nch + c] = ch[c].kind == ACTIVE ? r.act[ch[c].site] : r.out[ch[c].kind][ch[c].site];
        if (r.ticks > m->ticks) m->ticks = r.ticks;
    }
    if (m->clean) {
        memset(m->recur, 1, m->n);
        for (uint32_t st = 0; st < m->n; st++) deg[m->map[st]]++;
        for (uint32_t st = 0; st < m->n; st++) if (!deg[st]) stack[top++] = st;
        while (top) {
            const uint32_t x = stack[--top], y = m->map[x];
            m->recur[x] = 0;
            if (m->height[x] + 1 > m->deepest) m->deepest = m->height[x] + 1;
            if (m->height[x] + 1 > m->height[y]) m->height[y] = m->height[x] + 1;
            if (!--deg[y]) stack[top++] = y;
        }
    }
    free(deg), free(stack);
    return !m->clean;
}
/* v[st] = what the channels of the set count on the pulse from st. */
static uint8_t *named(const machine *m, uint64_t set) {
    uint8_t *v = calloc(m->n, 1);
    if (!v) exit(1);
    for (uint32_t st = 0; st < m->n; st++)
        for (uint64_t u = set; u; u &= u - 1) v[st] = (uint8_t)(v[st] + m->sig[(size_t)st * m->nch + (unsigned)__builtin_ctzll(u)]);
    return v;
}
/* Does every q consecutive pulses give the signal exactly p times? Returns the fewest warm-up pulses after which it does from every
 * state, or -1 if never. *disc is the largest |signals so far * q - pulses so far * p| over every state left after warm pulses and
 * every prefix of at most q pulses. */
static long measure(const machine *m, const uint8_t *v, unsigned long p, unsigned long q, unsigned long warm, unsigned long *disc) {
    long need = 0;
    *disc = 0;
    for (uint32_t st = 0; st < m->n; st++) {
        const int in = m->recur[st] || m->height[st] >= warm;
        unsigned long sum = 0;
        uint32_t at = st;
        for (unsigned long k = 1; k <= q; k++) {
            sum += v[at], at = m->map[at];
            const unsigned long a = sum * q, b = k * p, d = a > b ? a - b : b - a;
            if (in && d > *disc) *disc = d;
        }
        if (sum == p) continue;
        if (m->recur[st]) return -1;
        if ((long)m->height[st] + 1 > need) need = (long)m->height[st] + 1;
    }
    return need;
}
static big gcd(big a, big b) { while (b) { const big t = a % b; a = b, b = t; } return a; }

/* THE EVEN RULE. T is the least number with 2^T >= q, C = 2^T - q, K = the binary digits p and C share. One site I is the entry port.
 * A column of T + 1 sites is the accumulator: its site j counts for 2^j and its top site, site T, is reached once for each time the
 * count runs past 2^T. I puts a pulse in at every digit of p and site T at every digit of C. A port takes one wire only, so the digits
 * in K are fed from a hub: the top site g2 of a column of three, which I feeds directly and site T feeds through g1 below it; a wire
 * from g1 to g0 sends the pulse that sets g1 back. The delays keep every pulse put in at least T ticks from any still climbing. */
typedef struct { unsigned top, warm, span, links; } part;
static int add_divider(net *g, unsigned I, big p, big q, part *d) {
    unsigned T = 0;
    if (q < 2 || !p || p >= q) return 0;
    while (T < 60 && (1ull << T) < q) T++;
    const big C = (1ull << T) - q, K = p & C;
    const unsigned first = g->nw;
    if (T == 60 || g->n + T + 1 + (K ? 3 : 0) > MAXS || g->grids + 2 > MAXG || g->nw + T + 3 > MAXW) return 0;
    const unsigned acc = add_grid(g, 1, T + 1), top = acc + T, gad = K ? add_grid(g, 1, 3) : 0;
    if (K) add_wire(g, I, gad + 2, 1), add_wire(g, top, gad + 1, 2 * T - 2), add_wire(g, gad + 1, gad, 1);
    for (unsigned j = 0; j < T; j++) {
        if (K >> j & 1) add_wire(g, gad + 2, acc + j, 1);
        else if (p >> j & 1) add_wire(g, I, acc + j, 2);
        else if (C >> j & 1) add_wire(g, top, acc + j, T);
    }
    *d = (part){.top = top, .span = 4 * T + 6};
    /* Warm-up: without a hub, until the count is at least C. With one, until the count has run off the top once and come back. */
    d->warm = (unsigned)(K ? ((1ull << T) + p - 1) / p + (K + p - 1) / p : (C + p - 1) / p);
    for (unsigned k = first; k < g->nw; k++) d->links += d->span - g->w[k].del;
    return 1;
}
/* A divider: the net, the exits it has, the set of them that is the signal, the warm-up, and the length of one pulse's program. */
typedef struct { net g; channel ch[2 * MAXS + 1]; unsigned nch, warm, span, links; uint64_t set; big sent[MAXS + 1]; } plan;
/* THE COLUMN RULE. q = 2^v * M with M odd of T digits, e its lowest 1 digit from 1 up. The net is the any-wire counter: a column of
 * T + e + v sites, entry port e, a wire from site T to site 0, and one from site 0 to every 0 digit of M (the bare column of v sites,
 * entry 0, if M is 1). Of every q pulses site s is reached a(s) times and sends half of them east: a(s) = a(s - 1) / 2, and 2^(e+v)
 * more if s is 0 or a 0 digit of M below T, and q more if s is e. The top site sends as many north as east (sent[0] is north, sent[1 + s]
 * east from site s). The signal: take the exits
 * largest first, the north exit before an east exit of the same size and a higher site before a lower, and name each one that sends
 * no more than is still wanted. */
static int column_divider(big p, big q, plan *d) {
    unsigned v = 0, T = 0, e = 0;
    big M = q, a = 0, *size = d->sent, left = p;
    uint64_t seen = 0;
    while (!(M & 1)) M >>= 1, v++;
    while (M >> T) T++;
    while (M > 1 && !(M >> ++e & 1)) {}
    const unsigned h = M > 1 ? T + e + v : v;
    if (h > 60) return 0;
    add_grid(&d->g, 1, h), d->g.entry = e, d->nch = h + 1, d->span = 2 * h + 4, d->warm = M > 1 ? (unsigned)(((1ull << T) - M + (1ull << e) - 1) >> e) : 0;
    if (M > 1) add_wire(&d->g, T, 0, 1);
    for (unsigned j = 1; M > 1 && j < T; j++) if (!(M >> j & 1)) add_wire(&d->g, 0, j, j == 1 ? 2 : 1);
    for (unsigned s = 0; s < h; s++) {
        a = a / 2 + (M > 1 && (!s || (s < T && !(M >> s & 1))) ? 1ull << (e + v) : 0) + (s == e ? q : 0);
        size[1 + s] = a / 2, d->ch[1 + s] = (channel){EAST, (uint8_t)s};
    }
    size[0] = size[h], d->ch[0] = (channel){NORTH, (uint8_t)(h - 1)};
    for (unsigned n = 0; n <= h; n++) {
        unsigned best = h + 1;
        for (unsigned i = 0; i <= h; i++) {
            const unsigned k = i ? h + 1 - i : 0;
            if (!(seen >> k & 1) && (best > h || size[k] > size[best])) best = k;
        }
        seen |= 1ull << best;
        if (size[best] <= left) left -= size[best], d->set |= 1ull << best;
    }
    for (unsigned k = 0; k < d->g.nw; k++) d->links += d->span - d->g.w[k].del;
    return !left;
}
static int design(int rule, big p, big q, plan *d) {
    part a;
    memset(d, 0, sizeof *d);
    if (q < 2 || !p || p >= q) return 0;
    if (rule == COLUMN) return column_divider(p, q, d);
    d->g.entry = add_grid(&d->g, 1, 1);
    if (!add_divider(&d->g, d->g.entry, p, q, &a)) return 0;
    d->ch[0] = (channel){NORTH, (uint8_t)a.top}, d->ch[1] = (channel){EAST, (uint8_t)a.top}, d->nch = 2, d->set = 3, d->warm = a.warm, d->span = a.span, d->links = a.links;
    return 1;
}
static int rule_of(const char *word) { return !strcmp(word, "column") ? COLUMN : !strcmp(word, "even") ? EVEN : -1; }
static const char *rule_name(int rule) { return rule == COLUMN ? "column" : "even"; }
static void set_in_words(const plan *d) {
    for (uint64_t u = d->set; u; u &= u - 1) printf(" %c%u", d->ch[__builtin_ctzll(u)].kind == NORTH ? 'N' : 'E', d->ch[__builtin_ctzll(u)].site);
}
/* THE DISTRIBUTOR RULE: one entry site I and, for each share, the accumulator of that share in q, all fed from the same I. */
typedef struct { unsigned r, warm, span, links; part d[MAXOUT]; } spread;
static int distributor(big q, const big *share, unsigned r, net *g, spread *s) {
    big sum = 0;
    memset(g, 0, sizeof *g), memset(s, 0, sizeof *s);
    g->entry = add_grid(g, 1, 1), s->r = r;
    for (unsigned o = 0; o < r; o++) {
        if (!add_divider(g, g->entry, share[o], q, &s->d[o])) return 0;
        sum += share[o], s->links += s->d[o].links, s->span = s->d[o].span;
        if (s->d[o].warm > s->warm) s->warm = s->d[o].warm;
    }
    return sum == q;
}

static void net_in_words(const net *g) {
    printf("grids");
    for (unsigned k = 0; k < g->grids; k++) printf(" %ux%u", g->gw[k], g->gh[k]);
    printf(" sites %u port %u wires %u", g->n, g->entry, g->nw);
    for (unsigned k = 0; k < g->nw; k++) printf(" %u>%u+%u", g->w[k].src, g->w[k].dst, g->w[k].del);
}
static uint64_t rng;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }
static uint64_t any_state(const net *g) { return draw() & (g->n == 64 ? ~0ull : (1ull << g->n) - 1); }

/* The window sums of every channel from every recurrent state, with equal rows kept once. Returns the number of different rows. */
static unsigned rows_of(const machine *m, unsigned long q, uint16_t **out) {
    unsigned n = 0, cap = 64;
    uint16_t *rows = malloc(cap * m->nch * sizeof *rows), *row = malloc(m->nch * sizeof *row);
    if (!rows || !row) exit(1);
    for (uint32_t st = 0; st < m->n; st++) {
        uint32_t at = st;
        unsigned k = 0;
        if (!m->recur[st]) continue;
        memset(row, 0, m->nch * sizeof *row);
        for (unsigned long i = 0; i < q; i++, at = m->map[at])
            for (unsigned c = 0; c < m->nch; c++) row[c] = (uint16_t)(row[c] + m->sig[(size_t)at * m->nch + c]);
        while (k < n && memcmp(rows + (size_t)k * m->nch, row, m->nch * sizeof *row)) k++;
        if (k < n) continue;
        if (n == cap && !(rows = realloc(rows, (cap *= 2) * m->nch * sizeof *rows))) exit(1);
        memcpy(rows + (size_t)n++ * m->nch, row, m->nch * sizeof *row);
    }
    free(row), *out = rows;
    return n;
}
/* What a set of channels sends of every q pulses, the same from every recurrent state, or -1. */
static long value_of(const uint16_t *rows, unsigned nrows, unsigned nch, unsigned first, uint32_t sub) {
    long val = -1;
    for (unsigned k = 0; k < nrows; k++) {
        long sum = 0;
        for (uint32_t u = sub; u; u &= u - 1) sum += rows[(size_t)k * nch + first + (unsigned)__builtin_ctz(u)];
        if (k && sum != val) return -1;
        val = sum;
    }
    return val;
}
static void print_given(const char *what, const uint8_t *got, unsigned long q) {
    unsigned long n = 0;
    for (unsigned long p = 1; p < q; p++) n += got[p];
    printf(" %s-give %lu of %lu", what, n, q - 1);
    if (n && n < q - 1) { printf(":"); for (unsigned long p = 1; p < q; p++) if (got[p]) printf(" %lu", p); }
}
static int exits(unsigned long lo, unsigned long hi) {
    for (unsigned long q = lo; q <= hi; q++) {
        plan d;
        machine m;
        uint16_t *rows;
        design(COLUMN, 1, q, &d);
        const unsigned h = d.g.n, nch = 2 * h + 1;
        if (h > 20) { printf("exits q %lu column too tall for this mode\n", q); continue; }
        for (unsigned s = 0; s < h; s++) d.ch[1 + h + s] = (channel){ACTIVE, (uint8_t)s};
        if (build(&d.g, d.ch, nch, &m)) { printf("exits q %lu not clean\n", q), drop(&m); continue; }
        const unsigned nrows = rows_of(&m, q, &rows);
        uint8_t *by_exit = calloc(q + 1, 1), *by_site = calloc(q + 1, 1);
        uint32_t recurrent = 0;
        if (!by_exit || !by_site) return 1;
        for (uint32_t st = 0; st < m.n; st++) recurrent += m.recur[st];
        for (uint32_t sub = 1; sub < 1u << (h + 1); sub++) {
            const long val = value_of(rows, nrows, nch, 0, sub);
            if (val > 0 && (unsigned long)val < q) by_exit[val] = 1;
        }
        for (uint32_t sub = 1; sub < 1u << h; sub++) {
            const long val = value_of(rows, nrows, nch, h + 1, sub);
            if (val > 0 && (unsigned long)val < q) by_site[val] = 1;
        }
        int as_rule = nrows == 1;
        for (unsigned k = 0; k <= h; k++) as_rule &= rows[k] == d.sent[k];
        printf("exits q %lu ", q), net_in_words(&d.g), printf(" recurrent-states %u warm-up-at-most %u rule's-warm-up %u different-rows %u exits-send-what-the-rule-says %s", recurrent,
               m.deepest, d.warm, nrows, as_rule ? "yes" : "no");
        if (nrows == 1) {
            printf(" exits-send N:%u", rows[0]);
            for (unsigned s = 0; s < h; s++) printf(" E%u:%u", s, rows[1 + s]);
        }
        print_given("exits", by_exit, q), print_given("sites", by_site, q), printf("\n");
        free(rows), free(by_exit), free(by_site), drop(&m);
    }
    return 0;
}

/* Any way at all to give the shares from o on separate exit sets out of avail: value[] is what each exit set sends of every q, or -1. */
static int any_way(const long *value, uint32_t avail, const big *share, unsigned o, unsigned r, uint32_t *sets) {
    if (o == r) return 1;
    for (uint32_t sub = avail; sub; sub = (sub - 1) & avail)
        if (value[sub] == (long)share[o] && any_way(value, avail & ~sub, share, o + 1, r, sets)) { sets[o] = sub; return 1; }
    return 0;
}
typedef struct { net g; unsigned ports[MAXS], np, dels[3], nd, K, r, ne, shown; big q, share[MAXOUT], nets, clean, split; channel ch[MAXS]; } hunt;
static void try_net(hunt *c) {
    for (unsigned e = 0; e < c->np; e++) {
        machine m;
        uint16_t *rows;
        uint32_t sets[MAXOUT];
        int taken = 0;
        c->g.entry = c->ports[e];
        for (unsigned k = 0; k < c->g.nw; k++) taken |= c->g.w[k].dst == c->g.entry;
        if (taken) continue;
        c->nets++;
        if (build(&c->g, c->ch, c->ne, &m)) { drop(&m); continue; }
        c->clean++;
        const unsigned nrows = rows_of(&m, (unsigned long)c->q, &rows);
        long *value = malloc(sizeof *value << c->ne);
        if (!value) exit(1);
        for (uint32_t sub = 0; sub < 1u << c->ne; sub++) value[sub] = value_of(rows, nrows, c->ne, 0, sub);
        if (any_way(value, (1u << c->ne) - 1, c->share, 0, c->r, sets)) {
            c->split++;
            if (c->shown++ < 4) {
                printf("splits "), net_in_words(&c->g), printf(" warm-up-at-most %u longest-pulse-ticks %u", m.deepest, m.ticks);
                for (unsigned o = 0; o < c->r; o++) {
                    printf(" | %llu by", c->share[o]);
                    for (uint32_t u = sets[o]; u; u &= u - 1) printf(" %c%u", c->ch[__builtin_ctz(u)].kind == NORTH ? 'N' : 'E', c->ch[__builtin_ctz(u)].site);
                }
                printf("\n");
            }
        }
        free(value), free(rows), drop(&m);
    }
}
static void each_wire(hunt *c, unsigned k, unsigned from) {
    if (k == c->K) { try_net(c); return; }
    for (unsigned a = from; a < c->g.n * c->np * c->nd; a++) {
        const unsigned dst = c->ports[a / c->nd % c->np];
        int taken = 0;
        for (unsigned i = 0; i < k; i++) taken |= c->g.w[i].dst == dst;
        if (taken) continue;
        c->g.nw = k, c->g.w[k] = (wire){(uint8_t)(a / c->nd / c->np), (uint8_t)dst, (uint8_t)c->dels[a % c->nd]};
        c->g.sources = 0;
        for (unsigned i = 0; i <= k; i++) c->g.sources |= 1ull << c->g.w[i].src;
        c->g.nw = k + 1, each_wire(c, k + 1, a + 1);
    }
}
static int split(int argc, char **argv) {
    static hunt c;
    const unsigned w = (unsigned)atoi(argv[2]), h = (unsigned)atoi(argv[3]);
    big sum = 0;
    c.K = (unsigned)atoi(argv[4]), c.q = strtoull(argv[5], NULL, 10), c.r = (unsigned)argc - 6;
    if (!(w == 1 || w == 2 || w == 3 || w == 6) || !h || w * h > 16 || c.K > 3 || c.r > MAXOUT) return 2;
    for (unsigned o = 0; o < c.r; o++) sum += c.share[o] = strtoull(argv[6 + o], NULL, 10);
    if (sum > c.q) return 2;
    add_grid(&c.g, w, h);
    for (unsigned s = 0; s < c.g.n; s++) if (s % w == 0 || s / w == 0) c.ports[c.np++] = s;
    for (unsigned x = 0; x < w; x++) c.ch[c.ne++] = (channel){NORTH, (uint8_t)((h - 1) * w + x)};
    for (unsigned y = 0; y < h; y++) c.ch[c.ne++] = (channel){EAST, (uint8_t)(y * w + w - 1)};
    c.dels[c.nd++] = 1, c.dels[c.nd++] = 2;
    if (w + h > 2) c.dels[c.nd++] = w + h;
    each_wire(&c, 0, 0);
    printf("split %ux%u wires %u shares", w, h, c.K);
    for (unsigned o = 0; o < c.r; o++) printf(" %llu", c.share[o]);
    printf(" of %llu nets %llu clean %llu split %llu\n", c.q, c.nets, c.clean, c.split);
    return 0;
}

static int show(int rule, big p, big q) {
    plan d;
    machine m;
    unsigned long disc;
    if (!design(rule, p, q, &d)) { printf("design %s %llu in %llu: none\n", rule_name(rule), p, q); return 0; }
    printf("design %s %llu in %llu ", rule_name(rule), p, q), net_in_words(&d.g), printf(" signal: exits"), set_in_words(&d);
    printf("; warm-up %u program-ticks %u links %u\n", d.warm, d.span, d.links);
    if (d.g.n > 22) { printf("measured: too many sites to try every state\n"); return 0; }
    if (build(&d.g, d.ch, d.nch, &m)) printf("measured: not clean (a pulse refused, two arriving together, or no rest)\n");
    else {
        uint8_t *v = named(&m, d.set);
        const long need = measure(&m, v, (unsigned long)p, (unsigned long)q, d.warm, &disc);
        printf("measured: states %u clean yes longest-pulse-ticks %u warm-up-needed %ld works %s discrepancy %lu/%llu\n", m.n, m.ticks, need,
               need >= 0 && need <= (long)d.warm ? "yes" : "no", disc, q);
        free(v);
    }
    drop(&m);
    return 0;
}

/* The p of q that a run covers: every p, or np drawn ones. */
static big pick(big q, unsigned np, unsigned i) { return np ? 1 + draw() % (q - 1) : i + 1; }
static int test(int rule, big lo, big hi, unsigned np) {
    for (big q = lo; q <= hi; q++) {
        const unsigned count = np ? np : (unsigned)(q - 1);
        unsigned designs = 0, clean = 0, worked = 0, short_warm = 0, full_warm = 0, even = 0, sites = 0, wires = 0, links = 0, longest = 0, span = 0, most_warm = 0, most_need = 0;
        unsigned long worst = 0, worst_p = 0, states = 0;
        big ticks = 0;
        machine m;
        int have = 0;
        rng = 20261223u + q;
        for (unsigned i = 0; i < count; i++) {
            const big p = pick(q, np, i);
            plan d;
            unsigned long disc;
            if (!design(rule, p, q, &d)) continue;
            designs++, span = d.span;
            if (d.g.n > sites) sites = d.g.n;
            if (d.g.nw > wires) wires = d.g.nw;
            if (d.links > links) links = d.links;
            if (d.warm > most_warm) most_warm = d.warm;
            /* The column rule's net is the same for every p of one q; the even rule's is not. */
            if (rule == EVEN && have) drop(&m), have = 0;
            if (!have) build(&d.g, d.ch, d.nch, &m), have = 1;
            if (!m.clean) continue;
            uint8_t *v = named(&m, d.set);
            const long need = measure(&m, v, (unsigned long)p, (unsigned long)q, d.warm, &disc);
            clean++, worked += need >= 0 && need <= (long)d.warm, short_warm += need < 0 || need > (long)d.warm, full_warm += need == (long)d.warm;
            even += disc == q - gcd(p, q), states += m.n, ticks += m.all_ticks;
            if (need > (long)most_need) most_need = (unsigned)need;
            if (m.ticks > longest) longest = m.ticks;
            if (disc > worst) worst = disc, worst_p = (unsigned long)p;
            free(v);
        }
        if (have) drop(&m);
        printf("test %s q %llu fractions %u designs %u clean %u worked %u warm-up-too-short %u warm-up-needed-in-full %u largest-warm-up %u largest-needed %u "
               "discrepancy-is-q-less-gcd %u worst-discrepancy %lu/%llu = %.3f at-p %lu most-sites %u most-wires %u most-links %u program-ticks %u longest-pulse-ticks %u "
               "mean-pulse-ticks %.2f\n", rule_name(rule), q, count, designs, clean, worked, short_warm, full_warm, most_warm, most_need, even, worst, q, (double)worst / (double)q,
               worst_p, sites, wires, links, span, longest, states ? (double)ticks / (double)states : 0.0);
    }
    return 0;
}

/* A list of shares from a state: warm-up and then 3q pulses by the tool's own rule. */
typedef struct { unsigned clean, exact, one_each; unsigned long worst, pulses, with_none, with_one, with_more; } verdict;
static verdict run_list(const net *g, const spread *s, big q, const big *share, uint64_t st) {
    const unsigned long len = s->warm + 3 * (unsigned long)q;
    verdict v = {.clean = 1, .exact = 1};
    unsigned long (*cum)[MAXOUT] = malloc((len + 1) * sizeof *cum);
    if (!cum) exit(1);
    memset(cum[0], 0, sizeof cum[0]);
    for (unsigned long k = 0; k < len; k++) {
        const end r = pulse(g, st);
        unsigned signals = 0;
        if (r.kind != REST || r.met) v.clean = 0;
        for (unsigned o = 0; o < s->r; o++) cum[k + 1][o] = cum[k][o] + r.act[s->d[o].top], signals += r.act[s->d[o].top];
        if (k >= s->warm) v.pulses++, v.with_none += !signals, v.with_one += signals == 1, v.with_more += signals > 1;
        st = r.state;
    }
    for (unsigned o = 0; o < s->r; o++)
        for (unsigned long k = s->warm; k + q <= len; k++) {
            if (cum[k + q][o] - cum[k][o] != share[o]) v.exact = 0;
            for (unsigned long i = 1; i <= q; i++) {
                const unsigned long a = (cum[k + i][o] - cum[k][o]) * (unsigned long)q, b = i * (unsigned long)share[o], d = a > b ? a - b : b - a;
                if (d > v.worst) v.worst = d;
            }
        }
    v.one_each = v.with_one == v.pulses;
    free(cum);
    return v;
}
static int distribute(int argc, char **argv) {
    const big q = strtoull(argv[2], NULL, 10);
    const unsigned r = (unsigned)argc - 3;
    big share[MAXOUT];
    net g;
    spread s;
    if (r > MAXOUT) return 2;
    for (unsigned o = 0; o < r; o++) share[o] = strtoull(argv[3 + o], NULL, 10);
    printf("distribute %llu:", q);
    for (unsigned o = 0; o < r; o++) printf(" %llu", share[o]);
    if (!distributor(q, share, r, &g, &s)) { printf(" no design\n"); return 0; }
    printf(" "), net_in_words(&g), printf(" warm-up %u program-ticks %u links %u\n", s.warm, s.span, s.links);
    for (unsigned o = 0; o < r; o++) printf("  output %u, %llu in %llu: both exits of site %u\n", o + 1, share[o], q, s.d[o].top);
    if (g.n <= 22) {
        channel ch[2 * MAXOUT];
        machine m;
        for (unsigned o = 0; o < r; o++) ch[2 * o] = (channel){NORTH, (uint8_t)s.d[o].top}, ch[2 * o + 1] = (channel){EAST, (uint8_t)s.d[o].top};
        if (build(&g, ch, 2 * r, &m)) printf("measured from every state: not clean\n");
        else {
            unsigned long worst = 0, disc, one = 0, recurrent = 0;
            uint8_t *all = named(&m, (1ull << (2 * r)) - 1);
            int ok = 1;
            for (unsigned o = 0; o < r; o++) {
                uint8_t *v = named(&m, 3ull << (2 * o));
                const long need = measure(&m, v, (unsigned long)share[o], (unsigned long)q, s.warm, &disc);
                if (need < 0 || need > (long)s.warm) ok = 0;
                if (disc > worst) worst = disc;
                free(v);
            }
            for (uint32_t st = 0; st < m.n; st++) if (m.recur[st]) recurrent++, one += all[st] == 1;
            printf("measured from every state: states %u clean yes longest-pulse-ticks %u works %s worst-discrepancy %lu/%llu recurrent-states %lu of-them-one-signal-on-the-pulse %lu\n",
                   m.n, m.ticks, ok ? "yes" : "no", worst, q, recurrent, one);
            free(all);
        }
        drop(&m);
    }
    rng = 20261223u + q;
    for (unsigned i = 0; i < 2; i++) {
        const verdict v = run_list(&g, &s, q, share, any_state(&g));
        printf("measured from a drawn state: clean %s every-window-exact %s worst-discrepancy %lu/%llu pulses %lu with-no-signal %lu with-one %lu with-more %lu\n", v.clean ? "yes" : "no",
               v.exact ? "yes" : "no", v.worst, q, v.pulses, v.with_none, v.with_one, v.with_more);
    }
    return 0;
}
/* A drawn q in the range and a drawn list of r shares, each at least 1, that sum to it. */
static big draw_list(big lo, big hi, unsigned r, big *share) {
    const big q = lo + draw() % (hi - lo + 1);
    big cut[MAXOUT + 1] = {0};
    for (unsigned o = 1; o < r; o++) {
        int fresh = 0;
        while (!fresh) {
            cut[o] = 1 + draw() % (q - 1), fresh = 1;
            for (unsigned i = 1; i < o; i++) fresh &= cut[i] != cut[o];
        }
    }
    for (unsigned o = 1; o < r; o++)
        for (unsigned i = o + 1; i < r; i++) if (cut[i] < cut[o]) { const big t = cut[i]; cut[i] = cut[o], cut[o] = t; }
    cut[r] = q;
    for (unsigned o = 0; o < r; o++) share[o] = cut[o + 1] - cut[o];
    return q;
}
static int lists(big lo, big hi, unsigned r, unsigned n) {
    unsigned built = 0, clean = 0, exact = 0, one_each = 0, sites = 0, wires = 0, links = 0, fit = 0;
    unsigned long worst_num = 0, pulses = 0, none = 0, one = 0, more = 0;
    big worst_q = 1;
    if (r < 2 || r > MAXOUT || lo < r || hi < lo) return 2;
    rng = 20261223u * r + lo;
    for (unsigned i = 0; i < n; i++) {
        big share[MAXOUT];
        const big q = draw_list(lo, hi, r, share);
        net g;
        spread s;
        int ok = 1, right = 1, each = 1;
        if (!distributor(q, share, r, &g, &s)) continue;
        built++, fit += s.links <= SG_WIRES && s.span <= SG_TICKS;
        if (g.n > sites) sites = g.n;
        if (g.nw > wires) wires = g.nw;
        if (s.links > links) links = s.links;
        for (unsigned k = 0; k < 2; k++) {
            const verdict v = run_list(&g, &s, q, share, any_state(&g));
            ok &= (int)v.clean, right &= (int)v.exact, each &= (int)v.one_each, pulses += v.pulses, none += v.with_none, one += v.with_one, more += v.with_more;
            if (v.worst * worst_q > worst_num * q) worst_num = v.worst, worst_q = q;
        }
        clean += (unsigned)ok, exact += (unsigned)right, one_each += (unsigned)each;
        if (i < 3) {
            printf("list %llu:", q);
            for (unsigned o = 0; o < r; o++) printf(" %llu", share[o]);
            printf(" sites %u wires %u links %u clean %s every-window-exact %s\n", g.n, g.nw, s.links, ok ? "yes" : "no", right ? "yes" : "no");
        }
    }
    printf("lists q %llu to %llu outputs %u drawn %u built %u fit-one-program %u clean %u every-window-exact %u worst-discrepancy %lu/%llu = %.3f most-sites %u most-wires %u most-links %u "
           "pulses-after-warm-up %lu with-no-signal %lu with-one %lu with-more %lu lists-with-one-signal-on-every-pulse %u\n", lo, hi, r, n, built, fit, clean, exact, worst_num, worst_q,
           (double)worst_num / (double)worst_q, sites, wires, links, pulses, none, one, more, one_each);
    return 0;
}

static int cost(int rule, unsigned lo, unsigned hi) {
    for (unsigned T = lo; T <= hi && T < (rule == COLUMN ? 26u : 14u); T++) {
        unsigned sites = 0, wires = 0, links = 0, span = 0;
        big designs = 0, at_p = 0, at_q = 0;
        for (big q = (1ull << T) / 2 + 1; q <= 1ull << T; q++)
            for (big p = 1; p < q; p += rule == COLUMN ? q : 1) {
                plan d;
                if (!design(rule, p, q, &d)) continue;
                designs++;
                if (d.g.n > sites) sites = d.g.n;
                if (d.g.nw > wires) wires = d.g.nw;
                if (d.span > span) span = d.span;
                if (d.links > links) links = d.links, at_p = p, at_q = q;
            }
        printf("cost %s T %u q %llu to %llu nets %llu most-sites %u most-wires %u most-program-ticks %u most-links %u at %llu in %llu\n", rule_name(rule), T, (1ull << T) / 2 + 1,
               1ull << T, designs, sites, wires, span, links, at_p, at_q);
    }
    return 0;
}

/* One pulse as a program through the runtime: every wire one link for every tick. 0 and the end in *r if it ran. */
static int by_runtime(sg_runtime *rt, const net *g, uint64_t st, unsigned ticks, end *r) {
    static sg_step trace[SG_TICKS];
    const sg_plane first = {{st}};
    sg_program *prog = sg_program_new(ticks);
    sg_error rc = prog ? SG_OK : SG_LIMIT;
    memset(r, 0, sizeof *r);
    for (unsigned k = 0; !rc && k < g->grids; k++) rc = sg_grid(prog, g->gw[k], g->gh[k]);
    if (!rc) rc = sg_drive(prog, 0, g->entry);
    for (unsigned k = 0; k < g->nw; k++)
        for (unsigned t = 0; !rc && t + g->w[k].del < ticks; t++) rc = sg_wire(prog, t, g->w[k].src, t + g->w[k].del, g->w[k].dst);
    if (!rc) rc = sg_execute(rt, prog, &first, trace, SG_TICKS, NULL);
    sg_program_free(prog);
    if (rc) return 1;
    uint64_t before = st;
    for (unsigned t = 0; t < ticks; t++) {
        for (uint64_t u = trace[t].active.w[0]; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctzll(u), way = before >> s & 1;
            r->act[s]++;
            if ((way ? g->east[s] : g->north[s]) == NONE) r->out[way][s]++;
        }
        for (unsigned k = 1; k < SG_WORDS; k++) if (trace[t].active.w[k] | trace[t].bits.w[k]) return 1;
        before = trace[t].bits.w[0];
    }
    r->state = before;
    return 0;
}
static int same_end(const end *a, const end *b) { return a->state == b->state && !memcmp(a->act, b->act, MAXS) && !memcmp(a->out, b->out, 2 * MAXS); }
static const char *open_runtime(sg_runtime **rt) {
#ifdef __aarch64__
    const char *want = getenv("ANYSHARE_BACKEND");
    const sg_backend backend = want && !strcmp(want, "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
#endif
    return sg_open(rt, backend) ? NULL : backend == SG_SCALAR ? "scalar" : "neon";
}
static void dump_case(const net *g, uint64_t st, unsigned ticks, const end *r) {
    printf("case %u", g->grids);
    for (unsigned k = 0; k < g->grids; k++) printf(" %u %u", g->gw[k], g->gh[k]);
    printf(" %u %llx %u %u", ticks, (big)st, g->entry, g->nw);
    for (unsigned k = 0; k < g->nw; k++) printf(" %u %u %u", g->w[k].src, g->w[k].dst, g->w[k].del);
    printf(" %llx", (big)r->state);
    for (unsigned s = 0; s < g->n; s++) printf(" %u %u", r->out[NORTH][s], r->out[EAST][s]);
    printf("\n");
}
static unsigned signals(const end *r, const plan *d) {
    unsigned n = 0;
    for (uint64_t u = d->set; u; u &= u - 1) n += r->out[d->ch[__builtin_ctzll(u)].kind][d->ch[__builtin_ctzll(u)].site];
    return n;
}
/* Each divider from n drawn states: its warm-up and then 2q pulses, each pulse a program, the state carried from one to the next.
 * agree counts the pulses whose final switches, pulses at every site and exits are the tool's. A fraction is exact if every window of
 * q pulses after the warm-up, counted from the runtime's own trace, has exactly p pulses leaving by the named exits. */
static int witness(int rule, big lo, big hi, unsigned n, unsigned np) {
    sg_runtime *rt = NULL;
    const char *name = open_runtime(&rt);
    if (!name) return 1;
    for (big q = lo; q <= hi; q++) {
        const unsigned count = np ? np : (unsigned)(q - 1);
        unsigned designs = 0, exact = 0, whole = 0;
        big pulses = 0, agree = 0, windows = 0;
        rng = 20261223u + q;
        for (unsigned i = 0; i < count; i++) {
            const big p = pick(q, np, i);
            plan d;
            int right = 1, all = 1;
            if (!design(rule, p, q, &d)) continue;
            designs++;
            const unsigned long len = d.warm + 2 * (unsigned long)q;
            unsigned long *cum = malloc((len + 1) * sizeof *cum);
            if (!cum) return 1;
            for (unsigned s = 0; s < n; s++) {
                uint64_t st = any_state(&d.g);
                cum[0] = 0;
                for (unsigned long k = 0; k < len; k++) {
                    const end mine = pulse(&d.g, st);
                    end r;
                    const int same = !by_runtime(rt, &d.g, st, d.span, &r) && mine.kind == REST && !mine.met && same_end(&mine, &r);
                    pulses++, agree += (unsigned)same, all &= same;
                    cum[k + 1] = cum[k] + signals(&r, &d), st = mine.state;
                }
                for (unsigned long k = d.warm; k + q <= len; k++) windows++, right &= cum[k + q] - cum[k] == p;
            }
            exact += (unsigned)right, whole += (unsigned)all;
            free(cum);
        }
        printf("witness %s q %llu %s designs %u states-each %u pulses %llu agree %llu designs-agreeing-throughout %u windows %llu fractions-exact-by-the-runtime's-own-exits %u\n",
               rule_name(rule), q, name, designs, n, pulses, agree, whole, windows, exact);
    }
    sg_close(rt);
    return 0;
}
static int witness_one(int rule, big p, big q, unsigned long n) {
    sg_runtime *rt = NULL;
    const char *name = open_runtime(&rt);
    plan d;
    unsigned long agree = 0, count = 0;
    if (!name) return 1;
    if (!design(rule, p, q, &d)) { printf("witness-one %s %llu in %llu: none\n", rule_name(rule), p, q), sg_close(rt); return 0; }
    rng = 20261223u + q;
    uint64_t st = any_state(&d.g);
    for (unsigned long k = 0; k < n; k++) {
        const end mine = pulse(&d.g, st);
        end r;
        agree += !by_runtime(rt, &d.g, st, d.span, &r) && mine.kind == REST && !mine.met && same_end(&mine, &r);
        count += signals(&r, &d), st = mine.state;
    }
    printf("witness-one %s %llu in %llu %s ", rule_name(rule), p, q, name), net_in_words(&d.g);
    printf(" program-ticks %u links %u pulses %lu agree %lu signals %lu\n", d.span, d.links, n, agree, count);
    sg_close(rt);
    return 0;
}
/* n drawn pulses for one drawn p of each q, for anyshare.py: the net, the start, and the end the tool's own rule gives: the final
 * switches and, for every site, the pulses that left north and east from it. */
static int dump(int rule, big lo, big hi, unsigned n) {
    for (big q = lo; q <= hi; q++) {
        plan d;
        rng = 20261223u + q;
        if (!design(rule, pick(q, 1, 0), q, &d)) continue;
        for (unsigned k = 0; k < n; k++) {
            const uint64_t st = any_state(&d.g);
            const end r = pulse(&d.g, st);
            dump_case(&d.g, st, d.span, &r);
        }
    }
    return 0;
}
static int witness_lists(big lo, big hi, unsigned r, unsigned n, int dump) {
    sg_runtime *rt = NULL;
    unsigned built = 0, ran = 0, exact = 0, whole = 0;
    big pulses = 0, agree = 0, windows = 0;
    if (r < 2 || r > MAXOUT || lo < r || hi < lo) return 2;
    const char *name = dump ? "dump" : open_runtime(&rt);
    if (!name) return 1;
    rng = 20261223u * r + lo;
    for (unsigned i = 0; i < n; i++) {
        big share[MAXOUT];
        const big q = draw_list(lo, hi, r, share);
        net g;
        spread s;
        int right = 1, all = 1;
        if (!distributor(q, share, r, &g, &s)) continue;
        built++;
        uint64_t st = any_state(&g);
        (void)any_state(&g);
        if (s.links > SG_WIRES) continue;
        ran++;
        if (dump) {
            const end one = pulse(&g, st);
            dump_case(&g, st, s.span, &one);
            continue;
        }
        const unsigned long len = s.warm + 2 * (unsigned long)q;
        unsigned long (*cum)[MAXOUT] = malloc((len + 1) * sizeof *cum);
        if (!cum) return 1;
        memset(cum[0], 0, sizeof cum[0]);
        for (unsigned long k = 0; k < len; k++) {
            const end mine = pulse(&g, st);
            end e;
            const int same = !by_runtime(rt, &g, st, s.span, &e) && mine.kind == REST && !mine.met && same_end(&mine, &e);
            pulses++, agree += (unsigned)same, all &= same;
            for (unsigned o = 0; o < r; o++) cum[k + 1][o] = cum[k][o] + e.out[NORTH][s.d[o].top] + e.out[EAST][s.d[o].top];
            st = mine.state;
        }
        for (unsigned o = 0; o < r; o++)
            for (unsigned long k = s.warm; k + q <= len; k++) windows++, right &= cum[k + q][o] - cum[k][o] == share[o];
        exact += (unsigned)right, whole += (unsigned)all;
        free(cum);
    }
    if (!dump) printf("witness-lists q %llu to %llu outputs %u %s drawn %u built %u ran %u pulses %llu agree %llu lists-agreeing-throughout %u windows %llu "
                      "lists-exact-by-the-runtime's-own-exits %u\n", lo, hi, r, name, n, built, ran, pulses, agree, whole, windows, exact);
    sg_close(rt);
    return 0;
}

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "";
    const int rule = argc > 2 ? rule_of(argv[2]) : -1, at = rule < 0 ? 2 : 3;
    big a[4] = {0};
    for (int k = 0; k < 4 && at + k < argc; k++) a[k] = strtoull(argv[at + k], NULL, 10);
    if (!strcmp(mode, "exits") && argc == 4 && a[0] >= 2) return exits((unsigned long)a[0], (unsigned long)a[1]);
    if (!strcmp(mode, "split") && argc >= 7) return split(argc, argv);
    if (!strcmp(mode, "design") && rule >= 0 && argc == 5) return show(rule, a[0], a[1]);
    if (!strcmp(mode, "test") && rule >= 0 && (argc == 5 || argc == 6) && a[0] >= 2 && a[1] < 1u << 20) return test(rule, a[0], a[1], (unsigned)a[2]);
    if (!strcmp(mode, "distribute") && argc >= 5) return distribute(argc, argv);
    if (!strcmp(mode, "lists") && argc == 6) return lists(a[0], a[1], (unsigned)a[2], (unsigned)a[3]);
    if (!strcmp(mode, "cost") && rule >= 0 && argc == 5 && a[0] >= 1) return cost(rule, (unsigned)a[0], (unsigned)a[1]);
    if (!strcmp(mode, "witness") && rule >= 0 && (argc == 6 || argc == 7) && a[0] >= 2) return witness(rule, a[0], a[1], (unsigned)a[2], (unsigned)a[3]);
    if (!strcmp(mode, "witness-lists") && argc == 6) return witness_lists(a[0], a[1], (unsigned)a[2], (unsigned)a[3], 0);
    if (!strcmp(mode, "witness-one") && rule >= 0 && argc == 6) return witness_one(rule, a[0], a[1], (unsigned long)a[2]);
    if (!strcmp(mode, "dump") && rule >= 0 && argc == 6 && a[0] >= 2) return dump(rule, a[0], a[1], (unsigned)a[2]);
    if (!strcmp(mode, "dump-lists") && argc == 6) return witness_lists(a[0], a[1], (unsigned)a[2], (unsigned)a[3], 1);
    fprintf(stderr, "usage: anyshare exits QLO QHI | split W H K Q S1 S2 ... | design RULE P Q | test RULE QLO QHI [NP] | distribute Q S1 S2 ... | lists QLO QHI R N |\n"
                    "       cost RULE TLO THI | witness RULE QLO QHI N [NP] | witness-lists QLO QHI R N | witness-one RULE P Q N | dump RULE QLO QHI N | dump-lists QLO QHI R N\n"
                    "       RULE is column or even\n");
    return 2;
}
