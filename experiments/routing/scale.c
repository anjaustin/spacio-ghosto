/* The complement search of journal/scaling.md. Two layout-2 memories act as
 * one four-key memory. In the rectangle not selected, the word's pulses
 * arrive with a complement from the other rectangle signal, which must make
 * them harmless.
 *
 *   scale LAYOUT CLEAR0 SET1     writes scale.txt
 *
 * Lesson complement B: B with K0, and B with K1, each return the rectangle
 * from all four states, with the pair's two lesson links present. Pairs are
 * the valid pairs with 4 routing links, in the order of experiments/routing/
 * both.c (the closed loop's pair is the first); B up to 4 pulses.
 * Query complement B': B' with the input pulse (site 1, tick 4 for 0 and 0 for
 * 1) returns the rectangle and keeps site 8 quiet on tick 6; up to 5 pulses. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 3, T = 12, NP = 5, SLOTS = NP * T, KEY0 = 4 * NP + 1, KEY1 = 0 * NP + 1, MAXB = 4, MAXQ = 5 };
static const unsigned ports[NP] = {0, 1, 2, 3, 6};
static const uint32_t FULL = 0x1FF, EAST = 0xDB, NORTH = 0x3F;
static uint32_t base;
static unsigned site[2];
static const uint64_t GATE = 1ull << 8 | 1ull << 10 | 1ull << 30 | 1ull << 37 | 1ull << 49;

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

static void inject(uint64_t f, uint32_t inj[T]) {
    memset(inj, 0, T * sizeof *inj);
    for (; f; f &= f - 1) {
        unsigned b = (unsigned)__builtin_ctzll(f);
        inj[b / NP] |= 1u << ports[b % NP];
    }
}
static int returns(uint64_t f, const link_t *l, unsigned nl, int quiet_probe) {
    uint32_t inj[T], out, occ[T];
    inject(f, inj);
    for (unsigned v = 0; v < 4; v++) {
        if (!run_links(base | store(v), inj, l, nl, &out, occ) || out != (base | store(v))) return 0;
        if (quiet_probe && (occ[6] >> 8 & 1)) return 0;
    }
    return 1;
}

/* Every subset of the free slots with k pulses, in order of the subset's bits. */
typedef int (*test_fn)(uint64_t b, const void *ctx);
static unsigned long long subsets(uint64_t freem, unsigned k, test_fn ok, const void *ctx, uint64_t *first) {
    unsigned map[SLOTS], ns = 0;
    for (unsigned s = 0; s < SLOTS; s++) if (freem >> s & 1) map[ns++] = s;
    unsigned long long n = 0;
    if (k > ns) return 0;
    uint64_t m = k ? (1ull << k) - 1 : 0;
    for (;;) {
        uint64_t f = 0;
        for (uint64_t r = m; r; r &= r - 1) f |= 1ull << map[__builtin_ctzll(r)];
        if (ok(f, ctx)) { if (!n) *first = f; n++; }
        if (!k) break;
        uint64_t low = m & -m, high = m + low;
        m = high | (((m ^ high) >> 2) / low);
        if (m >> ns) break;
    }
    return n;
}
typedef struct { uint64_t k0, k1; link_t l[2]; } lctx;
static int lesson_ok(uint64_t b, const void *c) {
    const lctx *x = c;
    return returns(b | x->k0, x->l, 2, 0) && returns(b | x->k1, x->l, 2, 0);
}
static int query_ok(uint64_t b, const void *c) {
    (void)c;
    return returns(b | 1ull << KEY0, NULL, 0, 1) && returns(b | 1ull << KEY1, NULL, 0, 1);
}
static void put_pulses(FILE *o, const char *name, uint64_t m) {
    fprintf(o, "%s %u", name, (unsigned)__builtin_popcountll(m));
    for (; m; m &= m - 1) {
        unsigned b = (unsigned)__builtin_ctzll(m);
        fprintf(o, " %u %u", b / NP, ports[b % NP]);
    }
    fprintf(o, "\n");
}

int main(int argc, char **argv) {
    if (argc != 4) { fprintf(stderr, "usage: scale LAYOUT CLEAR0 SET1\n"); return 2; }
    FILE *lf = fopen(argv[1], "r");
    if (!lf || fscanf(lf, "%u %u %u", &base, &site[0], &site[1]) != 3) return 2;
    fclose(lf);

    /* Prediction 1: the input's signals in the gate frame. */
    unsigned clean = 0;
    for (unsigned a = 0; a < 2; a++) {
        uint32_t inj[T], occ[T], out;
        inject(GATE | 1ull << (a ? KEY1 : KEY0), inj);
        for (unsigned v = 0; v < 4; v++)
            clean += run_links(base | store(v), inj, NULL, 0, &out, occ) && out == (base | store(v)) &&
                     (occ[0] >> 1 & 1) == a && (occ[4] >> 1 & 1) == 1 - a;
    }

    /* Query complement: free slots are all but the gate's five and both input slots. */
    uint64_t qfree = ((1ull << SLOTS) - 1) & ~GATE & ~(1ull << KEY0) & ~(1ull << KEY1), qbest = 0;
    unsigned long long qn[MAXQ + 1] = {0};
    int qhave = -1;
    for (unsigned k = 0; k <= MAXQ; k++) {
        uint64_t f = 0;
        qn[k] = subsets(qfree, k, query_ok, NULL, &f);
        if (qn[k] && qhave < 0) qhave = (int)k, qbest = f;
    }

    /* Lesson complement over the valid pairs with 4 routing links, in both.c's order. */
    size_t n0, n1;
    sol *C = load(argv[2], &n0), *S = load(argv[3], &n1);
    unsigned long long pairs4 = 0, searched = 0, first_pair_n[MAXB + 1] = {0};
    int lhave = -1;
    unsigned long long chosen_index = 0;
    lctx best;
    uint64_t bbest = 0, shared = 0;
    for (size_t x = 0; x < n0 && lhave < 0; x++)
        for (size_t y = 0; y < n1 && lhave < 0; y++) {
            link_t l[2] = {C[x].l, S[y].l};
            int one = !memcmp(&l[0], &l[1], sizeof l[0]);
            unsigned d0 = slot_of(l[0].u, l[0].j), d1 = slot_of(l[1].u, l[1].j);
            uint64_t all = C[x].f | S[y].f;
            if ((all >> d0 & 1) || (all >> d1 & 1) || one || d0 == d1) continue;
            if (!meets(C[x].f, l, 2, 0) || !meets(S[y].f, l, 2, 1)) continue;
            uint64_t onlyC = C[x].f & ~S[y].f, onlyS = S[y].f & ~C[x].f;
            if (__builtin_popcountll(onlyC) + __builtin_popcountll(onlyS) != 4) continue;
            pairs4++;
            lctx c = {onlyC, onlyS, {l[0], l[1]}};
            uint64_t lfree = ((1ull << SLOTS) - 1) & ~all & ~(1ull << d0) & ~(1ull << d1);
            searched++;
            for (unsigned k = 0; k <= MAXB; k++) {
                uint64_t f = 0;
                unsigned long long n = subsets(lfree, k, lesson_ok, &c, &f);
                if (searched == 1) first_pair_n[k] = n;
                if (n && lhave < 0) { lhave = (int)k, bbest = f, best = c, shared = C[x].f & S[y].f, chosen_index = pairs4; }
                if (lhave >= 0 && searched > 1) break;
            }
        }

    printf("{\n  \"layout\": [%u, %u, %u],\n", base, site[0], site[1]);
    printf("  \"input_signals_clean\": \"%u/8\",\n", clean);
    printf("  \"query_complements_by_pulses\": [");
    for (unsigned k = 0; k <= MAXQ; k++) printf("%s%llu", k ? ", " : "", qn[k]);
    printf("],\n  \"query_complement_pulses\": %d,\n", qhave);
    printf("  \"closed_loop_pair_lesson_complements_by_pulses\": [");
    for (unsigned k = 0; k <= MAXB; k++) printf("%s%llu", k ? ", " : "", first_pair_n[k]);
    printf("],\n  \"pairs_searched\": %llu, \"chosen_pair_index\": %llu, \"lesson_complement_pulses\": %d\n}\n",
           searched, chosen_index, lhave);
    if (lhave < 0 || qhave < 0) return 1;
    FILE *o = fopen("scale.txt", "w");
    if (!o) return 2;
    fprintf(o, "layout %u %u %u\n", base, site[0], site[1]);
    put_pulses(o, "gate", GATE);
    put_pulses(o, "shared", shared);
    put_pulses(o, "k0", best.k0);
    put_pulses(o, "k1", best.k1);
    fprintf(o, "links 2 %u %u %u %u %u %u %u %u\n", best.l[0].t, best.l[0].i, best.l[0].u, best.l[0].j, best.l[1].t,
            best.l[1].i, best.l[1].u, best.l[1].j);
    put_pulses(o, "lesson_complement", bbest);
    put_pulses(o, "query_complement", qbest);
    fclose(o);
    return 0;
}
