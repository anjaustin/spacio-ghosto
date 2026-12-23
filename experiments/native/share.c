/* For journal/native_share.md: an exact divider and distributor, designed to order. A "p in q divider" is a column of switches, bare or with
 * one or two wires, a port and a set of exits such that of every q consecutive pulses into the port exactly p leave by those exits. Its own
 * few lines apply the rule and the wires; the runtime and a Python simulator check them.
 *
 *   share explore W H K [ODD...]  EXPLORATION: every grid of that shape with exactly K wires (0, 1 or 2), every entry port: which p in q it
 *                                 gives for q up to 64. Exit sets are tried where the grid has at most 9 sites, or where every cycle is a
 *                                 multiple of one of the ODD numbers given.
 *   share design P Q              the design rule's divider for P in Q, in words, and what it measures
 *   share test QLO QHI            every q in the range: whether the rule has a design, and for every p from 1 to q - 1 whether it works
 *   share distribute Q S1 S2 ...  the distributor rule for shares S1/Q, S2/Q, ... at once, and what it measures
 *   share lists Q R               every list of R shares that sum to Q: whether the distributor rule makes it, whether it works, and for
 *                                 the lists it does not make, whether any other choice of exits in the same column would
 *   share witness QLO QHI N       the rule's dividers through the runtime from N drawn states; SHARE_BACKEND=scalar for scalar
 *   share dump QLO QHI N          N drawn pulses for each design, in words, for share.py
 *
 * Sites are numbered from the south-west, east along each row. Exits are numbered north first, west to east, then east, south to north.
 * In a column that is N, the north exit of the top site, then E0, E1, ... the east exit of each site from the bottom. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXS = 13, MAXE = 14, MAXQ = 64, MAXOUT = 8, REST = 0, STUCK = 1, REFUSED = 2, CAP = 4096 };
typedef struct { unsigned w, h, s, entry, nw, src[2], dst[2], del[2]; } net;
typedef struct { int kind, met; uint32_t state; uint8_t ex[MAXE]; unsigned ticks; } end;
typedef struct { net g; uint32_t named; unsigned warm; const char *family; } plan;
/* What a net does to every state: the state after one pulse, its exits, and how far each state is from one that is never left for good. */
typedef struct { uint32_t n, *map, *height; uint8_t (*ex)[MAXE], *recur; unsigned ticks, clean, deepest; } machine;

/* One pulse into the entry port, tick by tick, until the grid rests. A wire puts a pulse at its destination del ticks after its source is
 * active. REFUSED if a pulse is put on a site one is arriving at; met if two arrive at one site on one tick. */
static end pulse(const net *g, uint32_t st) {
    end r = {0};
    uint32_t pend = 0, q[2] = {0, 0};
    unsigned t = 0;
    for (;; t++) {
        uint32_t in = t ? 0 : 1u << g->entry, next = 0;
        if (t && !pend && !q[0] && !q[1]) break;
        if (t == CAP) { r.kind = STUCK; break; }
        for (unsigned k = 0; k < g->nw; k++) {
            if (q[k] & 1) { if (in >> g->dst[k] & 1) { r.kind = REFUSED; return r; } in |= 1u << g->dst[k]; }
            q[k] >>= 1;
        }
        if (in & pend) { r.kind = REFUSED; return r; }
        const uint32_t here = pend | in;
        for (uint32_t u = here; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u), x = s % g->w, y = s / g->w;
            unsigned to = g->s;
            if (st >> s & 1) { if (x + 1 < g->w) to = s + 1; else r.ex[g->w + y]++; }
            else { if (y + 1 < g->h) to = s + g->w; else r.ex[x]++; }
            if (to < g->s) { if (next >> to & 1) r.met = 1; next |= 1u << to; }
        }
        for (unsigned k = 0; k < g->nw; k++) if (here >> g->src[k] & 1) q[k] |= 1u << (g->del[k] - 1);
        st ^= here, pend = next;
    }
    r.ticks = t, r.state = st;
    return r;
}

static void drop(machine *m) { free(m->map), free(m->height), free(m->ex), free(m->recur); }
/* clean is 0 if any state has a pulse refused, two arriving together or no rest. */
static int build(const net *g, machine *m) {
    m->n = 1u << g->s, m->ticks = 0, m->clean = 1, m->deepest = 0;
    m->map = malloc(m->n * sizeof *m->map), m->height = calloc(m->n, sizeof *m->height);
    m->ex = malloc(m->n * sizeof *m->ex), m->recur = malloc(m->n);
    uint32_t *deg = calloc(m->n, sizeof *deg), *stack = malloc(m->n * sizeof *stack), top = 0;
    if (!m->map || !m->height || !m->ex || !m->recur || !deg || !stack) exit(1);
    for (uint32_t st = 0; st < m->n && m->clean; st++) {
        const end r = pulse(g, st);
        if (r.kind != REST || r.met) m->clean = 0;
        m->map[st] = r.state, memcpy(m->ex[st], r.ex, MAXE);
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
static unsigned named_in(const machine *m, uint32_t st, uint32_t named) {
    unsigned v = 0;
    for (uint32_t u = named; u; u &= u - 1) v += m->ex[st][__builtin_ctz(u)];
    return v;
}
/* Does every q consecutive pulses send exactly p out by the named exits? Returns the fewest warm-up pulses after which it does from every
 * state, or -1 if never. With that many or more given as warm, *disc is the largest |named so far * q - pulses so far * p| over every
 * state left after warm pulses and every prefix. */
static long measure(const machine *m, uint32_t named, unsigned p, unsigned q, unsigned warm, unsigned long *disc) {
    long need = 0;
    *disc = 0;
    for (uint32_t st = 0; st < m->n; st++) {
        const int in = m->recur[st] || m->height[st] >= warm;
        unsigned long sum = 0;
        uint32_t at = st;
        for (unsigned k = 1; k <= q; k++) {
            sum += named_in(m, at, named), at = m->map[at];
            const unsigned long a = sum * q, b = (unsigned long)k * p, d = a > b ? a - b : b - a;
            if (in && d > *disc) *disc = d;
        }
        if (sum == p) continue;
        if (m->recur[st]) return -1;
        if ((long)m->height[st] + 1 > need) need = (long)m->height[st] + 1;
    }
    return need;
}

/* THE DESIGN RULE. Every design is a column. q = 2^d * q0 with q0 odd. 0 if the rule has no design for this q. */
static void wire(net *g, unsigned src, unsigned dst) { g->src[g->nw] = src, g->dst[g->nw] = dst, g->del[g->nw++] = 1; }
static uint32_t east(unsigned site) { return 2u << site; }
static int design(unsigned p, unsigned q, plan *out) {
    unsigned d = 0, q0 = q, n, b = 0, a = 0, c = 0, top;
    uint32_t named = 0;
    net g = {.w = 1};
    if (!p || p >= q) return 0;
    while (!(q0 & 1)) q0 >>= 1, d++;
    const unsigned low = p & ((1u << d) - 1), high = p >> d;
    for (n = 1; (1u << n) < q0 + 1; n++) {}
    if (q0 == 1) {
        /* Bare: a column of d sites, port 0. Site i sends 2^(d-1-i) of every 2^d east. */
        out->family = "bare", out->warm = 0, g.h = d, g.entry = 0;
        for (unsigned i = 0; i < d; i++) if (p >> i & 1) named |= east(d - 1 - i);
    } else {
        if ((1u << n) == q0 + 1) {
            /* One wire, q0 = 2^n - 1: port 1, a wire from site n to port 0. Site 0 sends 1 of every q0 east, site s 2^(n-s). */
            out->family = "one-wire", out->warm = 1, g.entry = 1, top = n;
            wire(&g, n, 0);
            if (high & 1) named |= east(0);
            for (unsigned i = 1; i < n; i++) if (high >> i & 1) named |= east(n - i);
        } else if ((1u << n) == q0 + 3) {
            /* Two wires, q0 = 2^n - 3: port 2, wires from site n to ports 0 and 1. Site 0 sends 2 of every q0 east, site 1 sends 3,
             * site s from 2 to n - 1 sends 2^(n+1-s), site n + 1 sends 1. */
            out->family = "two-wire-minus-3", out->warm = 1, g.entry = 2, top = n + 1;
            wire(&g, n, 0), wire(&g, n, 1);
            if (high % 4 == 1) named |= east(n + 1);
            if (high % 4 == 2) named |= east(0);
            if (high % 4 == 3) named |= east(1);
            for (unsigned i = 0; i + 2 < n; i++) if (high >> (i + 2) & 1) named |= east(n - 1 - i);
        } else {
            for (b = 2; b + 2 <= n && (1u << n) != q0 + (1u << b) + 1; b++) {}
            if (b + 2 <= n) {
                /* Two wires, q0 = 2^n - 2^b - 1: port 1, wires from site n to ports 0 and b. With m = 2^(n-b) - 1: site 0 sends 1 of
                 * every q0 east, site s from 1 to b - 1 sends m * 2^(b-s), site s from b to n - 1 sends 2^(n-s). */
                const unsigned m = (1u << (n - b)) - 1, most = (1u << (b - 1)) - 1, A = high / (2 * m) < most ? high / (2 * m) : most;
                const unsigned r = high - 2 * m * A;
                out->family = "two-wire-minus-power", out->warm = (1u << (b - 1)) + 1, g.entry = 1, top = n;
                wire(&g, n, 0), wire(&g, n, b);
                if (r & 1) named |= east(0);
                for (unsigned i = 0; i + 1 + b <= n; i++) if (r >> (i + 1) & 1) named |= east(n - 1 - i);
                for (unsigned i = 0; i + 2 <= b; i++) if (A >> i & 1) named |= east(b - 1 - i);
            } else {
                for (a = 2; a < 16; a++) {
                    const unsigned f = (1u << a) - 1;
                    for (c = a; c < 16 && f * ((1u << c) - 1) < q0; c++) {}
                    if (c < 16 && f * ((1u << c) - 1) == q0) break;
                }
                if (a == 16) return 0;
                /* Two wires, q0 = (2^a - 1)(2^c - 1) with a the smaller: port 1, a wire from site a to port 0 and a wire from site
                 * a + c + 1 to site a + 1. With m = 2^c - 1: site 0 and site a send m of every q0 east, site s below a sends m * 2^(a-s),
                 * site a + 1 + j sends 2^(c-1-j). Site a + c + 1 sends 1 of every 2 * q0 east, so the halving sites start there. */
                const unsigned m = (1u << c) - 1, A = high / m, B = high % m;
                out->family = "two-wire-product", out->warm = 1u << a, g.entry = 1, top = a + c + (d ? 0 : 1);
                wire(&g, a, 0), wire(&g, a + c + 1, a + 1);
                if (A & 1) named |= east(0);
                for (unsigned i = 1; i < a; i++) if (A >> i & 1) named |= east(a - i);
                for (unsigned i = 0; i < c; i++) if (B >> i & 1) named |= east(a + c - i);
            }
        }
        /* The halving sites above: d more sites, and site top + d - i sends 2^i of every q east. */
        g.h = top + d + 1;
        for (unsigned i = 0; i < d; i++) if (low >> i & 1) named |= east(top + d - i);
    }
    g.s = g.h;
    if (g.s > MAXS) return 0;
    out->g = g, out->named = named;
    return 1;
}

static void exits_in_words(const net *g, uint32_t named) {
    if (!named) printf(" none");
    for (unsigned e = 1; e <= g->h; e++) if (named >> e & 1) printf(" E%u", e - 1);
    if (named & 1) printf(" N");
}
static void net_in_words(const net *g) {
    printf("shape %ux%u port %u wires %u", g->w, g->h, g->entry, g->nw);
    for (unsigned k = 0; k < g->nw; k++) printf(" %u>%u", g->src[k], g->dst[k]);
}
static unsigned long gcd(unsigned long a, unsigned long b) { while (b) { const unsigned long t = a % b; a = b, b = t; } return a; }

static int explore(int argc, char **argv) {
    net g = {.w = (unsigned)atoi(argv[2]), .h = (unsigned)atoi(argv[3]), .nw = (unsigned)atoi(argv[4])};
    unsigned ports[MAXS], np = 0, wanted[32], nwanted = 0, shown[MAXQ + 1] = {0};
    unsigned long long nets = 0, unclean = 0, tried = 0, counts_to[MAXQ] = {0};
    uint64_t got[MAXQ + 1] = {0};
    g.s = g.w * g.h;
    if (!(g.w == 1 || g.w == 2 || g.w == 3 || g.w == 6) || !g.h || g.s > MAXS || g.nw > 2) return 2;
    for (int i = 5; i < argc && nwanted < 32; i++) wanted[nwanted++] = (unsigned)atoi(argv[i]);
    for (unsigned s = 0; s < g.s; s++) if (s % g.w == 0 || s / g.w == 0) ports[np++] = s;
    const unsigned nwire = g.s * np, ne = g.w + g.h;
    uint32_t *order = malloc(sizeof *order << g.s), *start = malloc((sizeof *start << g.s) + sizeof *start);
    uint8_t *v = malloc(1u << g.s), *seen = malloc(1u << g.s);
    if (!order || !start || !v || !seen) return 1;
    g.del[0] = g.del[1] = g.w + g.h;
    for (unsigned a = 0; a < (g.nw ? nwire : 1); a++)
        for (unsigned b = g.nw == 2 ? a + 1 : 0; b < (g.nw == 2 ? nwire : 1); b++) {
            g.src[0] = a / np, g.dst[0] = ports[a % np], g.src[1] = b / np, g.dst[1] = ports[b % np];
            if (g.nw == 2 && g.dst[0] == g.dst[1]) continue;
            for (unsigned e = 0; e < np; e++) {
                machine m;
                uint32_t ncyc = 0, nrec = 0;
                unsigned long all = 0;
                uint64_t here[MAXQ + 1] = {0};
                int look = g.s <= 9;
                g.entry = ports[e];
                if ((g.nw >= 1 && g.entry == g.dst[0]) || (g.nw == 2 && g.entry == g.dst[1])) continue;
                nets++;
                if (build(&g, &m)) { unclean++, drop(&m); continue; }
                memset(seen, 0, m.n);
                for (uint32_t st = 0; st < m.n; st++) {
                    if (!m.recur[st] || seen[st]) continue;
                    start[ncyc++] = nrec;
                    for (uint32_t at = st; !seen[at]; at = m.map[at]) seen[at] = 1, order[nrec++] = at;
                    all = gcd(all, nrec - start[ncyc - 1]);
                }
                start[ncyc] = nrec;
                for (unsigned o = 3; o < MAXQ; o += 2) counts_to[o] += all % o == 0;
                for (unsigned k = 0; k < nwanted; k++) look |= all % wanted[k] == 0;
                if (look) {
                    tried++;
                    for (uint32_t sub = 1; sub < 1u << ne; sub++) {
                        unsigned long period = 1, sum = 0;
                        int ok = 1;
                        for (uint32_t i = 0; i < nrec; i++) v[i] = (uint8_t)named_in(&m, order[i], sub);
                        for (uint32_t cy = 0; cy < ncyc && ok; cy++) {
                            const uint32_t len = start[cy + 1] - start[cy];
                            const uint8_t *s = v + start[cy];
                            uint32_t d = 1, i = 0;
                            for (; d < len; d++) {
                                if (len % d) continue;
                                for (i = d; i < len && s[i] == s[i - d]; i++) {}
                                if (i == len) break;
                            }
                            period = period / gcd(period, d) * d;
                            if (period > MAXQ) ok = 0;
                        }
                        for (uint32_t cy = 0; cy < ncyc && ok; cy++) {
                            const uint32_t len = start[cy + 1] - start[cy];
                            unsigned long mine = 0;
                            for (unsigned long i = 0; i < period; i++) mine += v[start[cy] + i % len];
                            if (!cy) sum = mine; else if (mine != sum) ok = 0;
                        }
                        if (!ok) continue;
                        for (unsigned long k = 1; k * period <= MAXQ; k++) if (k * sum && k * sum < k * period) here[k * period] |= 1ull << (k * sum);
                    }
                    for (unsigned q = 2; q <= MAXQ; q++) {
                        got[q] |= here[q];
                        if (here[q] == (1ull << (q - 1)) * 2 - 2 && !shown[q]++) {
                            printf("every-p %ux%u wires %u q %u ", g.w, g.h, g.nw, q), net_in_words(&g), printf(" warm-up-at-most %u\n", m.deepest);
                        }
                    }
                }
                drop(&m);
            }
        }
    printf("explore %ux%u wires %u nets %llu not-clean %llu clean %llu exit-sets-tried-on %llu\n", g.w, g.h, g.nw, nets, unclean, nets - unclean, tried);
    printf("cycles %ux%u wires %u nets-whose-every-cycle-is-a-multiple-of", g.w, g.h, g.nw);
    for (unsigned o = 3; o < MAXQ; o += 2) printf(" %u:%llu", o, counts_to[o]);
    printf("\nmade %ux%u wires %u p-in-q-made-of-q-less-1", g.w, g.h, g.nw);
    for (unsigned q = 2; q <= MAXQ; q++) if (got[q]) printf(" %u:%d", q, __builtin_popcountll(got[q]));
    printf("\n");
    free(order), free(start), free(v), free(seen);
    return 0;
}

static int show(unsigned p, unsigned q) {
    plan d;
    machine m;
    unsigned long disc;
    if (!design(p, q, &d)) { printf("design %u in %u: the rule has no design\n", p, q); return 0; }
    printf("design %u in %u family %s ", p, q, d.family), net_in_words(&d.g), printf(" exits"), exits_in_words(&d.g, d.named), printf(" warm-up %u\n", d.warm);
    if (build(&d.g, &m)) printf("measured: not clean (a pulse refused, two arriving together, or no rest)\n");
    else {
        const long need = measure(&m, d.named, p, q, d.warm, &disc);
        printf("measured: states %u clean yes longest-pulse-ticks %u warm-up-needed %ld works %s discrepancy %lu/%u\n", m.n, m.ticks, need,
               need >= 0 && need <= (long)d.warm ? "yes" : "no", disc, q);
    }
    drop(&m);
    return 0;
}

static int test(unsigned lo, unsigned hi) {
    for (unsigned q = lo; q <= hi; q++) {
        plan d;
        machine m;
        unsigned worked = 0, worst_p = 0, most_needed = 0;
        unsigned long worst = 0, disc;
        if (!design(1, q, &d)) { printf("test q %u no-design\n", q); continue; }
        if (build(&d.g, &m)) { printf("test q %u family %s ", q, d.family), net_in_words(&d.g), printf(" not-clean fractions %u worked 0\n", q - 1), drop(&m); continue; }
        for (unsigned p = 1; p < q; p++) {
            design(p, q, &d);
            const long need = measure(&m, d.named, p, q, d.warm, &disc);
            if (need < 0 || need > (long)d.warm) continue;
            worked++;
            if ((unsigned)need > most_needed) most_needed = (unsigned)need;
            if (disc > worst) worst = disc, worst_p = p;
        }
        printf("test q %u family %s ", q, d.family), net_in_words(&d.g);
        printf(" states %u clean yes longest-pulse-ticks %u longest-transient %u warm-up %u most-needed %u fractions %u worked %u worst-discrepancy %lu/%u = %.3f at-p %u\n", m.n, m.ticks, m.deepest, d.warm, most_needed, q - 1,
               worked, worst, q, (double)worst / q, worst_p);
        drop(&m);
    }
    return 0;
}

/* THE DISTRIBUTOR RULE, for q = 2^k (the bare column of k sites) and q = 2^k - 1 (the one-wire column of k + 1). The column has one
 * exit that sends 2^i of every q for each i from 1 to k - 1, and unit exits that send 1: E(k-1) then N in the bare column; E0, then Ek,
 * then N in the wired one. Each output takes one unit exit if its share is odd, and the exits for the binary digits of the rest of its
 * share. If two outputs then want one exit, or there are too few unit exits, try again with one output, the first that makes it work
 * in the order given, taking two more unit exits in place of 2 of its share. 0 if nothing works. */
static int distributor(unsigned q, const unsigned *share, unsigned r, plan *d, uint32_t *sets) {
    unsigned k = 0, units[3], nunits;
    if (!design(1, q, d) || d->g.nw > 1) return 0;
    while ((1u << k) < q) k++;
    if (d->g.nw) { if ((1u << k) != q + 1) return 0; units[0] = 1, units[1] = k + 1, units[2] = 0, nunits = 3; }
    else units[0] = k, units[1] = 0, nunits = 2;
    for (unsigned extra = 0; extra <= r; extra++) {
        unsigned used = 0, ok = 1;
        uint32_t taken = 0;
        for (unsigned o = 0; o < r && ok; o++) {
            const unsigned ones = (share[o] & 1) + (extra == o + 1 ? 2 : 0);
            sets[o] = 0;
            if (ones > share[o] || used + ones > nunits || (share[o] - ones) >> k) { ok = 0; break; }
            for (unsigned j = 0; j < ones; j++) sets[o] |= 1u << units[used++];
            for (unsigned i = 1; i < k; i++) if ((share[o] - ones) >> i & 1) sets[o] |= d->g.nw ? east(k - i) : east(k - 1 - i);
            if (taken & sets[o]) ok = 0;
            taken |= sets[o];
        }
        if (ok) return 1;
    }
    return 0;
}
/* 1 if every output gets exactly its share of every q consecutive pulses, after warm pulses, from every state. */
static int shares_hold(const machine *m, unsigned q, const unsigned *share, unsigned r, const uint32_t *sets, unsigned warm, unsigned long *worst) {
    int ok = 1;
    *worst = 0;
    for (unsigned o = 0; o < r; o++) {
        unsigned long disc;
        const long need = measure(m, sets[o], share[o], q, warm, &disc);
        if (need < 0 || need > (long)warm) ok = 0;
        if (disc > *worst) *worst = disc;
    }
    return ok;
}
static int distribute(int argc, char **argv) {
    const unsigned q = (unsigned)atoi(argv[2]), r = (unsigned)argc - 3;
    unsigned share[MAXOUT];
    uint32_t sets[MAXOUT];
    unsigned long worst;
    plan d;
    machine m;
    if (r > MAXOUT) return 2;
    for (unsigned o = 0; o < r; o++) share[o] = (unsigned)atoi(argv[3 + o]);
    printf("distribute %u:", q);
    for (unsigned o = 0; o < r; o++) printf(" %u", share[o]);
    if (!distributor(q, share, r, &d, sets)) { printf(" the rule has no design\n"); return 0; }
    printf(" "), net_in_words(&d.g), printf(" warm-up %u\n", d.warm);
    for (unsigned o = 0; o < r; o++) printf("  output %u, %u in %u: exits", o + 1, share[o], q), exits_in_words(&d.g, sets[o]), printf("\n");
    if (build(&d.g, &m)) printf("measured: not clean\n");
    else {
        const int ok = shares_hold(&m, q, share, r, sets, d.warm, &worst);
        printf("measured: clean yes works %s worst-discrepancy %lu/%u\n", ok ? "yes" : "no", worst, q);
    }
    drop(&m);
    return 0;
}
/* Any way at all to give the outputs from o on disjoint exit sets out of avail: value[] is what each exit set sends of every q, or -1. */
static int any_way(const int *value, uint32_t avail, const unsigned *share, unsigned o, unsigned r) {
    if (o == r) return 1;
    for (uint32_t sub = avail; sub; sub = (sub - 1) & avail)
        if (value[sub] == (int)share[o] && any_way(value, avail & ~sub, share, o + 1, r)) return 1;
    return 0;
}
typedef struct {
    unsigned q, r, share[MAXOUT], shown_made, shown_not, search, ne;
    unsigned long long all, made, worked, not_made, no_other_way, searched;
    unsigned long worst;
    const machine *m;
    const int *value;
} tally;
/* Every list of r shares, largest first, that sum to q. */
static void each_list(tally *c, unsigned o, unsigned left, unsigned cap) {
    plan d;
    uint32_t sets[MAXOUT];
    unsigned long disc;
    if (o + 1 < c->r) {
        for (unsigned v = left - (c->r - 1 - o) < cap ? left - (c->r - 1 - o) : cap; v >= 1; v--) c->share[o] = v, each_list(c, o + 1, left - v, v);
        return;
    }
    if (left > cap) return;
    c->share[o] = left, c->all++;
    if (distributor(c->q, c->share, c->r, &d, sets)) {
        c->made++, c->worked += (unsigned)shares_hold(c->m, c->q, c->share, c->r, sets, d.warm, &disc);
        if (disc > c->worst) c->worst = disc;
        if (c->shown_made++ < 3) {
            printf("made %u:", c->q);
            for (unsigned i = 0; i < c->r; i++) printf(" %u by", c->share[i]), exits_in_words(&d.g, sets[i]), printf(i + 1 < c->r ? "," : "\n");
        }
        return;
    }
    c->not_made++;
    if (c->search) c->searched++, c->no_other_way += !any_way(c->value, (1u << c->ne) - 1, c->share, 0, c->r);
    if (c->shown_not++ < 3) { printf("not-made %u:", c->q); for (unsigned i = 0; i < c->r; i++) printf(" %u", c->share[i]); printf("\n"); }
}
static int lists(unsigned q, unsigned r) {
    tally c = {.q = q, .r = r};
    unsigned long disc;
    plan d;
    machine m;
    if (r < 2 || r > MAXOUT || r > q || !design(1, q, &d) || d.g.nw > 1 || (d.g.nw && (q & (q + 1)))) { printf("lists %u %u: no column for this q\n", q, r); return 0; }
    if (build(&d.g, &m)) { printf("lists %u %u: not clean\n", q, r), drop(&m); return 0; }
    c.ne = d.g.h + 1, c.search = c.ne <= 9, c.m = &m;
    int *value = malloc(sizeof *value << c.ne);
    if (!value) return 1;
    for (uint32_t sub = 0; c.search && sub < 1u << c.ne; sub++) {
        unsigned long sum = 0;
        uint32_t at = 0;
        while (!m.recur[at]) at = m.map[at];
        for (unsigned k = 0; k < q; k++) sum += named_in(&m, at, sub), at = m.map[at];
        value[sub] = sum <= q && measure(&m, sub, (unsigned)sum, q, d.warm, &disc) >= 0 ? (int)sum : -1;
    }
    c.value = value;
    each_list(&c, 0, q, q);
    printf("lists q %u outputs %u ", q, r), net_in_words(&d.g);
    printf(" lists %llu rule-makes %llu of-them-work %llu worst-discrepancy %lu/%u rule-does-not-make %llu searched-for-any-other-exits %llu none-exists %llu\n", c.all, c.made,
           c.worked, c.worst, q, c.not_made, c.searched, c.no_other_way);
    free(value), drop(&m);
    return 0;
}

/* One pulse as a program through the runtime. 0 and the end in *r if it ran. */
static int by_runtime(sg_runtime *rt, const net *g, uint32_t st, unsigned ticks, end *r) {
    static sg_step trace[SG_TICKS];
    const sg_plane first = {{st}};
    sg_program *prog = sg_program_new(ticks);
    sg_error rc = prog ? SG_OK : SG_LIMIT;
    memset(r, 0, sizeof *r);
    if (!rc) rc = sg_grid(prog, g->w, g->h);
    if (!rc) rc = sg_drive(prog, 0, g->entry);
    for (unsigned k = 0; k < g->nw; k++)
        for (unsigned t = 0; !rc && t + g->del[k] < ticks; t++) rc = sg_wire(prog, t, g->src[k], t + g->del[k], g->dst[k]);
    if (!rc) rc = sg_execute(rt, prog, &first, trace, SG_TICKS, NULL);
    sg_program_free(prog);
    if (rc) return 1;
    uint32_t before = st;
    for (unsigned t = 0; t < ticks; t++) {
        for (uint32_t u = (uint32_t)trace[t].active.w[0]; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u), x = s % g->w, y = s / g->w;
            if (before >> s & 1) { if (x + 1 == g->w) r->ex[g->w + y]++; } else if (y + 1 == g->h) r->ex[x]++;
        }
        before = (uint32_t)trace[t].bits.w[0];
    }
    r->state = before;
    return 0;
}
static uint64_t rng;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }

static int witness(unsigned lo, unsigned hi, unsigned n, int dump) {
    const char *name = getenv("SHARE_BACKEND");
    sg_runtime *rt = NULL;
#ifdef __aarch64__
    const sg_backend backend = name && !strcmp(name, "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
    (void)name;
#endif
    if (!dump && sg_open(&rt, backend)) return 1;
    for (unsigned q = lo; q <= hi; q++) {
        plan d;
        machine m;
        unsigned long long pulses = 0, agree = 0;
        unsigned exact = 0;
        if (!design(1, q, &d)) continue;
        if (build(&d.g, &m)) { printf("witness q %u not clean\n", q), drop(&m); continue; }
        const unsigned ticks = m.ticks + 2, len = d.warm + 2 * q;
        unsigned (*cum)[MAXE] = malloc((size_t)n * (len + 1) * sizeof *cum);
        if (!cum) return 1;
        rng = 20261223u + q;
        for (unsigned i = 0; i < n; i++) {
            uint32_t st = (uint32_t)(draw() & (m.n - 1));
            if (dump) {
                printf("case %u %x %u %u", d.g.h, (unsigned)st, d.g.entry, d.g.nw);
                for (unsigned k = 0; k < d.g.nw; k++) printf(" %u %u %u", d.g.src[k], d.g.dst[k], d.g.del[k]);
                printf(" %u %x", ticks, (unsigned)m.map[st]);
                for (unsigned e = 0; e <= d.g.h; e++) printf(" %u", (unsigned)m.ex[st][e]);
                printf("\n");
                continue;
            }
            unsigned (*c)[MAXE] = cum + (size_t)i * (len + 1);
            memset(c[0], 0, sizeof c[0]);
            for (unsigned k = 0; k < len; k++) {
                end r;
                const int failed = by_runtime(rt, &d.g, st, ticks, &r);
                pulses++, agree += !failed && r.state == m.map[st] && !memcmp(r.ex, m.ex[st], MAXE);
                for (unsigned e = 0; e < MAXE; e++) c[k + 1][e] = c[k][e] + r.ex[e];
                st = m.map[st];
            }
        }
        /* The windows, counted from the runtime's own exits. */
        for (unsigned p = 1; !dump && p < q; p++) {
            int ok = 1;
            design(p, q, &d);
            for (unsigned i = 0; i < n && ok; i++) {
                unsigned (*c)[MAXE] = cum + (size_t)i * (len + 1);
                for (unsigned k = d.warm; k + q <= len && ok; k++) {
                    unsigned sum = 0;
                    for (uint32_t u = d.named; u; u &= u - 1) sum += c[k + q][__builtin_ctz(u)] - c[k][__builtin_ctz(u)];
                    ok = sum == p;
                }
            }
            exact += (unsigned)ok;
        }
        if (!dump) printf("witness q %u %s family %s states %u pulses %llu agree %llu fractions %u exact-by-the-runtime's-own-exits %u\n", q, backend == SG_SCALAR ? "scalar" : "neon",
                          d.family, n, pulses, agree, q - 1, exact);
        free(cum), drop(&m);
    }
    sg_close(rt);
    return 0;
}

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "";
    if (!strcmp(mode, "explore") && argc >= 5) return explore(argc, argv);
    if (!strcmp(mode, "design") && argc == 4) return show((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (!strcmp(mode, "test") && argc == 4) return test((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (!strcmp(mode, "distribute") && argc >= 5) return distribute(argc, argv);
    if (!strcmp(mode, "lists") && argc == 4) return lists((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (!strcmp(mode, "witness") && argc == 5) return witness((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), 0);
    if (!strcmp(mode, "dump") && argc == 5) return witness((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), 1);
    fprintf(stderr, "usage: share explore W H K [ODD...] | design P Q | test QLO QHI | distribute Q S1 S2 ... | lists Q R | witness QLO QHI N | dump QLO QHI N\n");
    return 2;
}
