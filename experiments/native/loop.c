/* For journal/native_loop.md: a grid with one wire from a site back to a port. Its own few lines apply the rule and the wire; the runtime
 * and a Python simulator check them.
 *
 *   loop one W H              one pulse, every state, port and wire: refused, rest or for ever; and whether the delay matters
 *   loop machine W H          every tame wire: one-to-one or not, cycle lengths, order of two pulses; LOOP_WIRES=1 lists each tame wire
 *                             (the list was added after the frozen run)
 *   loop train W H            8 pulses at every spacing, bare and with every wire, against one after another
 *   loop witness W H N        one-pulse cases through the runtime, all of them (N = 0) or N drawn; LOOP_BACKEND=scalar for scalar
 *   loop witness-train W H N  N drawn trains through the runtime
 *   loop dump W H N           N drawn cases, one pulse and trains, in words, for loop.py
 *
 * Sites are numbered from the south-west, east along each row. Exits are numbered north first, west to east, then east, south to north. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXSITES = 9, MAXEDGE = 12, MAXSPACE = 16, COUNT = 8, REST = 0, FOREVER = 1, REFUSED = 2, PENDING = 3 };
static const char *const KIND[] = {"rest", "forever", "refused", "pending"};
static unsigned W, H, S, PORTS, port[MAXSITES];
static struct { unsigned on, src, dest, d; } WIRE;
static uint64_t rng;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }

typedef struct { uint32_t st, pend, q; } cfg; /* switches, pulses arriving, deliveries on the way: bit k is k ticks ahead */
typedef struct { int kind, met, fired; uint32_t state, exits[MAXEDGE]; unsigned ticks; unsigned long period; } end;

/* One tick. 1 if a delivery or a driven pulse is refused. */
static inline int step(cfg *c, uint32_t drive, int wired, end *r) {
    uint32_t in = drive, next = 0;
    if (c->q & 1) { if (in >> WIRE.dest & 1) return 1; in |= 1u << WIRE.dest; }
    c->q >>= 1;
    if (in & c->pend) return 1;
    const uint32_t here = c->pend | in;
    for (uint32_t u = here; u; u &= u - 1) {
        const unsigned s = (unsigned)__builtin_ctz(u), x = s % W, y = s / W;
        unsigned to = S;
        if (c->st >> s & 1) { if (x + 1 < W) to = s + 1; else r->exits[W + y]++; }
        else { if (y + 1 < H) to = s + W; else r->exits[x]++; }
        if (to < S) { if (next >> to & 1) r->met = 1; next |= 1u << to; }
    }
    if (wired && here >> WIRE.src & 1) c->q |= 1u << (WIRE.d - 1), r->fired = 1;
    c->st ^= here, c->pend = next;
    return 0;
}
/* count pulses into one port, spacing ticks apart, until the grid rests or its whole condition repeats. */
static end run(uint32_t st, unsigned p, unsigned count, unsigned spacing) {
    end r = {0};
    cfg c = {st, 0, 0}, saved = {0, 0, 0};
    const unsigned last = (count - 1) * spacing;
    unsigned long power = 1, lam = 0;
    unsigned t = 0;
    for (;; t++) {
        if (t > last) {
            if (!c.pend && !c.q) break;
            if (t == last + 1) saved = c;
            else {
                lam++;
                if (c.st == saved.st && c.pend == saved.pend && c.q == saved.q) { r.kind = FOREVER, r.period = lam; break; }
                if (lam == power) saved = c, power <<= 1, lam = 0;
            }
        }
        if (step(&c, t <= last && t % spacing == 0 ? 1u << p : 0, (int)WIRE.on, &r)) { r.kind = REFUSED; break; }
    }
    r.ticks = t, r.state = c.st;
    return r;
}
/* The same as a program of fixed length, as the runtime has it: a link only where its delivery is inside the program. */
static end cut(uint32_t st, unsigned p, unsigned count, unsigned spacing, unsigned ticks) {
    end r = {0};
    cfg c = {st, 0, 0};
    const unsigned last = (count - 1) * spacing;
    for (unsigned t = 0; t < ticks; t++)
        if (step(&c, t <= last && t % spacing == 0 ? 1u << p : 0, t + WIRE.d < ticks, &r)) { r.kind = REFUSED; return r; }
    r.kind = c.pend ? PENDING : REST, r.state = c.st;
    return r;
}
static int shape(const char *w, const char *h) {
    W = (unsigned)atoi(w), H = (unsigned)atoi(h), S = W * H, PORTS = 0;
    if (!(W == 1 || W == 2 || W == 3 || W == 6) || !H || S > MAXSITES) return 1;
    for (unsigned s = 0; s < S; s++) if (s % W == 0 || s / W == 0) port[PORTS++] = s;
    rng = 20261225u + 100 * W + H;
    return 0;
}
static int same(const end *a, const end *b) { return a->kind == b->kind && (a->kind != REST || (a->state == b->state && !memcmp(a->exits, b->exits, sizeof a->exits))); }
static unsigned left(const end *r) { unsigned n = 0; for (unsigned i = 0; i < W + H; i++) n += r->exits[i]; return n; }

static int one(void) {
    unsigned long long cases = 0, kinds[3] = {0}, met = 0, forever_other = 0, rest_self_fired = 0, groups = 0, compared = 0, disagree = 0;
    unsigned long long periods[65] = {0}, longer = 0;
    unsigned longest = 0;
    WIRE.on = 1;
    for (uint32_t st = 0; st < 1u << S; st++)
        for (unsigned i = 0; i < PORTS; i++)
            for (WIRE.src = 0; WIRE.src < S; WIRE.src++)
                for (unsigned j = 0; j < PORTS; j++) {
                    end first = {0};
                    unsigned clean = 0, differs = 0;
                    WIRE.dest = port[j];
                    for (WIRE.d = 1; WIRE.d <= W + H; WIRE.d++) {
                        const end r = run(st, port[i], 1, 1);
                        cases++, kinds[r.kind]++, met += r.met;
                        if (r.kind == FOREVER) { forever_other += WIRE.src != WIRE.dest; if (r.period <= 64) periods[r.period]++; else longer++; }
                        if (r.kind == REST) { rest_self_fired += WIRE.src == WIRE.dest && r.fired; if (r.ticks > longest) longest = r.ticks; }
                        if (r.kind == REFUSED || r.met) continue;
                        if (!clean++) first = r; else differs |= !same(&first, &r);
                    }
                    groups++, compared += clean > 1, disagree += differs;
                }
    printf("one %ux%u cases %llu rest %llu forever %llu refused %llu arrive-together %llu forever-source-not-destination %llu rest-though-self-wire-fired %llu longest-rest %u\n",
           W, H, cases, kinds[REST], kinds[FOREVER], kinds[REFUSED], met, forever_other, rest_self_fired, longest);
    printf("periods %ux%u", W, H);
    for (unsigned k = 1; k <= 64; k++) if (periods[k]) printf(" %u:%llu", k, periods[k]);
    printf(" longer %llu\n", longer);
    printf("delay %ux%u groups %llu with-two-or-more-clean %llu disagree %llu\n", W, H, groups, compared, disagree);
    return 0;
}

static int machine(void) {
    const uint32_t states = 1u << S;
    uint32_t *map = malloc(PORTS * states * sizeof *map);
    uint8_t (*ex)[MAXEDGE] = malloc(PORTS * states * sizeof *ex), *mark = malloc(states);
    unsigned long long wires = 0, tame = 0, reversible = 0, tame_ports = 0, ports_not = 0, cycles = 0, odd = 0, recurrent = 0, order = 0, sd = 0, ed = 0;
    uint64_t lengths = 0;
    unsigned shown = 0;
    if (!map || !ex || !mark) return 1;
    WIRE.on = 1;
    for (WIRE.src = 0; WIRE.src < S; WIRE.src++)
        for (unsigned j = 0; j < PORTS; j++)
            for (WIRE.d = 1; WIRE.d <= W + H; WIRE.d++) {
                int ok = 1, all = 1;
                unsigned bad = 0;
                WIRE.dest = port[j], wires++;
                for (unsigned i = 0; ok && i < PORTS; i++)
                    for (uint32_t st = 0; ok && st < states; st++) {
                        const end r = run(st, port[i], 1, 1);
                        if (r.kind != REST || r.met) ok = 0;
                        map[i * states + st] = r.state;
                        for (unsigned e = 0; e < MAXEDGE; e++) ex[i * states + st][e] = (uint8_t)r.exits[e];
                    }
                if (!ok) continue;
                tame++;
                for (unsigned i = 0; i < PORTS; i++) {
                    const uint32_t *m = map + i * states;
                    uint32_t images = 0;
                    memset(mark, 0, states);
                    for (uint32_t st = 0; st < states; st++) images += !mark[m[st]], mark[m[st]] = 1;
                    tame_ports++;
                    if (images != states) all = 0, ports_not++, bad++;
                    memset(mark, 0, states);
                    for (uint32_t st = 0; st < states; st++) {
                        uint32_t at = st;
                        if (mark[st]) continue;
                        while (!mark[at]) mark[at] = 1, at = m[at];
                        if (mark[at] == 1) {
                            unsigned long long len = 0;
                            uint32_t c = at;
                            do len++, c = m[c]; while (c != at);
                            cycles++, recurrent += len;
                            if (len < 64) lengths |= 1ull << len;
                            if (len & (len - 1)) {
                                odd++;
                                if (shown++ < 3) printf("example %ux%u source %u destination %u delay %u port %u cycle %llu\n", W, H, WIRE.src, WIRE.dest, WIRE.d, port[i], len);
                            }
                        }
                        for (at = st; mark[at] == 1; at = m[at]) mark[at] = 2;
                    }
                }
                reversible += all;
                if (getenv("LOOP_WIRES")) printf("wire %ux%u source %u destination %u delay %u ports-not-one-to-one %u of %u\n", W, H, WIRE.src, WIRE.dest, WIRE.d, bad, PORTS);
                for (unsigned a = 0; a < PORTS; a++)
                    for (unsigned b = a + 1; b < PORTS; b++)
                        for (uint32_t st = 0; st < states; st++) {
                            const uint32_t ma = map[a * states + st], mb = map[b * states + st];
                            int differ = 0;
                            for (unsigned e = 0; e < MAXEDGE; e++)
                                differ |= ex[a * states + st][e] + ex[b * states + ma][e] != ex[b * states + st][e] + ex[a * states + mb][e];
                            order++, sd += map[b * states + ma] != map[a * states + mb], ed += differ;
                        }
            }
    printf("machine %ux%u wires %llu tame %llu tame-one-to-one-at-every-port %llu tame-ports %llu not-one-to-one %llu states-at-tame-ports %llu recurrent %llu cycles %llu "
           "not-a-power-of-two %llu order-cases %llu state-differs %llu exits-differ %llu lengths", W, H, wires, tame, reversible, tame_ports, ports_not,
           tame_ports * states, recurrent, cycles, odd, order, sd, ed);
    for (unsigned k = 1; k < 64; k++) if (lengths >> k & 1) printf(" %u", k);
    printf("\n");
    free(map), free(ex), free(mark);
    return 0;
}

static int train(void) {
    unsigned long long t[2][9] = {{0}}, by[2][MAXSPACE][3] = {{{0}}}, groups[2] = {0}, depends[2] = {0}, fewer[2] = {0}, more[2] = {0};
    const unsigned spaces = W + H + 2;
    for (int wired = 0; wired < 2; wired++)
        for (WIRE.src = 0; WIRE.src < (wired ? S : 1); WIRE.src++)
            for (unsigned j = 0; j < (wired ? PORTS : 1); j++)
                for (WIRE.d = 1; WIRE.d <= (wired ? W + H : 1); WIRE.d++) {
                    WIRE.on = (unsigned)wired, WIRE.dest = port[j];
                    for (uint32_t st = 0; st < 1u << S; st++)
                        for (unsigned i = 0; i < PORTS; i++) {
                            end ref = {0};
                            int have = 1;
                            unsigned lo = ~0u, hi = 0;
                            uint32_t at = st;
                            if (wired && port[i] == WIRE.dest) continue;
                            for (unsigned k = 0; have && k < COUNT; k++) {
                                const end r = run(at, port[i], 1, 1);
                                if (r.kind != REST || r.met) have = 0;
                                at = r.state;
                                for (unsigned e = 0; e < MAXEDGE; e++) ref.exits[e] += r.exits[e];
                            }
                            ref.state = at;
                            for (unsigned sp = 1; sp <= spaces; sp++) {
                                const end r = run(st, port[i], COUNT, sp);
                                t[wired][0]++, t[wired][1 + r.kind]++;
                                if (r.kind != REST) continue;
                                const unsigned n = left(&r);
                                by[wired][sp][0]++, by[wired][sp][1] += n, by[wired][sp][2] += r.met;
                                if (n < lo) lo = n;
                                if (n > hi) hi = n;
                                t[wired][4] += r.met;
                                if (r.met) { if (have) fewer[wired] += n < left(&ref), more[wired] += n > left(&ref); continue; }
                                t[wired][5]++;
                                if (have) t[wired][6]++, t[wired][7] += same(&r, &ref);
                            }
                            groups[wired]++, depends[wired] += hi > lo;
                        }
                }
    for (int wired = 0; wired < 2; wired++) {
        printf("train %ux%u %s cases %llu rest %llu forever %llu refused %llu rest-arrive-together %llu rest-apart %llu of-them-with-a-reference %llu same-as-one-after-another %llu "
               "groups %llu leaving-depends-on-spacing %llu together-fewer-leave %llu together-more-leave %llu\n", W, H, wired ? "wired" : "bare", t[wired][0], t[wired][1],
               t[wired][2], t[wired][3], t[wired][4], t[wired][5], t[wired][6], t[wired][7], groups[wired], depends[wired], fewer[wired], more[wired]);
        printf("spacing %ux%u %s", W, H, wired ? "wired" : "bare");
        for (unsigned sp = 1; sp <= spaces; sp++) printf(" %u:%llu/%llu/%llu", sp, by[wired][sp][0], by[wired][sp][1], by[wired][sp][2]);
        printf("\n");
    }
    return 0;
}

/* The same program through the runtime: 0 if it says what the tool says. */
static int by_runtime(sg_runtime *rt, uint32_t st, unsigned p, unsigned count, unsigned spacing, unsigned ticks, const end *a) {
    static sg_step trace[SG_TICKS];
    const sg_plane first = {{st}};
    sg_program *prog = sg_program_new(ticks);
    end r = {0};
    sg_error rc = prog ? SG_OK : SG_LIMIT;
    if (!rc) rc = sg_grid(prog, W, H);
    for (unsigned k = 0; !rc && k < count; k++) rc = sg_drive(prog, k * spacing, p);
    for (unsigned t = 0; !rc && t + WIRE.d < ticks; t++) rc = sg_wire(prog, t, WIRE.src, t + WIRE.d, WIRE.dest);
    if (rc) { sg_program_free(prog); return 1; }
    rc = sg_execute(rt, prog, &first, trace, SG_TICKS, NULL);
    sg_program_free(prog);
    if (rc == SG_COLLISION) return a->kind != REFUSED;
    if (rc == SG_PENDING) return a->kind != PENDING;
    if (rc || a->kind != REST) return 1;
    uint32_t before = st;
    for (unsigned t = 0; t < ticks; t++) {
        for (uint32_t u = (uint32_t)trace[t].active.w[0]; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u), x = s % W, y = s / W;
            if (before >> s & 1) { if (x + 1 == W) r.exits[W + y]++; } else if (y + 1 == H) r.exits[x]++;
        }
        before = (uint32_t)trace[t].bits.w[0];
    }
    return before != a->state || memcmp(r.exits, a->exits, sizeof r.exits);
}
static int witness(const char *count, int trains, int dump) {
    const unsigned long long n = strtoull(count, NULL, 10);
    const char *name = getenv("LOOP_BACKEND");
    sg_runtime *rt = NULL;
    unsigned long long cases = 0, agree = 0, full[3] = {0}, as_cut[4] = {0}, skipped = 0;
#ifdef __aarch64__
    const sg_backend backend = name && !strcmp(name, "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
#endif
    if (!dump && sg_open(&rt, backend)) return 1;
    WIRE.on = 1;
#define CASE(st, p, count_, spacing_) do { \
        const end whole = run(st, p, count_, spacing_); \
        const unsigned ticks = whole.kind == REST ? whole.ticks + WIRE.d + 2 : whole.kind == REFUSED ? (whole.ticks > ((count_) - 1) * (spacing_) ? whole.ticks : ((count_) - 1) * (spacing_)) + 2 : ((count_) - 1) * (spacing_) + 64; \
        if (ticks > 600) { skipped++; break; } \
        const end a = cut(st, p, count_, spacing_, ticks); \
        cases++, full[whole.kind]++, as_cut[a.kind]++; \
        if (!dump) agree += !by_runtime(rt, st, p, count_, spacing_, ticks, &a); \
        else { \
            printf("case %u %u %x %u %u %u %u %u %u %u %s %x", W, H, (unsigned)(st), p, count_, spacing_, WIRE.src, WIRE.dest, WIRE.d, ticks, KIND[a.kind], (unsigned)a.state); \
            for (unsigned x_ = 0; x_ < W + H; x_++) printf(" %u", (unsigned)a.exits[x_]); \
            printf("\n"); \
        } \
    } while (0)
    if (!n && !trains) {
        for (uint32_t st = 0; st < 1u << S; st++)
            for (unsigned i = 0; i < PORTS; i++)
                for (WIRE.src = 0; WIRE.src < S; WIRE.src++)
                    for (unsigned j = 0; j < PORTS; j++)
                        for (WIRE.d = 1; WIRE.d <= W + H; WIRE.d++) { WIRE.dest = port[j]; CASE(st, port[i], 1u, 1u); }
    } else
        for (unsigned long long k = 0; k < n; k++) {
            const uint32_t st = (uint32_t)(draw() & ((1u << S) - 1));
            const unsigned p = port[draw() % PORTS], sp = 1 + (unsigned)(draw() % (W + H + 2));
            const int as_train = trains == 1 || (trains == 2 && (k & 1));
            WIRE.src = (unsigned)(draw() % S), WIRE.dest = port[draw() % PORTS], WIRE.d = 1 + (unsigned)(draw() % (W + H));
            if (as_train && p == WIRE.dest) continue;
            if (as_train) CASE(st, p, (unsigned)COUNT, sp); else CASE(st, p, 1u, 1u);
        }
#undef CASE
    if (!dump) printf("witness %ux%u %s %s %s cases %llu whole-rest %llu whole-forever %llu whole-refused %llu as-a-program-rest %llu pending %llu refused %llu agree %llu skipped %llu\n",
                      W, H, trains ? "trains" : "one", backend == SG_SCALAR ? "scalar" : "neon", n ? "drawn" : "every", cases, full[REST], full[FOREVER], full[REFUSED],
                      as_cut[REST], as_cut[PENDING], as_cut[REFUSED], agree, skipped);
    sg_close(rt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 4 || shape(argv[2], argv[3])) { fprintf(stderr, "usage: loop one|machine|train W H | loop witness|witness-train|dump W H N\n"); return 2; }
    if (!strcmp(argv[1], "one") && argc == 4) return one();
    if (!strcmp(argv[1], "machine") && argc == 4) return machine();
    if (!strcmp(argv[1], "train") && argc == 4 && S <= 6) return train();
    if (!strcmp(argv[1], "witness") && argc == 5) return witness(argv[4], 0, 0);
    if (!strcmp(argv[1], "witness-train") && argc == 5 && S <= 6) return witness(argv[4], 1, 0);
    if (!strcmp(argv[1], "dump") && argc == 5) return witness(argv[4], S <= 6 ? 2 : 0, 1);
    return 2;
}
