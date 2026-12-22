/* The census of journal/logic_basis.md: which functions of two signals a
 * cell of at most 4 sites computes at one site and tick, returning to its
 * starting bits in all four cases.
 *
 *   basis [PULSES_NO_LINK PULSES_ONE_LINK]
 *
 * Prints the results as JSON and writes basis-gates.txt, the cheapest
 * candidate for each function, for the witnesses. The bounds default to the
 * frozen ones, 5 and 4.
 *
 *   basis replay GATES     the search's simulator on a gate file, in the lines of gates.py */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PT = 8, RUN = 12, NRECT = 7, NTH = 10 };
static unsigned MAXNOLINK = 5, MAXLINK = 4; /* the frozen bounds; the follow-up passes larger ones */
static const unsigned RW[NRECT] = {1, 2, 3, 1, 1, 1, 2}, RH[NRECT] = {1, 1, 1, 2, 3, 4, 2};
static const char *const FN[16] = {"0", "NOR", "a AND NOT b", "NOT b", "b AND NOT a", "NOT a", "XOR", "NAND",
                                   "AND", "XNOR", "a", "a OR NOT b", "b", "b OR NOT a", "OR", "1"};

typedef struct { uint8_t fixed[PT], a[PT], b[PT], pulses, haslink, lt, li, lu, lj, ot, os; } cand;
typedef struct {
    unsigned rect, w, h, n, bits0, nports, port[4];
    uint8_t eastm, northm;
    cand cur;
    /* [links][function]: fewest pulses, candidates at that count, the first of them. */
    unsigned minp[2][16];
    unsigned long long count[2][16], valid[2], valid_one_copy[2], nodes;
    cand first[2][16];
} job;

/* One case. Returns 1 if nothing collides; *coll is the tick of a collision. */
static int sim(const job *j, const cand *c, unsigned a, unsigned b, uint8_t act[RUN], uint8_t *end, uint8_t *left, unsigned *coll) {
    uint8_t inj[RUN] = {0}, bits = (uint8_t)j->bits0, pend = 0;
    for (unsigned t = 0; t < PT; t++) inj[t] = (uint8_t)(c->fixed[t] | (a ? c->a[t] : 0) | (b ? c->b[t] : 0));
    for (unsigned t = 0; t < RUN; t++) {
        if (pend & inj[t]) { *coll = t; return 0; }
        uint8_t x = pend | inj[t];
        act[t] = x;
        uint8_t e = (uint8_t)((x & bits & j->eastm) << 1), n = (uint8_t)((x & (uint8_t)~bits & j->northm) << j->w);
        bits ^= x;
        pend = e | n;
        if (c->haslink && c->lt == t && (x >> c->li & 1)) inj[c->lu] |= (uint8_t)(1u << c->lj);
    }
    *coll = 99, *end = bits, *left = pend;
    return 1;
}
static void record(job *j, const cand *c, uint8_t act[4][RUN]) {
    unsigned l = c->haslink, copies_a = 0, copies_b = 0;
    uint16_t seen = 0;
    j->valid[l]++;
    for (unsigned t = 0; t < PT; t++) copies_a += (unsigned)__builtin_popcount(c->a[t]), copies_b += (unsigned)__builtin_popcount(c->b[t]);
    j->valid_one_copy[l] += copies_a == 1 || copies_b == 1;
    for (unsigned t = 0; t < RUN; t++)
        for (unsigned s = 0; s < j->n; s++) {
            unsigned f = 0;
            for (unsigned k = 0; k < 4; k++) f |= (unsigned)(act[k][t] >> s & 1) << k;
            if (seen >> f & 1) continue;
            seen |= (uint16_t)(1u << f);
            if (c->pulses < j->minp[l][f]) {
                j->minp[l][f] = c->pulses, j->count[l][f] = 0, j->first[l][f] = *c;
                j->first[l][f].ot = (uint8_t)t, j->first[l][f].os = (uint8_t)s;
            }
            if (c->pulses == j->minp[l][f]) j->count[l][f]++;
        }
}
static void evaluate(job *j) {
    cand *c = &j->cur;
    uint8_t act[4][RUN], end[4], left[4];
    unsigned coll[4], ok = 1, first_coll = 99;
    j->nodes++;
    c->haslink = 0;
    for (unsigned k = 0; k < 4; k++) {
        int ran = sim(j, c, k & 1, k >> 1, act[k], &end[k], &left[k], &coll[k]);
        ok &= ran && !left[k] && end[k] == j->bits0;
        if (coll[k] < first_coll) first_coll = coll[k];
    }
    if (ok && c->pulses <= MAXNOLINK) record(j, c, act);
    if (c->pulses > MAXLINK) return;
    /* A link changes nothing before its destination tick, so a collision before then stays. */
    for (unsigned t = 0; t + 1 < PT; t++)
        for (unsigned i = 0; i < j->n; i++) {
            unsigned active = 0;
            for (unsigned k = 0; k < 4; k++) active |= coll[k] > t && (act[k][t] >> i & 1);
            if (!active) continue;
            for (unsigned u = t + 1; u < PT && u <= first_coll; u++)
                for (unsigned p = 0; p < j->nports; p++) {
                    unsigned d = j->port[p];
                    if ((c->fixed[u] | c->a[u] | c->b[u]) >> d & 1) continue;
                    c->haslink = 1, c->lt = (uint8_t)t, c->li = (uint8_t)i, c->lu = (uint8_t)u, c->lj = (uint8_t)d;
                    uint8_t la[4][RUN], le, ll;
                    unsigned lc, good = 1;
                    for (unsigned k = 0; k < 4 && good; k++) good = sim(j, c, k & 1, k >> 1, la[k], &le, &ll, &lc) && !ll && le == j->bits0;
                    if (good) record(j, c, la);
                }
        }
    c->haslink = 0;
}
static void extend(job *j, unsigned from) {
    evaluate(j);
    if (j->cur.pulses == (MAXNOLINK > MAXLINK ? MAXNOLINK : MAXLINK)) return;
    for (unsigned s = from; s < j->nports * PT; s++) {
        unsigned t = s % PT;
        uint8_t m = (uint8_t)(1u << j->port[s / PT]), *kind[3] = {j->cur.fixed, j->cur.a, j->cur.b};
        j->cur.pulses++;
        for (unsigned k = 0; k < 3; k++) {
            kind[k][t] |= m;
            extend(j, s + 1);
            kind[k][t] &= (uint8_t)~m;
        }
        j->cur.pulses--;
    }
}

static job *jobs;
static unsigned njobs, next_job;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static void *worker(void *arg) {
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&lock);
        unsigned k = next_job++;
        pthread_mutex_unlock(&lock);
        if (k >= njobs) return NULL;
        extend(&jobs[k], 0);
    }
}
static void put_cand(FILE *o, const job *j, const cand *c, unsigned f) {
    fprintf(o, "%s|%u %u %u", FN[f], j->w, j->h, j->bits0);
    const uint8_t *kind[3] = {c->fixed, c->a, c->b};
    for (unsigned k = 0; k < 3; k++) {
        unsigned n = 0;
        for (unsigned t = 0; t < PT; t++) n += (unsigned)__builtin_popcount(kind[k][t]);
        fprintf(o, " %u", n);
        for (unsigned t = 0; t < PT; t++) for (unsigned s = 0; s < j->n; s++) if (kind[k][t] >> s & 1) fprintf(o, " %u %u", t, s);
    }
    if (c->haslink) fprintf(o, " 1 %u %u %u %u", c->lt, c->li, c->lu, c->lj);
    else fprintf(o, " 0");
    fprintf(o, " %u %u %u\n", c->ot, c->os, f);
}

/* The search's simulator on a gate file, in the lines of gates.py. */
static int replay(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 2; }
    char name[32];
    job j;
    while (memset(&j, 0, sizeof j), fscanf(f, " %31[^|]|%u %u %u", name, &j.w, &j.h, &j.bits0) == 4) {
        j.n = j.w * j.h;
        for (unsigned i = 0; i < j.n; i++) {
            if (i % j.w + 1 < j.w) j.eastm |= (uint8_t)(1u << i);
            if (i / j.w + 1 < j.h) j.northm |= (uint8_t)(1u << i);
        }
        cand c;
        memset(&c, 0, sizeof c);
        uint8_t *kind[3] = {c.fixed, c.a, c.b};
        for (unsigned k = 0; k < 3; k++) {
            unsigned n, t, s;
            if (fscanf(f, "%u", &n) != 1) return 2;
            for (unsigned i = 0; i < n; i++) {
                if (fscanf(f, "%u %u", &t, &s) != 2 || t >= PT) return 2;
                kind[k][t] |= (uint8_t)(1u << s);
            }
        }
        unsigned nl, l[4], ot, os, fn;
        if (fscanf(f, "%u", &nl) != 1 || nl > 1) return 2;
        if (nl) {
            if (fscanf(f, "%u %u %u %u", &l[0], &l[1], &l[2], &l[3]) != 4) return 2;
            c.haslink = 1, c.lt = (uint8_t)l[0], c.li = (uint8_t)l[1], c.lu = (uint8_t)l[2], c.lj = (uint8_t)l[3];
        }
        if (fscanf(f, "%u %u %u", &ot, &os, &fn) != 3) return 2;
        for (unsigned k = 0; k < 4; k++) {
            uint8_t act[RUN], end, left;
            unsigned coll;
            if (!sim(&j, &c, k & 1, k >> 1, act, &end, &left, &coll) || left) { printf("%s %u %u error\n", name, k & 1, k >> 1); continue; }
            printf("%s %u %u %x %u", name, k & 1, k >> 1, end, (unsigned)((act[ot] >> os & 1) == (fn >> k & 1) && end == j.bits0));
            for (unsigned t = 0; t < RUN; t++) printf(" %x", act[t]);
            printf("\n");
        }
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "replay")) return replay(argv[2]);
    if (argc == 3) MAXNOLINK = (unsigned)atoi(argv[1]), MAXLINK = (unsigned)atoi(argv[2]);
    else if (argc != 1) { fprintf(stderr, "usage: basis [PULSES_NO_LINK PULSES_ONE_LINK]\n"); return 2; }
    for (unsigned r = 0; r < NRECT; r++) njobs += 1u << (RW[r] * RH[r]);
    jobs = calloc(njobs, sizeof *jobs);
    unsigned k = 0;
    for (unsigned r = 0; r < NRECT; r++)
        for (unsigned bits = 0; bits < 1u << (RW[r] * RH[r]); bits++, k++) {
            job *j = &jobs[k];
            j->rect = r, j->w = RW[r], j->h = RH[r], j->n = RW[r] * RH[r], j->bits0 = bits;
            for (unsigned i = 0; i < j->n; i++) {
                unsigned x = i % j->w, y = i / j->w;
                if (!x || !y) j->port[j->nports++] = i;
                if (x + 1 < j->w) j->eastm |= (uint8_t)(1u << i);
                if (y + 1 < j->h) j->northm |= (uint8_t)(1u << i);
            }
            for (unsigned l = 0; l < 2; l++) for (unsigned f = 0; f < 16; f++) j->minp[l][f] = 99;
        }
    pthread_t th[NTH];
    for (unsigned t = 0; t < NTH; t++) pthread_create(&th[t], NULL, worker, NULL);
    for (unsigned t = 0; t < NTH; t++) pthread_join(th[t], NULL);

    FILE *g = fopen("basis-gates.txt", "w");
    if (!g) return 2;
    unsigned long long nodes = 0, valid[2] = {0, 0}, one[2] = {0, 0};
    for (k = 0; k < njobs; k++) nodes += jobs[k].nodes, valid[0] += jobs[k].valid[0], valid[1] += jobs[k].valid[1], one[0] += jobs[k].valid_one_copy[0], one[1] += jobs[k].valid_one_copy[1];
    printf("{\n  \"pulse_sets\": %llu,\n  \"valid_candidates\": {\"no_link\": %llu, \"one_link\": %llu},\n", nodes, valid[0], valid[1]);
    printf("  \"valid_with_exactly_one_copy_of_a_signal\": {\"no_link\": %llu, \"one_link\": %llu},\n  \"functions\": {\n", one[0], one[1]);
    for (unsigned f = 0; f < 16; f++) {
        /* Cheapest: links, then pulses, then sites, then the order of the jobs. */
        const job *best = NULL;
        unsigned bl = 0;
        for (unsigned l = 0; l < 2 && !best; l++) {
            for (k = 0; k < njobs; k++) {
                const job *j = &jobs[k];
                if (j->minp[l][f] == 99) continue;
                if (!best || j->minp[l][f] < best->minp[l][f] || (j->minp[l][f] == best->minp[l][f] && j->n < best->n)) best = j, bl = l;
            }
        }
        printf("    \"%s\": {", FN[f]);
        if (!best) printf("\"found\": false");
        else {
            unsigned long long same = 0;
            for (k = 0; k < njobs; k++) if (jobs[k].minp[bl][f] == best->minp[bl][f]) same += jobs[k].count[bl][f];
            const cand *c = &best->first[bl][f];
            printf("\"found\": true, \"links\": %u, \"pulses\": %u, \"cell\": \"%ux%u\", \"sites\": %u, \"starting_bits\": %u, "
                   "\"output\": [%u, %u], \"candidates_with_those_links_and_pulses\": %llu",
                   bl, best->minp[bl][f], best->w, best->h, best->n, best->bits0, c->ot, c->os, same);
            put_cand(g, best, c, f);
        }
        /* The fewest pulses in each cell, with no link and with one; 99 means none. */
        printf(",\n      \"fewest_pulses_by_cell\": {");
        for (unsigned r = 0; r < NRECT; r++) {
            unsigned m[2] = {99, 99};
            for (k = 0; k < njobs; k++) if (jobs[k].rect == r) for (unsigned l = 0; l < 2; l++) if (jobs[k].minp[l][f] < m[l]) m[l] = jobs[k].minp[l][f];
            printf("%s\"%ux%u\": [%u, %u]", r ? ", " : "", RW[r], RH[r], m[0], m[1]);
        }
        printf("}}%s\n", f < 15 ? "," : "");
    }
    printf("  }\n}\n");
    fclose(g);
    return 0;
}
