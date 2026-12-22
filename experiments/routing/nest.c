/* The search of journal/nesting.md: k address bits select one of 2^k
 * layout-2 cells. Each bit brings a cell X_b if it matches and Y_b if not.
 *
 *   nest SCALE K [CLEAR0 SET1]
 *
 * SCALE is the output of experiments/routing/scale.c. Prints counts as JSON
 * and writes nest-K.txt. With the two solution lists, a lesson pair without a
 * solution is followed by the first 200 pairs with 4 routing links, in the
 * order of scale.c, until one has a solution.
 *
 * Follow-ups of the journal, added after the frozen runs:
 *   nest SCALE K CLEAR0 SET1 all I N   every pair whose index is I mod N: its
 *       index, whether any split leaves both bits a part with a harmless
 *       set, whether it has a solution, and the solution's pulses and count
 *   NEST_LESSON_BOUND=B nest SCALE K   lesson complements of up to B pulses (at most 7)
 *   NEST_NO_LINKS=1 nest SCALE K       the lesson search with no lesson links in the cell
 *
 * K = 1 is a control added in the red-team pass: one bit is the search of scale.c. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 3, T = 12, NP = 5, SLOTS = NP * T, KEY0 = 4 * NP + 1, KEY1 = 0 * NP + 1, MAXK = 3 };
static const unsigned ports[NP] = {0, 1, 2, 3, 6};
static const uint32_t FULL = 0x1FF, EAST = 0xDB, NORTH = 0x3F;
static uint32_t base;
static unsigned site[2], K;

typedef struct { unsigned t, i, u, j; } link_t;
/* The reference simulator of experiments/links/links.c, as in scale.c. */
static int run_links(uint32_t bits, const uint32_t finj[T], const link_t *lk, unsigned n, uint32_t *out, uint32_t *occ) {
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
static void inject(uint64_t f, uint32_t inj[T]) {
    memset(inj, 0, T * sizeof *inj);
    for (; f; f &= f - 1) {
        unsigned b = (unsigned)__builtin_ctzll(f);
        inj[b / NP] |= 1u << ports[b % NP];
    }
}
static unsigned slot_of(unsigned tick, unsigned s) {
    for (unsigned p = 0; p < NP; p++) if (ports[p] == s) return tick * NP + p;
    return SLOTS;
}

/* One kind of operation: the pulses to split, the two word-dependent sets, the links. */
typedef struct { uint64_t z, kw[2], reserved; link_t l[2]; unsigned nl, quiet, bound, nz, zslot[8]; } kind;
static const kind *cur;
/* The cell returns from all four states (and keeps its probe quiet), for both w. */
static int harmless(uint64_t f) {
    for (unsigned w = 0; w < 2; w++) {
        uint32_t inj[T], out, occ[T];
        inject(f | cur->kw[w], inj);
        for (unsigned v = 0; v < 4; v++) {
            if (!run_links(base | store(v), inj, cur->l, cur->nl, &out, occ) || out != (base | store(v))) return 0;
            if (cur->quiet && (occ[6] >> 8 & 1)) return 0;
        }
    }
    return 1;
}

/* L[r][s]: the sets Y of s free slots with (Y and the pulses r of Z) harmless. */
typedef struct { uint64_t *y; size_t n, cap; } list;
static list L[32][8];
static unsigned freeslot[SLOTS], nfree;
static void fill(unsigned r, uint64_t rz, uint64_t y, unsigned size, unsigned from) {
    if (harmless(rz | y)) {
        list *x = &L[r][size];
        if (x->n == x->cap) x->y = realloc(x->y, (x->cap = x->cap ? 2 * x->cap : 256) * sizeof *x->y);
        x->y[x->n++] = y;
    }
    if (size == cur->bound) return;
    for (unsigned s = from; s < nfree; s++) fill(r, rz, y | 1ull << freeslot[s], size + 1, s + 1);
}
static uint64_t zset(unsigned r) {
    uint64_t m = 0;
    for (unsigned i = 0; i < cur->nz; i++) if (r >> i & 1) m |= 1ull << cur->zslot[i];
    return m;
}

typedef struct { int found; unsigned total, split; uint64_t x[MAXK], y[MAXK]; unsigned long long at_total, splits_with; } answer;
static void search(answer *a) {
    unsigned nsplit = 1;
    for (unsigned i = 0; i < cur->nz; i++) nsplit *= K;
    a->found = 0, a->at_total = a->splits_with = 0;
    for (unsigned total = 0; total <= K * cur->bound && !a->found; total++)
        for (unsigned sp = 0; sp < nsplit; sp++) {
            unsigned xr[MAXK] = {0}, d = sp;
            for (unsigned i = 0; i < cur->nz; i++, d /= K) xr[d % K] |= 1u << i;
            unsigned all = (1u << cur->nz) - 1;
            unsigned long long here = 0;
            if (K == 1) {
                /* One bit: X_0 is all of Z, and Y_0 alone must be harmless. The search of scale.c. */
                const list *l = &L[0][total];
                if (l->n && !a->found) a->found = 1, a->total = total, a->split = sp, a->x[0] = zset(all), a->y[0] = l->y[0];
                a->at_total += l->n, a->splits_with += l->n > 0;
                continue;
            }
            for (unsigned s0 = 0; s0 <= cur->bound && s0 <= total; s0++)
                for (unsigned s1 = 0; s1 <= cur->bound && s0 + s1 <= total; s1++) {
                    unsigned s2 = total - s0 - s1;
                    if (K == 2 ? s2 != 0 : s2 > cur->bound) continue;
                    const list *l0 = &L[all & ~xr[0]][s0], *l1 = &L[all & ~xr[1]][s1], *l2 = K == 3 ? &L[all & ~xr[2]][s2] : NULL;
                    for (size_t i = 0; i < l0->n; i++)
                        for (size_t j = 0; j < l1->n; j++) {
                            uint64_t y0 = l0->y[i], y1 = l1->y[j];
                            if (y0 & y1) continue;
                            if (!harmless(y0 | y1 | (K == 3 ? zset(xr[2]) : 0))) continue;
                            if (K == 2) {
                                if (!here++ && !a->found)
                                    a->found = 1, a->total = total, a->split = sp, a->x[0] = zset(xr[0]), a->x[1] = zset(xr[1]), a->y[0] = y0, a->y[1] = y1;
                                continue;
                            }
                            for (size_t m = 0; m < l2->n; m++) {
                                uint64_t y2 = l2->y[m];
                                if ((y2 & (y0 | y1)) || !harmless(y0 | y2 | zset(xr[1])) || !harmless(y1 | y2 | zset(xr[0])) ||
                                    !harmless(y0 | y1 | y2)) continue;
                                if (!here++ && !a->found) {
                                    a->found = 1, a->total = total, a->split = sp;
                                    for (unsigned b = 0; b < 3; b++) a->x[b] = zset(xr[b]);
                                    a->y[0] = y0, a->y[1] = y1, a->y[2] = y2;
                                }
                            }
                        }
                }
            a->at_total += here, a->splits_with += here > 0;
        }
}

typedef struct { unsigned n, t[16], s[16]; } pulses;
static int read_pulses(FILE *f, pulses *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > 16) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}
static uint64_t mask_of(const pulses *x) {
    uint64_t m = 0;
    for (unsigned k = 0; k < x->n; k++) m |= 1ull << slot_of(x->t[k], x->s[k]);
    return m;
}
static void put_pulses(FILE *o, const char *name, int b, uint64_t m) {
    if (b >= 0) fprintf(o, "%s%d %u", name, b, (unsigned)__builtin_popcountll(m));
    else fprintf(o, "%s %u", name, (unsigned)__builtin_popcountll(m));
    for (; m; m &= m - 1) {
        unsigned s = (unsigned)__builtin_ctzll(m);
        fprintf(o, " %u %u", s / NP, ports[s % NP]);
    }
    fprintf(o, "\n");
}
static void prepare(kind *kd) {
    cur = kd;
    kd->nz = 0;
    for (unsigned s = 0; s < SLOTS; s++) if (kd->z >> s & 1) kd->zslot[kd->nz++] = s;
    nfree = 0;
    for (unsigned s = 0; s < SLOTS; s++) if (!(kd->reserved >> s & 1)) freeslot[nfree++] = s;
    for (unsigned r = 0; r < 32; r++) for (unsigned z = 0; z < 8; z++) L[r][z].n = 0;
    for (unsigned r = 0; r < 1u << kd->nz; r++) fill(r, zset(r), 0, 0, 0);
}

typedef struct { uint64_t f; link_t l; } sol;
static sol *load(const char *path, size_t *n) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); exit(2); }
    size_t cap = 1024;
    sol *x = malloc(cap * sizeof *x);
    unsigned li, lk;
    unsigned long long fm;
    *n = 0;
    while (fscanf(f, "%u %llx %x", &li, &fm, &lk) == 3) {
        if (*n == cap) x = realloc(x, (cap *= 2) * sizeof *x);
        x[(*n)++] = (sol){fm, {lk & 15, lk >> 4 & 15, lk >> 8 & 15, lk >> 12 & 15}};
    }
    fclose(f);
    return x;
}
static int meets(uint64_t f, const link_t *l, unsigned nl, int set1) {
    uint32_t inj[T];
    inject(f, inj);
    for (unsigned v = 0; v < 4; v++) {
        uint32_t out;
        if (!run_links(base | store(v), inj, l, nl, &out, NULL) || out != (base | store(set1 ? v | 2 : v & 2))) return 0;
    }
    return 1;
}
/* The pairs of scale.c, in its order; returns the index of the first of the first 200 with a solution, or 0. */
static unsigned long long follow(const char *clear0, const char *set1, kind *kd, answer *a, unsigned long long *searched, int all, unsigned long long I, unsigned long long N) {
    size_t n0, n1;
    sol *C = load(clear0, &n0), *S = load(set1, &n1);
    unsigned long long pairs4 = 0;
    for (size_t x = 0; x < n0; x++)
        for (size_t y = 0; y < n1; y++) {
            link_t l[2] = {C[x].l, S[y].l};
            int one = !memcmp(&l[0], &l[1], sizeof l[0]);
            unsigned d0 = slot_of(l[0].u, l[0].j), d1 = slot_of(l[1].u, l[1].j);
            uint64_t both = C[x].f | S[y].f;
            if ((both >> d0 & 1) || (both >> d1 & 1) || one || d0 == d1) continue;
            if (!meets(C[x].f, l, 2, 0) || !meets(S[y].f, l, 2, 1)) continue;
            uint64_t onlyC = C[x].f & ~S[y].f, onlyS = S[y].f & ~C[x].f;
            if (__builtin_popcountll(onlyC) + __builtin_popcountll(onlyS) != 4) continue;
            if (++pairs4 > 200 && !all) return 0;
            if (all && pairs4 % N != I) continue;
            *kd = (kind){C[x].f & S[y].f, {onlyC, onlyS}, C[x].f | S[y].f | 1ull << d0 | 1ull << d1, {l[0], l[1]}, 2, 0, 4, 0, {0}};
            prepare(kd);
            search(a);
            if (all) {
                int cover = 0;
                for (unsigned r = 0; r < 1u << kd->nz; r++) {
                    unsigned other = ((1u << kd->nz) - 1) & ~r;
                    size_t n0 = 0, n1 = 0;
                    for (unsigned z = 0; z <= kd->bound; z++) n0 += L[r][z].n, n1 += L[other][z].n;
                    cover |= n0 && n1;
                }
                printf("%llu %d %d %u %llu\n", pairs4, cover, a->found, a->found ? a->total : 0, a->found ? a->at_total : 0);
                continue;
            }
            *searched = pairs4;
            if (a->found) return pairs4;
        }
    return 0;
}
static void run_kind(const char *name, kind *kd, answer *a) {
    cur = kd;
    kd->nz = 0;
    for (unsigned s = 0; s < SLOTS; s++) if (kd->z >> s & 1) kd->zslot[kd->nz++] = s;
    nfree = 0;
    for (unsigned s = 0; s < SLOTS; s++) if (!(kd->reserved >> s & 1)) freeslot[nfree++] = s;
    memset(L, 0, sizeof L);
    for (unsigned r = 0; r < 1u << kd->nz; r++) fill(r, zset(r), 0, 0, 0);
    printf("  \"%s\": {\"free_slots\": %u, \"bound\": %u,\n    \"harmless_with_part_of_the_split_by_pulses\": {", name, nfree, kd->bound);
    for (unsigned r = 0; r < 1u << kd->nz; r++) {
        printf("%s\"%u\": [", r ? ", " : "", r);
        for (unsigned s = 0; s <= kd->bound; s++) printf("%s%zu", s ? ", " : "", L[r][s].n);
        printf("]");
    }
    search(a);
    printf("},\n    \"found\": %s", a->found ? "true" : "false");
    if (a->found) printf(", \"complement_pulses\": %u, \"solutions_at_that_total\": %llu, \"splits_with_one\": %llu", a->total, a->at_total, a->splits_with);
    printf("}");
}

int main(int argc, char **argv) {
    if ((argc != 3 && argc != 5 && argc != 8) || (K = (unsigned)atoi(argv[2])) < 1 || K > 3) { fprintf(stderr, "usage: nest SCALE K [CLEAR0 SET1]\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    pulses gate, shared, k0, k1, skip;
    link_t lk[2];
    char word[24];
    unsigned nl;
    while (fscanf(f, "%23s", word) == 1) {
        int ok;
        if (!strcmp(word, "layout")) ok = fscanf(f, "%u %u %u", &base, &site[0], &site[1]) == 3;
        else if (!strcmp(word, "gate")) ok = read_pulses(f, &gate);
        else if (!strcmp(word, "shared")) ok = read_pulses(f, &shared);
        else if (!strcmp(word, "k0")) ok = read_pulses(f, &k0);
        else if (!strcmp(word, "k1")) ok = read_pulses(f, &k1);
        else if (!strcmp(word, "lesson_complement") || !strcmp(word, "query_complement")) ok = read_pulses(f, &skip);
        else if (!strcmp(word, "links"))
            ok = fscanf(f, "%u", &nl) == 1 && nl == 2 &&
                 fscanf(f, "%u %u %u %u %u %u %u %u", &lk[0].t, &lk[0].i, &lk[0].u, &lk[0].j, &lk[1].t, &lk[1].i, &lk[1].u, &lk[1].j) == 8;
        else ok = 0;
        if (!ok) { fprintf(stderr, "bad entry %s\n", word); return 2; }
    }
    fclose(f);
    kind lesson = {mask_of(&shared), {mask_of(&k0), mask_of(&k1)}, 0, {lk[0], lk[1]}, 2, 0, 4, 0, {0}};
    if (getenv("NEST_LESSON_BOUND")) lesson.bound = (unsigned)atoi(getenv("NEST_LESSON_BOUND"));
    if (lesson.bound > 7) return 2;
    if (getenv("NEST_NO_LINKS")) lesson.nl = 0; /* a diagnostic: the cell not selected without its lesson links */
    if (argc == 8) {
        answer a;
        unsigned long long searched = 0;
        follow(argv[3], argv[4], &lesson, &a, &searched, 1, strtoull(argv[6], NULL, 10), strtoull(argv[7], NULL, 10));
        return 0;
    }
    lesson.reserved = lesson.z | lesson.kw[0] | lesson.kw[1] | 1ull << slot_of(lk[0].u, lk[0].j) | 1ull << slot_of(lk[1].u, lk[1].j);
    kind query = {mask_of(&gate), {1ull << KEY0, 1ull << KEY1}, 0, {lk[0], lk[1]}, 0, 1, 5, 0, {0}};
    query.reserved = query.z | query.kw[0] | query.kw[1];
    answer la, qa;
    printf("{\n  \"address_bits\": %u,\n", K);
    run_kind("lesson", &lesson, &la);
    printf(",\n");
    if (!la.found && argc == 5) {
        unsigned long long searched = 0, at = follow(argv[3], argv[4], &lesson, &la, &searched, 0, 0, 1);
        printf("  \"lesson_pairs\": {\"searched\": %llu, \"chosen_pair_index\": %llu", searched, at);
        if (la.found) printf(", \"complement_pulses\": %u, \"solutions_at_that_total\": %llu, \"splits_with_one\": %llu", la.total, la.at_total, la.splits_with);
        printf("},\n");
    }
    run_kind("query", &query, &qa);
    printf("\n}\n");
    char path[32];
    snprintf(path, sizeof path, "nest-%u.txt", K);
    FILE *o = fopen(path, "w");
    if (!o) return 2;
    fprintf(o, "bits %u\nlayout %u %u %u\n", K, base, site[0], site[1]);
    put_pulses(o, "gate", -1, mask_of(&gate));
    if (la.found) {
        put_pulses(o, "k0", -1, lesson.kw[0]);
        put_pulses(o, "k1", -1, lesson.kw[1]);
        fprintf(o, "links 2 %u %u %u %u %u %u %u %u\n", lesson.l[0].t, lesson.l[0].i, lesson.l[0].u, lesson.l[0].j, lesson.l[1].t,
                lesson.l[1].i, lesson.l[1].u, lesson.l[1].j);
    }
    for (unsigned b = 0; b < K && la.found; b++) put_pulses(o, "lesson_x", (int)b, la.x[b]), put_pulses(o, "lesson_y", (int)b, la.y[b]);
    for (unsigned b = 0; b < K && qa.found; b++) put_pulses(o, "query_x", (int)b, qa.x[b]), put_pulses(o, "query_y", (int)b, qa.y[b]);
    fclose(o);
    return !(la.found && qa.found);
}
