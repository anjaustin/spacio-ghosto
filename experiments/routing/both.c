/* Search B of journal/routing.md: router frames with both a "yes" and a "no"
 * site, then pairs of memory lesson frames whose differing pulses enter
 * through routing links from the matching rail.
 *
 *   both LAYOUT CLEAR0 SET1 MAXP     writes composite.txt
 *   both LAYOUT CLEAR0 SET1 input    journal/closed_loop.md: the router teaches
 *                                    itself; the input's own pulse gives "yes"
 *                                    (site 1, tick 0) and "no" (site 1, tick 4),
 *                                    the lesson runs in the router from tick 12
 *   both LAYOUT CLEAR0 SET1 inverter the follow-up: the gate as router, its
 *                                    "yes" at site 8 on tick 6, and a "no" at
 *                                    site 19 on tick 9 from the inverter
 *                                    rectangle (sites 18 and 19)
 *
 * The router keeps the gate's input: a pulse at site 1 on tick 4 (input 0)
 * or tick 0 (input 1), plus at most MAXP other pulses in 12 ticks. */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 3, T = 12, NP = 5, SLOTS = NP * T, KEY0 = 4 * NP + 1, KEY1 = 0 * NP + 1, NTH = 10, MAXC = 16 };
static const unsigned ports[NP] = {0, 1, 2, 3, 6};
static const uint32_t FULL = 0x1FF, EAST = 0xDB, NORTH = 0x3F;
static uint32_t base;
static unsigned site[2], MAXP;

typedef struct { unsigned t, i, u, j; } link_t;
/* The reference simulator of experiments/links/links.c. */
static int run_links(uint32_t bits, const uint32_t finj[T], const link_t *lk, unsigned n, uint32_t *out,
                     uint32_t *occ) {
    uint32_t inj[T];
    memcpy(inj, finj, sizeof inj);
    uint32_t pulses = 0;
    for (unsigned t = 0; t < T; t++) {
        if (pulses & inj[t]) return 0;
        uint32_t a = pulses | inj[t];
        if (occ) occ[t] = a;
        uint32_t east = (a & bits & EAST) << 1, north = (a & ~bits & NORTH) << W;
        bits ^= a;
        pulses = (east | north) & FULL;
        for (unsigned k = 0; k < n; k++)
            if (lk[k].t == t && (a >> lk[k].i & 1)) inj[lk[k].u] |= 1u << lk[k].j;
    }
    if (pulses) return 0;
    *out = bits;
    return 1;
}
static uint32_t store(unsigned v) { return (v & 1) << site[0] | (v >> 1 & 1) << site[1]; }

/* Router frames. For each pair (earliest yes tick, earliest no tick), the first frame found. */
typedef struct { int have; uint64_t f; unsigned ys, ns; unsigned long long n; } railcell;
typedef struct { unsigned id; railcell cell[T][T]; unsigned long long by_p[9], restoring, yes_only, no_only; int gate_seen, gate_yes68, gate_no; } rjob;
/* Control, added after search B found nothing: the gate's own frame, without its key. */
static const uint64_t GATE = 1ull << 8 | 1ull << 10 | 1ull << 30 | 1ull << 37 | 1ull << 49;
static uint64_t slotmask_skip(uint64_t m) { return m; }

static void rails_frame(rjob *J, uint64_t m) {
    uint32_t finj[T] = {0};
    for (uint64_t r = m; r; r &= r - 1) {
        unsigned b = (unsigned)__builtin_ctzll(r);
        finj[b / NP] |= 1u << ports[b % NP];
    }
    uint32_t yes[T], no[T];
    for (unsigned t = 0; t < T; t++) yes[t] = no[t] = FULL;
    for (unsigned a = 0; a < 2; a++) {
        uint32_t inj[T];
        memcpy(inj, finj, sizeof inj);
        unsigned key = a ? KEY1 : KEY0;
        inj[key / NP] |= 1u << ports[key % NP];
        for (unsigned v = 0; v < 4; v++) {
            uint32_t occ[T], out;
            if (!run_links(base | store(v), inj, NULL, 0, &out, occ) || out != (base | store(v))) return;
            unsigned ans = v >> a & 1;
            for (unsigned t = 0; t < T; t++) {
                yes[t] &= ans ? occ[t] : ~occ[t];
                no[t] &= ans ? ~occ[t] : occ[t];
            }
        }
    }
    J->restoring++;
    int ty = -1, tn = -1;
    for (unsigned t = 0; t < T; t++) {
        if (ty < 0 && (yes[t] & FULL)) ty = (int)t;
        if (tn < 0 && (no[t] & FULL)) tn = (int)t;
    }
    if (m == GATE) { J->gate_seen = 1; J->gate_yes68 = yes[6] >> 8 & 1; J->gate_no = tn >= 0; }
    J->yes_only += ty >= 0 && tn < 0;
    J->no_only += tn >= 0 && ty < 0;
    if (ty < 0 || tn < 0) return;
    J->by_p[__builtin_popcountll(m)]++;
    railcell *c = &J->cell[ty][tn];
    if (!c->have) {
        c->have = 1, c->f = m;
        c->ys = (unsigned)__builtin_ctz(yes[ty] & FULL), c->ns = (unsigned)__builtin_ctz(no[tn] & FULL);
    }
    c->n++;
}

/* Frames over the 58 slots other than the two key slots; thread J takes every NTH-th. */
static void *rails_work(void *arg) {
    rjob *J = arg;
    unsigned map[SLOTS], ns = 0;
    for (unsigned s = 0; s < SLOTS; s++) if (s != KEY0 && s != KEY1) map[ns++] = s;
    unsigned long long count = 0;
    for (unsigned k = 0; k <= MAXP; k++) {
        uint64_t m = k ? (1ull << k) - 1 : 0;
        for (;;) {
            if (count++ % NTH == J->id) {
                uint64_t f = 0;
                for (uint64_t r = m; r; r &= r - 1) f |= 1ull << map[__builtin_ctzll(r)];
                rails_frame(J, slotmask_skip(f));
            }
            if (!k) break;
            uint64_t low = m & -m, high = m + low;
            m = high | (((m ^ high) >> 2) / low);
            if (m >> ns) break;
        }
    }
    return NULL;
}

typedef struct { uint64_t f; link_t l; } sol;
static sol *load(const char *path, size_t *n) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); exit(2); }
    size_t cap = 1024;
    sol *s = malloc(cap * sizeof *s);
    unsigned li, lk;
    unsigned long long fm;
    *n = 0;
    while (fscanf(f, "%u %llx %x", &li, &fm, &lk) == 3) {
        if (*n == cap) s = realloc(s, (cap *= 2) * sizeof *s);
        s[(*n)++] = (sol){fm, {lk & 15, lk >> 4 & 15, lk >> 8 & 15, lk >> 12 & 15}};
    }
    fclose(f);
    return s;
}
static unsigned slot_of(unsigned tick, unsigned s) {
    for (unsigned p = 0; p < NP; p++) if (ports[p] == s) return tick * NP + p;
    return SLOTS;
}
static int meets(uint64_t f, const link_t *l, unsigned nl, int set1) {
    uint32_t inj[T] = {0};
    for (uint64_t r = f; r; r &= r - 1) {
        unsigned b = (unsigned)__builtin_ctzll(r);
        inj[b / NP] |= 1u << ports[b % NP];
    }
    for (unsigned v = 0; v < 4; v++) {
        uint32_t out;
        if (!run_links(base | store(v), inj, l, nl, &out, NULL) || out != (base | store(set1 ? v | 2 : v & 2))) return 0;
    }
    return 1;
}
static unsigned min_tick(uint64_t m) { return m ? (unsigned)__builtin_ctzll(m) / NP : T; }
static void put_pulses(FILE *o, const char *name, uint64_t m) {
    fprintf(o, "%s %u", name, (unsigned)__builtin_popcountll(m));
    for (; m; m &= m - 1) {
        unsigned b = (unsigned)__builtin_ctzll(m);
        fprintf(o, " %u %u", b / NP, ports[b % NP]);
    }
    fprintf(o, "\n");
}

int main(int argc, char **argv) {
    if (argc != 5) { fprintf(stderr, "usage: both LAYOUT CLEAR0 SET1 MAXP\n"); return 2; }
    FILE *lf = fopen(argv[1], "r");
    if (!lf || fscanf(lf, "%u %u %u", &base, &site[0], &site[1]) != 3) return 2;
    fclose(lf);
    int inverter = !strcmp(argv[4], "inverter"), input = !strcmp(argv[4], "input");
    MAXP = inverter || input ? 0 : (unsigned)atoi(argv[4]);
    if (MAXP > 8) return 2;

    rjob *jobs = calloc(NTH, sizeof *jobs);
    pthread_t th[NTH];
    for (unsigned i = 0; i < NTH && !inverter && !input; i++) { jobs[i].id = i; pthread_create(&th[i], NULL, rails_work, &jobs[i]); }
    for (unsigned i = 0; i < NTH && !inverter && !input; i++) pthread_join(th[i], NULL);
    unsigned long long restoring = 0, by_p[9] = {0}, yes_only = 0, no_only = 0;
    int gate_seen = 0, gate_yes68 = 0, gate_no = 0;
    railcell cell[T][T];
    memset(cell, 0, sizeof cell);
    for (unsigned i = 0; i < NTH; i++) {
        restoring += jobs[i].restoring;
        yes_only += jobs[i].yes_only, no_only += jobs[i].no_only;
        gate_seen |= jobs[i].gate_seen, gate_yes68 |= jobs[i].gate_yes68, gate_no |= jobs[i].gate_no;
        for (unsigned p = 0; p < 9; p++) by_p[p] += jobs[i].by_p[p];
        for (unsigned y = 0; y < T; y++)
            for (unsigned x = 0; x < T; x++) {
                railcell *c = &jobs[i].cell[y][x];
                if (!c->have) continue;
                /* The first in enumeration order: fewest pulses, then lowest index. */
                if (!cell[y][x].have || __builtin_popcountll(c->f) < __builtin_popcountll(cell[y][x].f) ||
                    (__builtin_popcountll(c->f) == __builtin_popcountll(cell[y][x].f) && c->f < cell[y][x].f)) {
                    unsigned long long keep = cell[y][x].n;
                    cell[y][x] = *c;
                    cell[y][x].n = keep;
                }
                cell[y][x].n += c->n;
            }
    }
    if (inverter) cell[6][9] = (railcell){1, GATE, 8, 19, 1};
    /* The input's own signals in the gate frame, checked from every router state. */
    unsigned input_clean = 0;
    if (input) {
        for (unsigned a = 0; a < 2; a++) {
            uint32_t inj[T] = {0};
            for (uint64_t r = GATE | 1ull << (a ? KEY1 : KEY0); r; r &= r - 1) {
                unsigned b = (unsigned)__builtin_ctzll(r);
                inj[b / NP] |= 1u << ports[b % NP];
            }
            for (unsigned v = 0; v < 4; v++) {
                uint32_t occ[T], out;
                if (run_links(base | store(v), inj, NULL, 0, &out, occ) && out == (base | store(v)) &&
                    (occ[0] >> 1 & 1) == a && (occ[4] >> 1 & 1) == 1 - a)
                    input_clean++;
            }
        }
        cell[0][4] = (railcell){1, GATE, 1, 1, 1};
    }
    printf("{\n  \"layout\": [%u, %u, %u], \"router_max_other_pulses\": %u, \"inverter\": %s,\n", base, site[0], site[1],
           MAXP, inverter ? "true" : "false");
    if (input) printf("  \"input_signals_clean\": \"%u/8\",\n", input_clean);
    printf("  \"control\": {\"gate_frame_restoring\": %s, \"gate_yes_at_6_8\": %s, \"gate_has_no_rail\": %s, "
           "\"frames_with_yes_only\": %llu, \"frames_with_no_only\": %llu},\n",
           gate_seen ? "true" : "false", gate_yes68 ? "true" : "false", gate_no ? "true" : "false", yes_only, no_only);
    printf("  \"router_frames_restoring\": %llu, \"router_frames_with_both_rails_by_pulses\": [", restoring);
    for (unsigned p = 0; p <= MAXP; p++) printf("%s%llu", p ? ", " : "", by_p[p]);
    printf("],\n");

    /* Memory pairs: shared pulses fixed, the rest routed; both lesson links present. */
    size_t n0, n1;
    sol *C = load(argv[2], &n0), *S = load(argv[3], &n1);
    unsigned long long pairs = 0, by_cost[MAXC + 1][3];
    memset(by_cost, 0, sizeof by_cost);
    int have = 0;
    unsigned bc = 0, bticks = 0, broute = 0, by = 0, bx = 0, bnl = 0;
    sol bC, bS;
    for (size_t x = 0; x < n0; x++)
        for (size_t y = 0; y < n1; y++) {
            link_t l[2] = {C[x].l, S[y].l};
            int one = !memcmp(&l[0], &l[1], sizeof l[0]);
            unsigned d0 = slot_of(l[0].u, l[0].j), d1 = slot_of(l[1].u, l[1].j);
            uint64_t all = C[x].f | S[y].f;
            if ((all >> d0 & 1) || (all >> d1 & 1) || (!one && d0 == d1)) continue;
            unsigned nl = one ? 1 : 2;
            if (!meets(C[x].f, l, nl, 0) || !meets(S[y].f, l, nl, 1)) continue;
            pairs++;
            uint64_t onlyC = C[x].f & ~S[y].f, onlyS = S[y].f & ~C[x].f;
            unsigned cost = (unsigned)__builtin_popcountll(onlyC) + (unsigned)__builtin_popcountll(onlyS);
            by_cost[cost][nl]++;
            /* Route (i): no-rail drives onlyC, yes-rail onlyS. Route (ii): the reverse. */
            for (unsigned r = 0; r < (input ? 1u : 2u); r++)
                for (unsigned ty = 0; ty < T; ty++)
                    for (unsigned tn = 0; tn < T; tn++) {
                        if (!cell[ty][tn].have) continue;
                        uint64_t viaN = r ? onlyS : onlyC, viaY = r ? onlyC : onlyS;
                        int dn = viaN ? (int)tn + 1 - (int)min_tick(viaN) : 0;
                        int dy = viaY ? (int)ty + 1 - (int)min_tick(viaY) : 0;
                        unsigned delta = (unsigned)(dn > dy ? (dn > 0 ? dn : 0) : (dy > 0 ? dy : 0));
                        if (input) delta = T; /* after the read, in the same rectangle */
                        unsigned ticks = delta + T;
                        if (!have || cost < bc || (cost == bc && ticks < bticks)) {
                            have = 1, bc = cost, bticks = ticks, broute = r, by = ty, bx = tn, bC = C[x], bS = S[y], bnl = nl;
                        }
                    }
        }
    printf("  \"memory_pairs_valid\": %llu, \"memory_pairs_by_routing_links\": {", pairs);
    int first = 1;
    for (unsigned c = 0; c <= MAXC; c++)
        for (unsigned nl = 1; nl <= 2; nl++)
            if (by_cost[c][nl]) {
                printf("%s\"%u routed, %u lesson link%s\": %llu", first ? "" : ", ", c, nl, nl > 1 ? "s" : "", by_cost[c][nl]);
                first = 0;
            }
    printf("},\n");
    FILE *o = fopen("composite.txt", "w");
    if (!o) return 2;
    if (have) {
        const railcell *rc = &cell[by][bx];
        uint64_t onlyC = bC.f & ~bS.f, onlyS = bS.f & ~bC.f;
        uint64_t viaN = broute ? onlyS : onlyC, viaY = broute ? onlyC : onlyS;
        int dn = viaN ? (int)bx + 1 - (int)min_tick(viaN) : 0, dy = viaY ? (int)by + 1 - (int)min_tick(viaY) : 0;
        unsigned delta = (unsigned)(dn > dy ? (dn > 0 ? dn : 0) : (dy > 0 ? dy : 0));
        if (input) delta = T;
        fprintf(o, "layout %u %u %u\nroute %s\noffset %u\n", base, site[0], site[1], broute ? "ii" : "i", delta);
        if (input) fprintf(o, "target 0\nsource input\n");
        put_pulses(o, "router", rc->f);
        fprintf(o, "yes %u %u\nno %u %u\n", by, rc->ys, bx, rc->ns);
        if (inverter) fprintf(o, "inverter 7\n");
        put_pulses(o, "base", bC.f & bS.f);
        fprintf(o, "links %u %u %u %u %u", bnl, bC.l.t, bC.l.i, bC.l.u, bC.l.j);
        if (bnl == 2) fprintf(o, " %u %u %u %u", bS.l.t, bS.l.i, bS.l.u, bS.l.j);
        fprintf(o, "\n");
        put_pulses(o, "routed_yes", viaY);
        put_pulses(o, "routed_no", viaN);
        printf("  \"chosen\": {\"route\": \"%s\", \"routing_links\": %u, \"lesson_links\": %u, \"offset\": %u, \"ticks\": %u, "
               "\"router_other_pulses\": %u, \"router_frames_with_these_rail_ticks\": %llu},\n",
               broute ? "ii" : "i", bc, bnl, delta, bticks, (unsigned)__builtin_popcountll(rc->f), rc->n);
    }
    fclose(o);
    printf("  \"composite_found\": %s\n}\n", have ? "true" : "false");
    return 0;
}
