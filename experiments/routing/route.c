/* Search R of journal/routing.md. A router's "yes" pulse adds pulses Q to a
 * memory lesson frame through routing links, so that the answer picks the
 * lesson. With no pulse the frame is the lesson frame itself.
 *
 *   route LAYOUT CLEAR0 SET1 MAXQ [control]
 *
 * With "control", added after search R found nothing: count the added pulses
 * that keep each frame draining from every stored state, and those that keep
 * its own contract, by routed pulses, for all frames and for the first.
 *
 * LAYOUT holds "program site0 site1"; CLEAR0 and SET1 are solution lists
 * written by "links dump". Writes composite.txt for the chosen composite.
 * Route (i): a clear-for-key-0 frame, which with Q must set key 1.
 * Route (ii): a set-for-key-1 frame, which with Q must clear key 0. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 3, T = 12, NP = 5, SLOTS = NP * T, RAIL_TICK = 6, RAIL_SITE = 8, MAXQ = 4 };
static const unsigned ports[NP] = {0, 1, 2, 3, 6};
static const uint32_t FULL = 0x1FF, EAST = 0xDB, NORTH = 0x3F;
static uint32_t base;
static unsigned site[2];

typedef struct { unsigned t, i, u, j; } link_t;
/* The reference simulator of experiments/links/links.c. */
static int run_links(uint32_t bits, const uint32_t finj[T], const link_t *lk, unsigned n, uint32_t *out) {
    uint32_t inj[T];
    memcpy(inj, finj, sizeof inj);
    uint32_t pulses = 0;
    for (unsigned t = 0; t < T; t++) {
        if (pulses & inj[t]) return 0;
        uint32_t a = pulses | inj[t];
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
/* set1 makes bit 1 one; clear0 makes bit 0 zero. */
static uint32_t target(int set1, unsigned v) { return base | store(set1 ? v | 2 : v & 2); }

static int meets(const uint32_t inj[T], const link_t *l, int set1) {
    for (unsigned v = 0; v < 4; v++) {
        uint32_t out;
        if (!run_links(base | store(v), inj, l, 1, &out) || out != target(set1, v)) return 0;
    }
    return 1;
}
static int drains(const uint32_t inj[T], const link_t *l) {
    for (unsigned v = 0; v < 4; v++) {
        uint32_t out;
        if (!run_links(base | store(v), inj, l, 1, &out)) return 0;
    }
    return 1;
}
static int CONTROL;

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

int main(int argc, char **argv) {
    if (argc == 6 && !strcmp(argv[5], "control")) CONTROL = 1;
    else if (argc != 5) { fprintf(stderr, "usage: route LAYOUT CLEAR0 SET1 MAXQ [control]\n"); return 2; }
    FILE *lf = fopen(argv[1], "r");
    if (!lf || fscanf(lf, "%u %u %u", &base, &site[0], &site[1]) != 3) { fprintf(stderr, "bad layout\n"); return 2; }
    fclose(lf);
    unsigned maxq = (unsigned)atoi(argv[4]);
    if (maxq < 1 || maxq > MAXQ) return 2;
    size_t n[2];
    sol *lists[2] = {load(argv[2], &n[0]), load(argv[3], &n[1])};

    FILE *o = fopen("composite.txt", "w");
    if (!o) { perror("composite.txt"); return 2; }
    printf("{\n  \"layout\": [%u, %u, %u], \"max_routed_pulses\": %u,\n", base, site[0], site[1], maxq);
    const char *rname[2] = {"i", "ii"};
    int chosen = 0;
    unsigned best_q = 99, best_ticks = 999, best_route = 0;
    sol best_base;
    unsigned best_slots[MAXQ];
    for (unsigned r = 0; r < 2; r++) {
        const sol *L = lists[r];
        int base_set1 = r == 1, add_set1 = r == 0;
        unsigned long long by_q[MAXQ + 1] = {0}, alone_fail = 0, bases_with = 0;
        unsigned long long cdrain[MAXQ + 1] = {0}, cown[MAXQ + 1] = {0}, fdrain[MAXQ + 1] = {0}, fown[MAXQ + 1] = {0};
        for (size_t x = 0; x < n[r]; x++) {
            uint32_t finj[T] = {0};
            for (uint64_t m = L[x].f; m; m &= m - 1) {
                unsigned b = (unsigned)__builtin_ctzll(m);
                finj[b / NP] |= 1u << ports[b % NP];
            }
            if (!meets(finj, &L[x].l, base_set1)) { alone_fail++; continue; }
            unsigned dest = slot_of(L[x].l.u, L[x].l.j), freeslots[SLOTS], nf = 0;
            for (unsigned s = 0; s < SLOTS; s++)
                if (!(L[x].f >> s & 1) && s != dest) freeslots[nf++] = s;
            int any = 0;
            for (unsigned q = 1; q <= maxq; q++) {
                unsigned idx[MAXQ];
                for (unsigned k = 0; k < q; k++) idx[k] = k;
                for (;;) {
                    uint32_t inj[T];
                    memcpy(inj, finj, sizeof inj);
                    unsigned first = T;
                    for (unsigned k = 0; k < q; k++) {
                        unsigned s = freeslots[idx[k]];
                        inj[s / NP] |= 1u << ports[s % NP];
                        if (s / NP < first) first = s / NP;
                    }
                    if (CONTROL) {
                        int dr = drains(inj, &L[x].l), ow = dr && meets(inj, &L[x].l, base_set1);
                        cdrain[q] += dr, cown[q] += ow;
                        if (x == 0) fdrain[q] += dr, fown[q] += ow;
                    } else if (meets(inj, &L[x].l, add_set1)) {
                        by_q[q]++;
                        any = 1;
                        unsigned delta = first > RAIL_TICK ? 0 : RAIL_TICK + 1 - first, ticks = delta + T;
                        if (q < best_q || (q == best_q && ticks < best_ticks)) {
                            best_q = q, best_ticks = ticks, best_route = r, best_base = L[x], chosen = 1;
                            for (unsigned k = 0; k < q; k++) best_slots[k] = freeslots[idx[k]];
                        }
                    }
                    int i = (int)q - 1;
                    while (i >= 0 && idx[i] == nf - q + (unsigned)i) i--;
                    if (i < 0) break;
                    idx[i]++;
                    for (unsigned k = (unsigned)i + 1; k < q; k++) idx[k] = idx[k - 1] + 1;
                }
            }
            bases_with += any;
        }
        if (CONTROL) {
            printf("  \"control_%s\": {\"drains\": [", rname[r]);
            for (unsigned q = 1; q <= maxq; q++) printf("%s%llu", q > 1 ? ", " : "", cdrain[q]);
            printf("], \"own_contract\": [");
            for (unsigned q = 1; q <= maxq; q++) printf("%s%llu", q > 1 ? ", " : "", cown[q]);
            printf("], \"first_frame_drains\": [");
            for (unsigned q = 1; q <= maxq; q++) printf("%s%llu", q > 1 ? ", " : "", fdrain[q]);
            printf("], \"first_frame_own_contract\": [");
            for (unsigned q = 1; q <= maxq; q++) printf("%s%llu", q > 1 ? ", " : "", fown[q]);
            printf("]},\n");
        }
        printf("  \"route_%s\": {\"lesson_frames\": %zu, \"failing_alone\": %llu, \"frames_with_a_route\": %llu, \"by_routed_pulses\": [",
               rname[r], n[r], alone_fail, bases_with);
        for (unsigned q = 1; q <= maxq; q++) printf("%s%llu", q > 1 ? ", " : "", by_q[q]);
        printf("]},\n");
    }
    if (chosen) {
        unsigned first = T;
        for (unsigned k = 0; k < best_q; k++) if (best_slots[k] / NP < first) first = best_slots[k] / NP;
        unsigned delta = first > RAIL_TICK ? 0 : RAIL_TICK + 1 - first;
        fprintf(o, "layout %u %u %u\nroute %s\noffset %u\nrail %u %u\nbase %u", base, site[0], site[1], rname[best_route],
                delta, RAIL_TICK, RAIL_SITE, (unsigned)__builtin_popcountll(best_base.f));
        for (uint64_t m = best_base.f; m; m &= m - 1) {
            unsigned b = (unsigned)__builtin_ctzll(m);
            fprintf(o, " %u %u", b / NP, ports[b % NP]);
        }
        fprintf(o, "\nlink %u %u %u %u\nrouted %u", best_base.l.t, best_base.l.i, best_base.l.u, best_base.l.j, best_q);
        for (unsigned k = 0; k < best_q; k++) fprintf(o, " %u %u", best_slots[k] / NP, ports[best_slots[k] % NP]);
        fprintf(o, "\n");
        printf("  \"chosen\": {\"route\": \"%s\", \"routed_pulses\": %u, \"offset\": %u, \"ticks\": %u},\n", rname[best_route],
               best_q, delta, best_ticks);
    }
    fclose(o);
    printf("  \"composite_found\": %s\n}\n", chosen ? "true" : "false");
    return 0;
}
