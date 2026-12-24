/* For journal/native_layout.md: a layout tool. Grids with addresses, wires between them, and a timetable worked out without running
 * anything, so that the runtime refuses nothing. Its own few lines apply the rule; the runtime and a Python simulator check them.
 *
 *   layout run SHARD SHARDS      nets SHARD, SHARD + SHARDS, ... of the 20,000: every way of choosing delays, through the runtime
 *                                (the line that begins "added" was added after the frozen run)
 *   layout dump FIRST COUNT      the programs of COUNT nets from FIRST, in words, for layout.py
 *   layout show NET              one net, its timetable by the timed search, and what it does
 *   layout text NET              one net as the lines net.c reads (added for journal/native_net.md)
 *
 * The phase of a pulse is its tick less its column and row. It keeps it while it is in a grid, and two pulses in one grid can share a
 * site and tick only with the same phase. The check: no two pulses that could be put into one grid have the same phase. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NETS = 20000, T = 256, MAXG = 6, MAXS = 9, MAXW = 8, MAXIN = 4, MAXD = 32, MAXE = 12, PH = T + 16, BUDGET = 20000, WAYS = 5,
       ONE = 0, DRAWN = 1, POINTS = 2, PLACED = 3, TIMED = 4, REST = 0, REFUSED = 1, PENDING = 2, UNBUILT = 3 };
static const char *const WAY[] = {"one", "drawn", "points", "placed", "timed"}, *const KIND[] = {"rest", "refused", "pending", "unbuilt"};
static const unsigned char SHAPES[17][2] = {{1,1},{1,2},{1,3},{1,4},{1,5},{1,6},{1,7},{1,8},{1,9},{2,1},{2,2},{2,3},{2,4},{3,1},{3,2},{3,3},{6,1}};

typedef struct { unsigned w, h, n, base, pt[3]; uint32_t start; } grid;
typedef struct { unsigned sg, ss, dg, dp, d, drawn; } wire;
typedef struct { unsigned g, port, first, count, spacing; } input;
static struct { unsigned G, W, I; grid g[MAXG]; wire w[MAXW]; input in[MAXIN]; } N;

static uint64_t rng;
static uint64_t draw(void) { uint64_t z = (rng += 0x9e3779b97f4a7c15ull); z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9ull, z = (z ^ z >> 27) * 0x94d049bb133111ebull; return z ^ z >> 31; }
static unsigned upto(unsigned n) { return (unsigned)(draw() % n); }
static void net(unsigned k) {
    unsigned base = 0;
    rng = 20261226u + 1000003ull * k;
    N.G = 2 + upto(5), N.W = 1 + upto(MAXW), N.I = 1 + upto(MAXIN);
    for (unsigned i = 0; i < N.G; i++) {
        const unsigned s = upto(17);
        grid *g = &N.g[i];
        g->w = SHAPES[s][0], g->h = SHAPES[s][1], g->n = g->w * g->h, g->base = base, base += g->n;
        for (unsigned a = 0; a < 3; a++) g->pt[a] = upto(8);
        g->start = (uint32_t)(draw() & ((1u << g->n) - 1));
    }
    for (unsigned i = 0; i < N.W; i++) {
        wire *w = &N.w[i];
        w->sg = upto(N.G), w->ss = upto(N.g[w->sg].n), w->dg = upto(N.G);
        const grid *g = &N.g[w->dg];
        do w->dp = upto(g->n); while (w->dp % g->w && w->dp / g->w);
        w->drawn = 1 + upto(MAXD), w->d = 1;
    }
    for (unsigned i = 0; i < N.I; i++) {
        input *in = &N.in[i];
        in->g = upto(N.G);
        const grid *g = &N.g[in->g];
        do in->port = upto(g->n); while (in->port % g->w && in->port / g->w);
        in->first = upto(32), in->count = 1 + upto(6), in->spacing = 1 + upto(12);
    }
}
static inline unsigned diag(const grid *g, unsigned s) { return s % g->w + s / g->w; }

/* The check. Every tick on which each wire could deliver, from the inputs' ticks alone. */
static uint8_t SOURCES[MAXG][MAXS][T], COULD[MAXW][T];
static uint32_t OWNER[MAXG][PH];
static int check(unsigned mask, int whole) {
    static struct { uint8_t g, s; uint16_t t; } stack[(MAXIN * 6 + MAXW * T) + 8];
    unsigned top = 0;
    int clean = 1;
    memset(SOURCES, 0, sizeof SOURCES), memset(COULD, 0, sizeof COULD), memset(OWNER, 0, sizeof OWNER);
#define PUT(G_, S_, T_) do { \
        const unsigned g_ = (G_), s_ = (S_), t_ = (T_), p_ = t_ + 16 - diag(&N.g[g_], s_); \
        if (SOURCES[g_][s_][t_]++) clean = 0; \
        else { \
            if (OWNER[g_][p_]) clean = 0; \
            OWNER[g_][p_] = 1; \
            stack[top].g = (uint8_t)g_, stack[top].s = (uint8_t)s_, stack[top].t = (uint16_t)t_, top++; \
        } \
    } while (0)
    for (unsigned i = 0; i < N.I; i++)
        for (unsigned k = 0; k < N.in[i].count; k++) PUT(N.in[i].g, N.in[i].port, N.in[i].first + k * N.in[i].spacing);
    while (top && (clean || whole)) {
        const unsigned g = stack[--top].g, q = stack[top].s, t = stack[top].t;
        const grid *gr = &N.g[g];
        for (unsigned i = 0; i < N.W; i++) {
            const wire *w = &N.w[i];
            if (!(mask >> i & 1) || w->sg != g || w->ss % gr->w < q % gr->w || w->ss / gr->w < q / gr->w) continue;
            const unsigned at = t + diag(gr, w->ss) - diag(gr, q) + w->d;
            if (at >= T || COULD[i][at]) continue;
            COULD[i][at] = 1;
            PUT(w->dg, w->dp, at);
        }
    }
#undef PUT
    return clean;
}

/* The program as the runtime has it, by the tool's own lines. COULD must hold the whole check. */
typedef struct { int kind, met, cut, unsound; uint32_t state[MAXG], exits[MAXG][MAXE]; unsigned links; } end;
static uint32_t ACT[T][MAXG];
static end clocked(void) {
    end r = {0};
    uint32_t st[MAXG], pend[MAXG] = {0};
    for (unsigned g = 0; g < N.G; g++) {
        st[g] = N.g[g].start;
        for (unsigned s = 0; s < N.g[g].n; s++) for (unsigned t = 0; t < T; t++) if (SOURCES[g][s][t] > 1) r.kind = UNBUILT;
    }
    for (unsigned i = 0; i < N.W; i++) for (unsigned t = 0; t < T; t++) r.links += COULD[i][t];
    if (r.kind == UNBUILT) return r;
    for (unsigned t = 0; t < T; t++) {
        uint32_t in[MAXG] = {0};
        for (unsigned i = 0; i < N.I; i++)
            if (t >= N.in[i].first && (t - N.in[i].first) % N.in[i].spacing == 0 && (t - N.in[i].first) / N.in[i].spacing < N.in[i].count) in[N.in[i].g] |= 1u << N.in[i].port;
        for (unsigned i = 0; i < N.W; i++)
            if (COULD[i][t] && ACT[t - N.w[i].d][N.w[i].sg] >> N.w[i].ss & 1) in[N.w[i].dg] |= 1u << N.w[i].dp;
        for (unsigned g = 0; g < N.G; g++) if (in[g] & pend[g]) { r.kind = REFUSED; return r; }
        for (unsigned g = 0; g < N.G; g++) {
            const grid *gr = &N.g[g];
            const uint32_t here = pend[g] | in[g];
            uint32_t next = 0;
            for (uint32_t u = here; u; u &= u - 1) {
                const unsigned s = (unsigned)__builtin_ctz(u), x = s % gr->w, y = s / gr->w;
                unsigned to = gr->n;
                if (st[g] >> s & 1) { if (x + 1 < gr->w) to = s + 1; else r.exits[g][gr->w + y]++; }
                else { if (y + 1 < gr->h) to = s + gr->w; else r.exits[g][x]++; }
                if (to < gr->n) { if (next >> to & 1) r.met = 1; next |= 1u << to; }
            }
            ACT[t][g] = here, st[g] ^= here, pend[g] = next;
        }
        for (unsigned i = 0; i < N.W; i++)
            if (ACT[t][N.w[i].sg] >> N.w[i].ss & 1) { if (t + N.w[i].d >= T) r.cut = 1; else if (!COULD[i][t + N.w[i].d]) r.unsound = 1; }
    }
    for (unsigned g = 0; g < N.G; g++) { r.state[g] = st[g]; if (pend[g]) r.kind = PENDING; }
    return r;
}

/* The same pulses one at a time with no clock: each wire's pulse put in after the pulse that set it off. 0 if it does not come to rest. */
static int one_at_a_time(end *r) {
    enum { QUEUE = 1 << 16 };
    static struct { uint8_t g, s; } queue[QUEUE];
    unsigned head = 0, tail = 0;
    memset(r, 0, sizeof *r);
    for (unsigned g = 0; g < N.G; g++) r->state[g] = N.g[g].start;
    for (unsigned i = 0; i < N.I; i++) for (unsigned k = 0; k < N.in[i].count; k++) if (N.in[i].first + k * N.in[i].spacing < T) queue[tail].g = (uint8_t)N.in[i].g, queue[tail++].s = (uint8_t)N.in[i].port;
    while (head < tail) {
        const unsigned g = queue[head].g;
        const grid *gr = &N.g[g];
        unsigned x = queue[head].s % gr->w, y = queue[head].s / gr->w;
        head++;
        for (;;) {
            const unsigned s = y * gr->w + x, b = r->state[g] >> s & 1;
            for (unsigned i = 0; i < N.W; i++)
                if (N.w[i].sg == g && N.w[i].ss == s) { if (tail == QUEUE) return 0; queue[tail].g = (uint8_t)N.w[i].dg, queue[tail++].s = (uint8_t)N.w[i].dp; }
            r->state[g] ^= 1u << s;
            if (b) { if (x + 1 < gr->w) x++; else { r->exits[g][gr->w + y]++; break; } }
            else { if (y + 1 < gr->h) y++; else { r->exits[g][x]++; break; } }
        }
    }
    return 1;
}

/* The program through the runtime: 1 if it says what the tool says. every_tick writes the plain way and only reports whether it builds. */
static sg_step TRACE[SG_TICKS];
static sg_program *build(int every_tick, unsigned *links) {
    sg_program *p = sg_program_new(T);
    sg_error rc = p ? SG_OK : SG_LIMIT;
    *links = 0;
    for (unsigned g = 0; !rc && g < N.G; g++) rc = sg_grid(p, N.g[g].w, N.g[g].h);
    for (unsigned i = 0; !rc && i < N.I; i++)
        for (unsigned k = 0; !rc && k < N.in[i].count; k++) if (N.in[i].first + k * N.in[i].spacing < T) rc = sg_drive(p, N.in[i].first + k * N.in[i].spacing, N.g[N.in[i].g].base + N.in[i].port);
    for (unsigned i = 0; !rc && i < N.W; i++)
        for (unsigned t = N.w[i].d; !rc && t < T; t++)
            if (every_tick || COULD[i][t]) rc = sg_wire(p, t - N.w[i].d, N.g[N.w[i].sg].base + N.w[i].ss, t, N.g[N.w[i].dg].base + N.w[i].dp), *links += !rc;
    if (rc) { sg_program_free(p); return NULL; }
    return p;
}
static int through(sg_runtime *rt, const end *a) {
    unsigned links;
    sg_plane first = {{0}};
    sg_program *p = build(0, &links);
    if (!p) return a->kind == UNBUILT;
    for (unsigned g = 0; g < N.G; g++) first.w[0] |= (uint64_t)N.g[g].start << N.g[g].base;
    const sg_error rc = sg_execute(rt, p, &first, TRACE, SG_TICKS, NULL);
    sg_program_free(p);
    if (rc == SG_COLLISION) return a->kind == REFUSED;
    if (rc == SG_PENDING) return a->kind == PENDING;
    if (rc || a->kind != REST || links != a->links) return 0;
    for (unsigned t = 0; t < T; t++)
        for (unsigned g = 0; g < N.G; g++) if ((uint32_t)(TRACE[t].active.w[0] >> N.g[g].base & ((1u << N.g[g].n) - 1)) != ACT[t][g]) return 0;
    for (unsigned g = 0; g < N.G; g++) if ((uint32_t)(TRACE[T - 1].bits.w[0] >> N.g[g].base & ((1u << N.g[g].n) - 1)) != a->state[g]) return 0;
    return 1;
}

/* The searches. */
static unsigned tries;
static int timed(unsigned i) {
    if (i == N.W) return 1;
    for (N.w[i].d = 1; N.w[i].d <= MAXD; N.w[i].d++) {
        if (++tries > BUDGET) return 0;
        if (check((2u << i) - 1, 0) && timed(i + 1)) return 1;
    }
    return 0;
}
static unsigned apart(const grid *a, const grid *b) { unsigned n = 0; for (unsigned k = 0; k < 3; k++) n += a->pt[k] > b->pt[k] ? a->pt[k] - b->pt[k] : b->pt[k] - a->pt[k]; return n; }
static unsigned by_points(unsigned grids) { /* delays from the points of the first grids; the wires they settle */
    unsigned mask = 0;
    for (unsigned i = 0; i < N.W; i++) if (N.w[i].sg < grids && N.w[i].dg < grids) N.w[i].d = apart(&N.g[N.w[i].sg], &N.g[N.w[i].dg]) + 1, mask |= 1u << i;
    return mask;
}
static int placed(unsigned j) {
    if (j == N.G) return 1;
    for (unsigned k = 0; k < (j ? 512u : 1u); k++) {
        const unsigned at = j ? k * 211 % 512 : 0; /* every point once, not in rows */
        N.g[j].pt[0] = at % 8, N.g[j].pt[1] = at / 8 % 8, N.g[j].pt[2] = at / 64;
        if (++tries > BUDGET) return 0;
        if (check(by_points(j + 1), 0) && placed(j + 1)) return 1;
    }
    return 0;
}
/* Sets the delays for a way. 0 if its search found nothing. */
static int choose(int way) {
    tries = 0;
    if (way == ONE) for (unsigned i = 0; i < N.W; i++) N.w[i].d = 1;
    if (way == DRAWN) for (unsigned i = 0; i < N.W; i++) N.w[i].d = N.w[i].drawn;
    if (way == POINTS) by_points(N.G);
    if (way == PLACED) return check(0, 0) && placed(0);
    if (way == TIMED) return check(0, 0) && timed(0);
    return 1;
}

static int run(unsigned shard, unsigned shards) {
    enum { NETS_, PASS, BUILT, RUNREF, MET, RESTS, SAME, PASS_BAD, PASS_REST, PASS_SAME, FAIL_FINE, LINKS, NEON, SCALAR, FOUND, TRIES, UNSOUND, PASS_CUT, KEYS };
    static const char *const KEY[] = {"nets", "check-passes", "built", "refused-when-run", "meeting", "rests", "same-as-one-at-a-time", "passes-but-refused-or-meeting",
        "passes-and-rests", "passes-rests-and-same", "fails-yet-nothing-refused-or-meeting", "links", "neon-agrees", "scalar-agrees", "found", "tries",
        "active-where-the-check-said-never", "passes-and-cut-short"};
    unsigned long long t[WAYS][KEYS] = {{0}}, nets = 0, clash = 0, plain_built = 0, plain_links = 0, plain_over = 0, timed_of_clear = 0, placed_of_timed = 0, timed_and_placed = 0;
    unsigned long long timed_out = 0, timed_none = 0, placed_out = 0, placed_none = 0, timed_plain_links = 0, lost = 0; /* added after the frozen run */
    sg_runtime *neon = NULL, *scalar = NULL;
    if (sg_open(&scalar, SG_SCALAR)) return 1;
#ifdef __aarch64__
    if (sg_open(&neon, SG_NEON)) return 1;
#endif
    for (unsigned k = shard; k < NETS; k += shards) {
        end ref;
        int found[WAYS], fine = 0;
        unsigned links;
        net(k), nets++;
        const int rests = one_at_a_time(&ref), clear = check(0, 0);
        clash += !clear;
        for (unsigned i = 0; i < N.W; i++) N.w[i].d = 1;
        check((1u << N.W) - 1, 1);
        sg_program *p = build(1, &links);
        plain_built += !!p, sg_program_free(p);
        for (unsigned i = 0; i < N.W; i++) plain_links += T - 1;
        plain_over += N.W * (T - 1) > SG_WIRES;
        for (int way = 0; way < WAYS; way++) {
            unsigned long long *c = t[way];
            c[NETS_]++;
            found[way] = choose(way), c[TRIES] += tries;
            if (!found[way] && clear && way == TIMED) timed_out += tries > BUDGET, timed_none += tries <= BUDGET;
            if (!found[way] && clear && way == PLACED) placed_out += tries > BUDGET, placed_none += tries <= BUDGET;
            if (!found[way]) continue;
            if (way == TIMED) for (unsigned i = 0; i < N.W; i++) timed_plain_links += T - N.w[i].d;
            c[FOUND]++;
            const int pass = check((1u << N.W) - 1, 1);
            const end a = clocked();
            const int bad = a.kind == UNBUILT || a.kind == REFUSED || a.met, rest = a.kind == REST && !a.cut;
            const int same = rest && rests && !memcmp(a.state, ref.state, sizeof a.state) && !memcmp(a.exits, ref.exits, sizeof a.exits);
            c[PASS] += pass, c[BUILT] += a.kind != UNBUILT, c[RUNREF] += a.kind == REFUSED, c[MET] += a.met, c[RESTS] += rest, c[SAME] += same;
            c[PASS_BAD] += pass && bad, c[PASS_REST] += pass && rest, c[PASS_SAME] += pass && same, c[FAIL_FINE] += !pass && !bad, c[LINKS] += a.links;
            c[UNSOUND] += a.unsound, c[PASS_CUT] += pass && a.kind == REST && a.cut;
            if (way < PLACED) fine |= !bad;
            if (neon) c[NEON] += through(neon, &a);
            c[SCALAR] += through(scalar, &a);
        }
        lost += clear && !found[TIMED] && fine;
        timed_of_clear += clear && found[TIMED], timed_and_placed += found[TIMED] && found[PLACED], placed_of_timed += found[PLACED] && !found[TIMED];
    }
    for (int way = 0; way < WAYS; way++) {
        printf("way %s", WAY[way]);
        for (int key = 0; key < KEYS; key++) printf(" %s %llu", KEY[key], t[way][key]);
        printf("\n");
    }
    printf("all nets %llu inputs-clash %llu timed-found-of-the-rest %llu placed-and-timed %llu placed-not-timed %llu on-every-tick-built %llu on-every-tick-links %llu "
           "on-every-tick-over-the-link-limit %llu\n", nets, clash, timed_of_clear, timed_and_placed, placed_of_timed, plain_built, plain_links, plain_over);
    printf("added nets %llu timed-search-out-of-tries %llu timed-search-tried-everything %llu placed-search-out-of-tries %llu placed-search-tried-everything %llu "
           "timed-links-if-on-every-tick %llu no-timetable-yet-one-drawn-or-points-ran-with-nothing-refused-or-meeting %llu\n", nets, timed_out, timed_none, placed_out, placed_none,
           timed_plain_links, lost);
    sg_close(neon), sg_close(scalar);
    return 0;
}

static int dump(unsigned first, unsigned count) {
    for (unsigned k = first; k < first + count && k < NETS; k++)
        for (int way = 0; way < WAYS; way++) {
            unsigned drives = 0, links = 0;
            net(k);
            if (!choose(way)) continue;
            check((1u << N.W) - 1, 1);
            const end a = clocked();
            printf("case %u %s %d %u", k, WAY[way], T, N.G);
            for (unsigned g = 0; g < N.G; g++) printf(" %u %u %x", N.g[g].w, N.g[g].h, (unsigned)N.g[g].start);
            for (unsigned i = 0; i < N.I; i++) for (unsigned j = 0; j < N.in[i].count; j++) drives += N.in[i].first + j * N.in[i].spacing < T;
            printf(" %u", drives);
            for (unsigned i = 0; i < N.I; i++)
                for (unsigned j = 0; j < N.in[i].count; j++) if (N.in[i].first + j * N.in[i].spacing < T) printf(" %u %u", N.in[i].first + j * N.in[i].spacing, N.g[N.in[i].g].base + N.in[i].port);
            for (unsigned i = 0; i < N.W; i++) for (unsigned t = 0; t < T; t++) links += COULD[i][t];
            printf(" %u", links);
            for (unsigned i = 0; i < N.W; i++)
                for (unsigned t = 0; t < T; t++) if (COULD[i][t]) printf(" %u %u %u %u", t - N.w[i].d, N.g[N.w[i].sg].base + N.w[i].ss, t, N.g[N.w[i].dg].base + N.w[i].dp);
            printf(" %s", KIND[a.kind]);
            if (a.kind == REST) for (unsigned g = 0; g < N.G; g++) { printf(" %x", (unsigned)a.state[g]); for (unsigned e = 0; e < N.g[g].w + N.g[g].h; e++) printf(" %u", (unsigned)a.exits[g][e]); }
            printf("\n");
        }
    return 0;
}

static int show(unsigned k) {
    end ref;
    net(k);
    printf("net %u: %u grids, %u wires, %u inputs\n", k, N.G, N.W, N.I);
    for (unsigned g = 0; g < N.G; g++) printf("  grid %u: %u by %u at point (%u, %u, %u), starts %x\n", g, N.g[g].w, N.g[g].h, N.g[g].pt[0], N.g[g].pt[1], N.g[g].pt[2], (unsigned)N.g[g].start);
    for (unsigned i = 0; i < N.I; i++) printf("  input %u: grid %u port %u, %u pulses from tick %u every %u\n", i, N.in[i].g, N.in[i].port, N.in[i].count, N.in[i].first, N.in[i].spacing);
    const int found = choose(TIMED);
    for (unsigned i = 0; i < N.W; i++) printf("  wire %u: grid %u site %u to grid %u port %u, delay %u\n", i, N.w[i].sg, N.w[i].ss, N.w[i].dg, N.w[i].dp, found ? N.w[i].d : 0);
    if (!found) { printf("  no timetable found in %u tries\n", tries - 1); return 0; }
    const int pass = check((1u << N.W) - 1, 1);
    const end a = clocked();
    const int rests = one_at_a_time(&ref);
    printf("  timetable found in %u tries; check %s; %u links; %s%s%s; one at a time %s; %s\n", tries, pass ? "passes" : "fails", a.links, KIND[a.kind], a.met ? ", a meeting" : "",
           a.cut ? ", cut short" : "", rests ? "rests" : "does not rest",
           a.kind == REST && !a.cut && rests && !memcmp(a.state, ref.state, sizeof a.state) && !memcmp(a.exits, ref.exits, sizeof a.exits) ? "the same end" : "not compared or not the same");
    return 0;
}

static int text(unsigned k) {
    net(k);
    printf("ticks %d\n", T);
    for (unsigned i = 0; i < N.G; i++) printf("grid g%u %u %u start %x\n", i, N.g[i].w, N.g[i].h, (unsigned)N.g[i].start);
    for (unsigned i = 0; i < N.W; i++) printf("wire g%u.%u -> g%u.%u\n", N.w[i].sg, N.w[i].ss, N.w[i].dg, N.w[i].dp);
    for (unsigned i = 0; i < N.I; i++) printf("input g%u.%u at %u every %u times %u\n", N.in[i].g, N.in[i].port, N.in[i].first, N.in[i].spacing, N.in[i].count);
    return 0;
}
int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "text")) return text((unsigned)atoi(argv[2]));
    if (argc == 4 && !strcmp(argv[1], "run") && atoi(argv[3]) > 0) return run((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (argc == 4 && !strcmp(argv[1], "dump")) return dump((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (argc == 3 && !strcmp(argv[1], "show")) return show((unsigned)atoi(argv[2]));
    fprintf(stderr, "usage: layout run SHARD SHARDS | layout dump FIRST COUNT | layout show NET | layout text NET\n");
    return 2;
}
