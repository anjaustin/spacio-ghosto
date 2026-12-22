/* Checks and a larger search, added after the pre-registered search found
 * nothing. See journal/combined_grid.md.
 *
 *   extend check            read "ticks bits inj0 .. injT-1" lines, print "valid out"
 *   extend LAYOUTS T MAX    single-address writes of up to MAX pulses in T ticks,
 *                           then the keyed frames they imply
 *   extend read LAYOUTS T MAX  the cheapest frames that read one fixed address:
 *                           a pulse at one site and tick shows the bit, and
 *                           every stored state returns */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 3, MAXT = 16, MAXL = 64 };
static const unsigned ports[5] = {0, 1, 2, 3, 6};
static const uint32_t FULL = 0x1FF, EAST = 0xDB, NORTH = 0x3F;
static unsigned T, MAXP, SLOTS;
/* fabric.gate(1, 1, late_b=5): sites 1,3,0,0,2,6 at ticks 0,1,2,6,7,9, as slots tick*5 + port index. */
static const uint64_t GATE = 1ull << 1 | 1ull << 8 | 1ull << 10 | 1ull << 30 | 1ull << 37 | 1ull << 49;

static int run(uint32_t bits, const uint32_t *inj, unsigned ticks, uint32_t *out) {
    uint32_t pulses = 0;
    for (unsigned t = 0; t < ticks; t++) {
        if (pulses & inj[t]) return 0;
        pulses |= inj[t];
        uint32_t east = (pulses & bits & EAST) << 1, north = (pulses & ~bits & NORTH) << W;
        bits ^= pulses;
        pulses = (east | north) & FULL;
    }
    if (pulses) return 0;
    *out = bits;
    return 1;
}

typedef struct { uint32_t base; unsigned s[2]; } layout;
static layout L[MAXL];
static unsigned nl;
static uint32_t store(const layout *l, unsigned v) { return (v & 1) << l->s[0] | (v >> 1 & 1) << l->s[1]; }

typedef struct { uint64_t *m; size_t n, cap; } vec;
static void push(vec *v, uint64_t x) {
    if (v->n == v->cap) { v->cap = v->cap ? 2 * v->cap : 1024; v->m = realloc(v->m, v->cap * sizeof *v->m); if (!v->m) exit(3); }
    v->m[v->n++] = x;
}
static int cmp(const void *a, const void *b) { uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y; }
static int has(const vec *v, uint64_t x) { return bsearch(&x, v->m, v->n, sizeof x, cmp) != NULL; }

typedef struct {
    unsigned li;
    vec sol[2][2]; /* [contract][address] */
    unsigned long long by_pulses[2][2][MAXT];
    unsigned long long keyed[2];
    unsigned long long identity[MAXT], known_toggle[MAXT]; /* positive controls */
    int gate_found;
    uint64_t example[2];
    unsigned example_site[2], example_k0[2], example_k1[2];
} job;

static void *work(void *arg) {
    job *j = arg;
    const layout *l = &L[j->li];
    for (unsigned k = 1; k <= MAXP; k++) {
        uint64_t m = (k == 64) ? ~0ull : ((1ull << k) - 1);
        while (!(m >> SLOTS)) {
            uint32_t inj[MAXT] = {0};
            for (uint64_t r = m; r; r &= r - 1) {
                unsigned i = (unsigned)__builtin_ctzll(r);
                inj[i / 5] |= 1u << ports[i % 5];
            }
            /* Controls: a frame that returns every stored state (the gate's own read
             * frame must be among them), and a toggle of site 0 from stored state 0 only. */
            {
                int same = 1;
                for (unsigned v = 0; v < 4 && same; v++) {
                    uint32_t out;
                    same = run(l->base | store(l, v), inj, T, &out) && out == (l->base | store(l, v));
                }
                if (same) { j->identity[k]++; if (m == GATE) j->gate_found = 1; }
                uint32_t out;
                if (run(l->base, inj, T, &out) && out == (l->base ^ (1u << l->s[0]))) j->known_toggle[k]++;
            }
            for (unsigned a = 0; a < 2; a++) {
                unsigned ok = 3;
                for (unsigned v = 0; v < 4 && ok; v++) {
                    uint32_t out;
                    if (!run(l->base | store(l, v), inj, T, &out)) { ok = 0; break; }
                    if (out != (l->base | store(l, v | 1u << a))) ok &= ~1u;
                    if (out != (l->base | store(l, v ^ 1u << a))) ok &= ~2u;
                }
                for (unsigned c = 0; c < 2; c++)
                    if (ok >> c & 1) { push(&j->sol[c][a], m); j->by_pulses[c][a][k]++; }
            }
            uint64_t low = m & -m, high = m + low; /* next set with k bits */
            m = high | (((m ^ high) >> 2) / low);
        }
    }
    for (unsigned c = 0; c < 2; c++) {
        for (unsigned a = 0; a < 2; a++) qsort(j->sol[c][a].m, j->sol[c][a].n, sizeof(uint64_t), cmp);
        /* Keyed: the same fixed pulses plus one key pulse at one site, at tick k0 or k1. */
        for (size_t i = 0; i < j->sol[c][0].n; i++) {
            uint64_t m0 = j->sol[c][0].m[i];
            for (uint64_t r = m0; r; r &= r - 1) {
                unsigned b = (unsigned)__builtin_ctzll(r), site = b % 5, k0 = b / 5;
                uint64_t fixed = m0 & ~(1ull << b);
                for (unsigned k1 = 0; k1 < T; k1++) {
                    if (k1 == k0) continue;
                    uint64_t key1 = 1ull << (k1 * 5 + site);
                    if (fixed & key1) continue;
                    if (has(&j->sol[c][1], fixed | key1)) {
                        if (!j->keyed[c]) { j->example[c] = fixed; j->example_site[c] = ports[site]; j->example_k0[c] = k0; j->example_k1[c] = k1; }
                        j->keyed[c]++;
                    }
                }
            }
        }
    }
    return NULL;
}

/* Occupancy after injection at every tick, as fabric.Frame.run observes it. */
static int trace(uint32_t bits, const uint32_t *inj, unsigned ticks, uint32_t occ[MAXT], uint32_t *out) {
    uint32_t pulses = 0;
    for (unsigned t = 0; t < ticks; t++) {
        if (pulses & inj[t]) return 0;
        pulses |= inj[t];
        occ[t] = pulses;
        uint32_t east = (pulses & bits & EAST) << 1, north = (pulses & ~bits & NORTH) << W;
        bits ^= pulses;
        pulses = (east | north) & FULL;
    }
    if (pulses) return 0;
    *out = bits;
    return 1;
}

typedef struct { unsigned li; unsigned long long by_pulses[2][MAXT]; } readjob;
static void *readwork(void *arg) {
    readjob *j = arg;
    const layout *l = &L[j->li];
    for (unsigned k = 1; k <= MAXP; k++) {
        uint64_t m = (1ull << k) - 1;
        while (!(m >> SLOTS)) {
            uint32_t inj[MAXT] = {0}, occ[4][MAXT];
            for (uint64_t r = m; r; r &= r - 1) {
                unsigned i = (unsigned)__builtin_ctzll(r);
                inj[i / 5] |= 1u << ports[i % 5];
            }
            int ok = 1;
            for (unsigned v = 0; v < 4 && ok; v++) {
                uint32_t out;
                ok = trace(l->base | store(l, v), inj, T, occ[v], &out) && out == (l->base | store(l, v));
            }
            if (ok)
                for (unsigned a = 0; a < 2; a++) {
                    int shows = 0;
                    for (unsigned t = 0; t < T && !shows; t++) {
                        /* sites where occupancy equals the stored bit in all four states */
                        uint32_t agree = FULL;
                        for (unsigned v = 0; v < 4; v++) agree &= (v >> a & 1) ? occ[v][t] : ~occ[v][t];
                        shows = (agree & FULL) != 0;
                    }
                    if (shows) j->by_pulses[a][k]++;
                }
            uint64_t low = m & -m, high = m + low;
            m = high | (((m ^ high) >> 2) / low);
        }
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc == 5 && !strcmp(argv[1], "read")) {
        FILE *f = fopen(argv[2], "r");
        if (!f) { perror(argv[2]); return 2; }
        while (nl < MAXL && fscanf(f, "%u %u %u", &L[nl].base, &L[nl].s[0], &L[nl].s[1]) == 3) nl++;
        fclose(f);
        T = (unsigned)atoi(argv[3]); MAXP = (unsigned)atoi(argv[4]); SLOTS = 5 * T;
        if (T < 1 || T > 12 || MAXP < 1 || MAXP > 8) return 2;
        readjob *jobs = calloc(nl, sizeof *jobs);
        pthread_t th[MAXL];
        for (unsigned i = 0; i < nl; i++) { jobs[i].li = i; pthread_create(&th[i], NULL, readwork, &jobs[i]); }
        for (unsigned i = 0; i < nl; i++) pthread_join(th[i], NULL);
        printf("{\n  \"ticks\": %u, \"max_pulses\": %u,\n", T, MAXP);
        for (unsigned a = 0; a < 2; a++) {
            unsigned long long tot[MAXT] = {0};
            unsigned layouts = 0, fewest = 0;
            for (unsigned i = 0; i < nl; i++) {
                int any = 0;
                for (unsigned k = 1; k <= MAXP; k++) { tot[k] += jobs[i].by_pulses[a][k]; any |= jobs[i].by_pulses[a][k] > 0; }
                layouts += any;
            }
            for (unsigned k = MAXP; k >= 1; k--) if (tot[k]) fewest = k;
            printf("  \"read_address_%u_by_pulses\": [", a);
            for (unsigned k = 1; k <= MAXP; k++) printf("%s%llu", k > 1 ? ", " : "", tot[k]);
            printf("], \"read_address_%u_layouts\": %u, \"read_address_%u_fewest_pulses\": %u,\n", a, layouts, a, fewest);
        }
        printf("  \"done\": 1\n}\n");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "check")) {
        unsigned ticks;
        uint32_t bits, inj[MAXT];
        while (scanf("%u %u", &ticks, &bits) == 2) {
            for (unsigned t = 0; t < ticks; t++) if (scanf("%u", &inj[t]) != 1) return 2;
            uint32_t out = 0;
            int ok = run(bits, inj, ticks, &out);
            printf("%d %u\n", ok, ok ? out : 0);
        }
        return 0;
    }
    if (argc != 4) { fprintf(stderr, "usage: extend check | extend LAYOUTS TICKS MAXPULSES\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    while (nl < MAXL && fscanf(f, "%u %u %u", &L[nl].base, &L[nl].s[0], &L[nl].s[1]) == 3) nl++;
    fclose(f);
    T = (unsigned)atoi(argv[2]);
    MAXP = (unsigned)atoi(argv[3]);
    SLOTS = 5 * T;
    if (T < 1 || T > 12 || MAXP < 1 || MAXP > 8) { fprintf(stderr, "ticks 1..12, pulses 1..8\n"); return 2; }
    job *jobs = calloc(nl, sizeof *jobs);
    pthread_t th[MAXL];
    for (unsigned i = 0; i < nl; i++) { jobs[i].li = i; pthread_create(&th[i], NULL, work, &jobs[i]); }
    for (unsigned i = 0; i < nl; i++) pthread_join(th[i], NULL);
    const char *name[2] = {"set", "toggle"};
    printf("{\n  \"ticks\": %u, \"max_pulses\": %u, \"layouts\": %u,\n", T, MAXP, nl);
    for (unsigned c = 0; c < 2; c++) {
        unsigned long long tot[2][MAXT] = {{0}}, keyed = 0;
        unsigned layouts_single = 0, layouts_keyed = 0;
        for (unsigned i = 0; i < nl; i++) {
            for (unsigned a = 0; a < 2; a++) for (unsigned k = 0; k <= MAXP; k++) tot[a][k] += jobs[i].by_pulses[c][a][k];
            layouts_single += jobs[i].sol[c][0].n && jobs[i].sol[c][1].n;
            layouts_keyed += jobs[i].keyed[c] > 0;
            keyed += jobs[i].keyed[c];
        }
        for (unsigned a = 0; a < 2; a++) {
            printf("  \"%s_single_address_%u_by_pulses\": [", name[c], a);
            for (unsigned k = 1; k <= MAXP; k++) printf("%s%llu", k > 1 ? ", " : "", tot[a][k]);
            printf("],\n");
        }
        printf("  \"%s_layouts_with_both_single\": %u, \"%s_keyed\": %llu, \"%s_layouts_with_keyed\": %u,\n",
               name[c], layouts_single, name[c], keyed, name[c], layouts_keyed);
        for (unsigned i = 0; i < nl; i++)
            if (jobs[i].keyed[c]) {
                printf("  \"%s_example\": {\"layout\": %u, \"key_site\": %u, \"k0\": %u, \"k1\": %u, \"fixed\": [", name[c], i,
                       jobs[i].example_site[c], jobs[i].example_k0[c], jobs[i].example_k1[c]);
                int first = 1;
                for (uint64_t r = jobs[i].example[c]; r; r &= r - 1) {
                    unsigned b = (unsigned)__builtin_ctzll(r);
                    printf("%s[%u, %u]", first ? "" : ", ", ports[b % 5], b / 5);
                    first = 0;
                }
                printf("]},\n");
                break;
            }
    }
    unsigned long long id[MAXT] = {0}, kt[MAXT] = {0};
    unsigned gate_layouts = 0;
    for (unsigned i = 0; i < nl; i++) {
        for (unsigned k = 0; k <= MAXP; k++) { id[k] += jobs[i].identity[k]; kt[k] += jobs[i].known_toggle[k]; }
        gate_layouts += jobs[i].gate_found;
    }
    printf("  \"control_identity_by_pulses\": [");
    for (unsigned k = 1; k <= MAXP; k++) printf("%s%llu", k > 1 ? ", " : "", id[k]);
    printf("],\n  \"control_gate_frame_found_in_layouts\": %u,\n  \"control_toggle_from_state_0_by_pulses\": [", gate_layouts);
    for (unsigned k = 1; k <= MAXP; k++) printf("%s%llu", k > 1 ? ", " : "", kt[k]);
    printf("],\n  \"done\": 1\n}\n");
    return 0;
}
