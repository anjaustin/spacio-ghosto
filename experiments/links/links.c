/* The fewest timed links that let one frame record a lesson, in the 3x3
 * layouts where the gate reads one of two bits by key. See
 * journal/return_links.md.
 *
 *   links check              lines "bits npulses (tick site).. nlinks (t i u j)..":
 *                            prints "valid out" for 12-tick frames
 *   links search LAYOUTS L P exhaustive, L links (0, 1 or 2), at most P pulses;
 *                            writes frames.txt
 *   links brute LAYOUTS L P  the same counts by simulating every link
 *   links dump LAYOUTS L P   search, and write every dispatcher solution to
 *                            solutions-<contract>.txt as "layout frame link"
 *
 * A link (t, i, u, j) injects at boundary site j on tick u > t if site i was
 * active on tick t, as sg_wire builds it and src/cpu.c runs it. Its slot
 * (u, j) is reserved, and a fired link meeting a pulse refuses the frame. */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 3, T = 12, NP = 5, SLOTS = NP * T, MAXL = 64, NC = 8, NS = 4, MAXP = 8 };
enum { CAP = 2000000 }; /* stored dispatcher solutions per layout, contract and address */
static const unsigned ports[NP] = {0, 1, 2, 3, 6};
static const uint32_t FULL = 0x1FF, EAST = 0xDB, NORTH = 0x3F;
/* set0 set1 clear0 clear1 identity; for a host without links, the turn from
 * 0 to 1 of bit a for both values of the other bit (halfset); and, as a check
 * with many solutions, a frame that drains from every stored state. */
static const char *cname[NC] = {"set0", "set1", "clear0", "clear1", "identity", "halfset0", "halfset1", "drains"};
static const unsigned care[NC] = {15, 15, 15, 15, 15, 5, 3, 15};

typedef struct { uint32_t base; unsigned s[2]; } layout;
static layout lay[MAXL];
static unsigned nlay, NLINKS, PMAX, BRUTE;

static uint32_t store(const layout *l, unsigned v) { return (v & 1) << l->s[0] | (v >> 1 & 1) << l->s[1]; }
static uint32_t target(const layout *l, unsigned c, unsigned v) {
    static const unsigned or_[NC] = {1, 2, 0, 0, 0, 1, 2, 0}, and_[NC] = {3, 3, 2, 1, 3, 3, 3, 3};
    return l->base | store(l, (v | or_[c]) & and_[c]);
}

/* From tick u with the state before u. Records before-states and occupancy
 * when asked. Returns the first collision tick, or T. */
static unsigned sim(uint32_t bits, uint32_t pulses, unsigned u, const uint32_t inj[T], uint32_t *occ,
                    uint32_t *sb, uint32_t *sp, uint32_t *out, int *ok) {
    *ok = 0;
    for (unsigned t = u; t < T; t++) {
        if (sb) { sb[t] = bits; sp[t] = pulses; }
        if (pulses & inj[t]) return t;
        uint32_t a = pulses | inj[t];
        if (occ) occ[t] = a;
        uint32_t east = (a & bits & EAST) << 1, north = (a & ~bits & NORTH) << W;
        bits ^= a;
        pulses = (east | north) & FULL;
    }
    if (sb) { sb[T] = bits; sp[T] = pulses; }
    if (!pulses) { *ok = 1; *out = bits; }
    return T;
}

typedef struct { unsigned t, i, u, j; } link_t;
/* Independent reference, written like src/cpu.c: push a fired copy into its later drive. */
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

typedef struct { uint64_t f; uint32_t lk; } rec;
typedef struct { rec *m; size_t n, cap; int truncated; } recs;
static void push(recs *r, uint64_t f, uint32_t lk) {
    if (r->n == CAP) { r->truncated = 1; return; }
    if (r->n == r->cap) {
        r->cap = r->cap ? 2 * r->cap : 4096;
        r->m = realloc(r->m, r->cap * sizeof *r->m);
        if (!r->m) { fprintf(stderr, "out of memory\n"); exit(3); }
    }
    r->m[r->n++] = (rec){f, lk};
}
static int cmprec(const void *a, const void *b) {
    const rec *x = a, *y = b;
    if (x->f != y->f) return x->f < y->f ? -1 : 1;
    return (x->lk > y->lk) - (x->lk < y->lk);
}
static uint32_t pack(unsigned t, unsigned i, unsigned u, unsigned j) { return t | i << 4 | u << 8 | j << 12; }
static link_t unpack(uint32_t x) { return (link_t){x & 15, x >> 4 & 15, x >> 8 & 15, x >> 12 & 15}; }

/* Keyed joins: the contract for key 0, then for key 1. The last two record
 * with opposite polarity, added after the frozen runs. */
static const struct { const char *name; unsigned c0, c1; } joins[4] = {
    {"set", 0, 1}, {"clear", 2, 3}, {"clear0-set1", 2, 1}, {"set0-clear1", 0, 3}};

typedef struct {
    unsigned li;
    unsigned long long count[NC][MAXP + 1], zero[NC][MAXP + 1];
    recs sol[NS];
    unsigned long long keyed[4][MAXP + 1];
    int have_best[4];
    rec best[4];
    unsigned best_key[4][3]; /* site, k0, k1 */
} job;

static unsigned goodmask(const layout *l, unsigned c, const int ok[4], const uint32_t out[4]) {
    unsigned g = ~care[c] & 15;
    for (unsigned v = 0; v < 4; v++) if (ok[v] && (c == NC - 1 || out[v] == target(l, c, v))) g |= 1u << v;
    return g;
}

static void frame(job *J, uint64_t m) {
    const layout *l = &lay[J->li];
    uint32_t finj[T] = {0};
    for (uint64_t r = m; r; r &= r - 1) {
        unsigned b = (unsigned)__builtin_ctzll(r);
        finj[b / NP] |= 1u << ports[b % NP];
    }
    unsigned n = (unsigned)__builtin_popcountll(m);
    uint32_t occF[4][T], sbF[4][T + 1], spF[4][T + 1], outF[4];
    int okF[4];
    unsigned collF[4], A[NC];
    for (unsigned v = 0; v < 4; v++) {
        memset(occF[v], 0, sizeof occF[v]);
        collF[v] = sim(l->base | store(l, v), 0, 0, finj, occF[v], sbF[v], spF[v], &outF[v], &okF[v]);
    }
    for (unsigned c = 0; c < NC; c++) {
        A[c] = goodmask(l, c, okF, outF);
        if (A[c] == 15) J->zero[c][n]++;
    }
    if (NLINKS == 0) return;

    if (BRUTE) {
        /* Every link, or every pair of links with different slots, simulated in full. */
        link_t all[SLOTS * 9 * T];
        unsigned na = 0;
        for (unsigned s = 0; s < SLOTS; s++) {
            if (m >> s & 1) continue;
            for (unsigned t = 0; t < s / NP; t++)
                for (unsigned i = 0; i < 9; i++) all[na++] = (link_t){t, i, s / NP, ports[s % NP]};
        }
        for (unsigned x = 0; x < na; x++) {
            unsigned ylo = NLINKS == 1 ? x : x + 1, yhi = NLINKS == 1 ? x + 1 : na;
            for (unsigned y = ylo; y < yhi; y++) {
                link_t pair[2] = {all[x], all[y]};
                if (NLINKS == 2 && pair[0].u == pair[1].u && pair[0].j == pair[1].j) continue;
                int ok[4];
                uint32_t out[4];
                for (unsigned v = 0; v < 4; v++) ok[v] = run_links(l->base | store(l, v), finj, pair, NLINKS, &out[v]);
                for (unsigned c = 0; c < NC; c++) if (goodmask(l, c, ok, out) == 15) J->count[c][n]++;
            }
        }
        return;
    }

    /* Which stored states each possible link source fires in. */
    unsigned char srcm[T][9];
    unsigned long long cum[T + 1][16];
    memset(cum[0], 0, sizeof cum[0]);
    for (unsigned t = 0; t < T; t++) {
        memcpy(cum[t + 1], cum[t], sizeof cum[0]);
        for (unsigned i = 0; i < 9; i++) {
            unsigned s = 0;
            for (unsigned v = 0; v < 4; v++) if (t < collF[v] && (occF[v][t] >> i & 1)) s |= 1u << v;
            srcm[t][i] = (unsigned char)s;
            cum[t + 1][s]++;
        }
    }

    for (unsigned s1 = 0; s1 < SLOTS; s1++) {
        if (m >> s1 & 1) continue;
        unsigned u1 = s1 / NP, j1 = ports[s1 % NP];
        uint32_t inj1[T];
        memcpy(inj1, finj, sizeof inj1);
        inj1[u1] |= 1u << j1;
        uint32_t occ1[4][T], sb1[4][T + 1], sp1[4][T + 1], out1[4];
        int ok1[4];
        unsigned coll1[4], G1[NC];
        for (unsigned v = 0; v < 4; v++) {
            ok1[v] = 0;
            memset(occ1[v], 0, sizeof occ1[v]);
            if (u1 <= collF[v])
                coll1[v] = sim(sbF[v][u1], spF[v][u1], u1, inj1, occ1[v], sb1[v], sp1[v], &out1[v], &ok1[v]);
            else
                coll1[v] = collF[v];
        }
        for (unsigned c = 0; c < NC; c++) G1[c] = goodmask(l, c, ok1, out1);

        if (NLINKS == 1) {
            for (unsigned c = 0; c < NC; c++) {
                if ((A[c] | G1[c]) != 15) continue;
                int any = 0;
                for (unsigned S = 0; S < 16; S++)
                    if (cum[u1][S] && (S | A[c]) == 15 && !(S & ~G1[c])) { J->count[c][n] += cum[u1][S]; any = 1; }
                if (any && c < NS)
                    for (unsigned t = 0; t < u1; t++)
                        for (unsigned i = 0; i < 9; i++) {
                            unsigned S = srcm[t][i];
                            if ((S | A[c]) == 15 && !(S & ~G1[c])) push(&J->sol[c], m, pack(t, i, u1, j1));
                        }
            }
            continue;
        }

        for (unsigned s2 = s1 + 1; s2 < SLOTS; s2++) {
            if (m >> s2 & 1) continue;
            unsigned u2 = s2 / NP, j2 = ports[s2 % NP];
            uint32_t inj2[T], inj12[T], out2[4], out12[4];
            memcpy(inj2, finj, sizeof inj2);
            memcpy(inj12, inj1, sizeof inj12);
            inj2[u2] |= 1u << j2;
            inj12[u2] |= 1u << j2;
            int ok2[4], ok12[4];
            for (unsigned v = 0; v < 4; v++) {
                ok2[v] = ok12[v] = 0;
                if (u2 <= collF[v]) sim(sbF[v][u2], spF[v][u2], u2, inj2, NULL, NULL, NULL, &out2[v], &ok2[v]);
                if (u2 <= coll1[v]) sim(sb1[v][u2], sp1[v][u2], u2, inj12, NULL, NULL, NULL, &out12[v], &ok12[v]);
            }
            unsigned G2[NC], G12[NC], live = 0;
            for (unsigned c = 0; c < NC; c++) {
                G2[c] = goodmask(l, c, ok2, out2);
                G12[c] = goodmask(l, c, ok12, out12);
                if ((A[c] | G1[c] | G2[c] | G12[c]) == 15) live |= 1u << c;
            }
            if (!live) continue;
            for (unsigned S1 = 0; S1 < 16; S1++) {
                if (!cum[u1][S1]) continue;
                unsigned long long h2[16];
                memcpy(h2, cum[u1], sizeof h2);
                unsigned char m2[T][9];
                for (unsigned t = u1; t < u2; t++)
                    for (unsigned i = 0; i < 9; i++) {
                        unsigned S = 0;
                        for (unsigned v = 0; v < 4; v++) {
                            int a = (S1 >> v & 1) ? (t < coll1[v] && (occ1[v][t] >> i & 1))
                                                  : (t < collF[v] && (occF[v][t] >> i & 1));
                            if (a) S |= 1u << v;
                        }
                        m2[t][i] = (unsigned char)S;
                        h2[S]++;
                    }
                for (unsigned c = 0; c < NC; c++) {
                    if (!(live >> c & 1)) continue;
                    unsigned okS2 = 0;
                    for (unsigned S2 = 0; S2 < 16; S2++) {
                        if (!h2[S2]) continue;
                        unsigned g = (~S1 & ~S2 & A[c]) | (S1 & ~S2 & G1[c]) | (~S1 & S2 & G2[c]) | (S1 & S2 & G12[c]);
                        if ((g & 15) == 15) { J->count[c][n] += cum[u1][S1] * h2[S2]; okS2 |= 1u << S2; }
                    }
                    if (okS2 && c < NS)
                        for (unsigned t1 = 0; t1 < u1; t1++)
                            for (unsigned i1 = 0; i1 < 9; i1++) {
                                if (srcm[t1][i1] != S1) continue;
                                for (unsigned t2 = 0; t2 < u2; t2++)
                                    for (unsigned i2 = 0; i2 < 9; i2++) {
                                        unsigned S2 = t2 < u1 ? srcm[t2][i2] : m2[t2][i2];
                                        if (okS2 >> S2 & 1)
                                            push(&J->sol[c], m, pack(t1, i1, u1, j1) | pack(t2, i2, u2, j2) << 16);
                                    }
                            }
                }
            }
        }
    }
}

static int has_rec(const recs *r, uint64_t f, uint32_t lk) {
    rec key = {f, lk};
    return bsearch(&key, r->m, r->n, sizeof key, cmprec) != NULL;
}

static void *work(void *arg) {
    job *J = arg;
    for (unsigned k = 0; k <= PMAX; k++) {
        uint64_t m = k ? (1ull << k) - 1 : 0;
        for (;;) {
            frame(J, m);
            if (!k) break;
            uint64_t low = m & -m, high = m + low;
            m = high | (((m ^ high) >> 2) / low);
            if (m >> SLOTS) break;
        }
    }
    if (BRUTE || !NLINKS) return NULL;
    for (unsigned c = 0; c < NS; c++) qsort(J->sol[c].m, J->sol[c].n, sizeof(rec), cmprec);
    /* Keyed frames: an address-0 frame whose pulse b, moved to another tick
     * at the same site, gives an address-1 frame with the same links. */
    for (unsigned cc = 0; cc < 4; cc++) {
        const recs *r0 = &J->sol[joins[cc].c0], *r1 = &J->sol[joins[cc].c1];
        for (size_t x = 0; x < r0->n; x++) {
            uint64_t f = r0->m[x].f;
            for (uint64_t r = f; r; r &= r - 1) {
                unsigned b = (unsigned)__builtin_ctzll(r), k0 = b / NP, pi = b % NP;
                for (unsigned k1 = 0; k1 < T; k1++) {
                    unsigned b1 = k1 * NP + pi;
                    if (k1 == k0 || (f >> b1 & 1)) continue;
                    uint64_t f1 = (f & ~(1ull << b)) | 1ull << b1;
                    if (!has_rec(r1, f1, r0->m[x].lk)) continue;
                    unsigned p = (unsigned)__builtin_popcountll(f);
                    J->keyed[cc][p]++;
                    if (!J->have_best[cc] || p < (unsigned)__builtin_popcountll(J->best[cc].f)) {
                        J->have_best[cc] = 1;
                        J->best[cc] = (rec){f & ~(1ull << b), r0->m[x].lk};
                        J->best_key[cc][0] = ports[pi];
                        J->best_key[cc][1] = k0;
                        J->best_key[cc][2] = k1;
                    }
                }
            }
        }
    }
    return NULL;
}

static void put_frame(FILE *o, const char *kind, unsigned li, unsigned key, unsigned k0, unsigned k1, uint64_t f, uint32_t lk) {
    const layout *l = &lay[li];
    fprintf(o, "%s %u %u %u %u %u %u %u %u", kind, li, l->base, l->s[0], l->s[1], key, k0, k1,
            (unsigned)__builtin_popcountll(f));
    for (uint64_t r = f; r; r &= r - 1) {
        unsigned b = (unsigned)__builtin_ctzll(r);
        fprintf(o, " %u %u", b / NP, ports[b % NP]);
    }
    fprintf(o, " %u", NLINKS);
    for (unsigned k = 0; k < NLINKS; k++) {
        link_t x = unpack(lk >> (16 * k));
        fprintf(o, " %u %u %u %u", x.t, x.i, x.u, x.j);
    }
    fprintf(o, "\n");
}

static int check_mode(void) {
    uint32_t bits;
    unsigned np, nk;
    while (scanf("%u %u", &bits, &np) == 2) {
        uint32_t inj[T] = {0};
        link_t lk[16];
        for (unsigned k = 0; k < np; k++) {
            unsigned t, s;
            if (scanf("%u %u", &t, &s) != 2 || t >= T || s >= 9) return 2;
            inj[t] |= 1u << s;
        }
        if (scanf("%u", &nk) != 1 || nk > 16) return 2;
        for (unsigned k = 0; k < nk; k++)
            if (scanf("%u %u %u %u", &lk[k].t, &lk[k].i, &lk[k].u, &lk[k].j) != 4) return 2;
        uint32_t out = 0;
        int ok = run_links(bits, inj, lk, nk, &out);
        /* The fast search's own path for one link, when there is one. */
        int ok2 = ok;
        uint32_t out2 = out;
        if (nk == 1) {
            uint32_t occ[T] = {0}, sb[T + 1], sp[T + 1], o;
            int k;
            unsigned coll = sim(bits, 0, 0, inj, occ, sb, sp, &o, &k);
            ok2 = k, out2 = o;
            if (lk[0].t < coll && (occ[lk[0].t] >> lk[0].i & 1)) {
                uint32_t inj1[T];
                memcpy(inj1, inj, sizeof inj1);
                inj1[lk[0].u] |= 1u << lk[0].j;
                ok2 = 0;
                if (lk[0].u <= coll) sim(sb[lk[0].u], sp[lk[0].u], lk[0].u, inj1, NULL, NULL, NULL, &out2, &ok2);
            }
        }
        printf("%d %u %d %u\n", ok, ok ? out : 0, ok2, ok2 ? out2 : 0);
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "check")) return check_mode();
    if (argc != 5 || (strcmp(argv[1], "search") && strcmp(argv[1], "brute") && strcmp(argv[1], "dump"))) {
        fprintf(stderr, "usage: links check | links search|brute|dump LAYOUTS LINKS MAXPULSES\n");
        return 2;
    }
    BRUTE = !strcmp(argv[1], "brute");
    int dump = !strcmp(argv[1], "dump");
    FILE *f = fopen(argv[2], "r");
    if (!f) { perror(argv[2]); return 2; }
    while (nlay < MAXL && fscanf(f, "%u %u %u", &lay[nlay].base, &lay[nlay].s[0], &lay[nlay].s[1]) == 3) nlay++;
    fclose(f);
    NLINKS = (unsigned)atoi(argv[3]);
    PMAX = (unsigned)atoi(argv[4]);
    if (NLINKS > 2 || PMAX > MAXP) { fprintf(stderr, "links 0..2, pulses 0..%d\n", MAXP); return 2; }
    job *jobs = calloc(nlay, sizeof *jobs);
    pthread_t th[MAXL];
    for (unsigned i = 0; i < nlay; i++) { jobs[i].li = i; pthread_create(&th[i], NULL, work, &jobs[i]); }
    for (unsigned i = 0; i < nlay; i++) pthread_join(th[i], NULL);

    printf("{\n  \"mode\": \"%s\", \"links\": %u, \"max_pulses\": %u, \"ticks\": %u, \"layouts\": %u,\n",
           argv[1], NLINKS, PMAX, T, nlay);
    for (int zero = 1; zero >= 0; zero--) {
        if (!zero && !NLINKS) break;
        printf("  \"%s\": {", zero ? "without_links_by_pulses" : "with_links_by_pulses");
        for (unsigned c = 0; c < NC; c++) {
            unsigned long long t[MAXP + 1] = {0};
            unsigned layouts = 0;
            for (unsigned i = 0; i < nlay; i++) {
                unsigned long long s = 0;
                for (unsigned k = 0; k <= PMAX; k++) {
                    unsigned long long x = zero ? jobs[i].zero[c][k] : jobs[i].count[c][k];
                    t[k] += x;
                    s += x;
                }
                layouts += s > 0;
            }
            printf("%s\n    \"%s\": {\"by_pulses\": [", c ? "," : "", cname[c]);
            for (unsigned k = 0; k <= PMAX; k++) printf("%s%llu", k ? ", " : "", t[k]);
            printf("], \"layouts\": %u}", layouts);
        }
        printf("\n  },\n");
    }
    if (!BRUTE && NLINKS) {
        FILE *o = fopen("frames.txt", "w");
        if (!o) { perror("frames.txt"); return 2; }
        unsigned trunc = 0;
        unsigned long long stored = 0;
        for (unsigned i = 0; i < nlay; i++)
            for (unsigned c = 0; c < NS; c++) { trunc += jobs[i].sol[c].truncated; stored += jobs[i].sol[c].n; }
        printf("  \"stored_dispatcher_solutions\": %llu, \"lists_truncated\": %u,\n", stored, trunc);
        printf("  \"with_links_by_layout\": {");
        for (unsigned c = 0; c < NS; c++) {
            printf("%s\"%s\": [", c ? ", " : "", cname[c]);
            for (unsigned i = 0; i < nlay; i++) {
                unsigned long long s = 0;
                for (unsigned k = 0; k <= PMAX; k++) s += jobs[i].count[c][k];
                printf("%s%llu", i ? ", " : "", s);
            }
            printf("]");
        }
        printf("},\n");
        for (unsigned cc = 0; cc < 4; cc++) {
            const char *kname = joins[cc].name;
            unsigned long long t[MAXP + 1] = {0};
            unsigned layouts = 0, bi = nlay;
            for (unsigned i = 0; i < nlay; i++) {
                unsigned long long s = 0;
                for (unsigned k = 0; k <= PMAX; k++) { t[k] += jobs[i].keyed[cc][k]; s += jobs[i].keyed[cc][k]; }
                layouts += s > 0;
                if (jobs[i].have_best[cc] && (bi == nlay || __builtin_popcountll(jobs[i].best[cc].f) <
                                                               __builtin_popcountll(jobs[bi].best[cc].f)))
                    bi = i;
            }
            printf("  \"keyed_%s\": {\"by_pulses\": [", kname);
            for (unsigned k = 0; k <= PMAX; k++) printf("%s%llu", k ? ", " : "", t[k]);
            printf("], \"layouts\": %u},\n", layouts);
            if (bi < nlay) {
                char kind[32];
                snprintf(kind, sizeof kind, "keyed-%s", kname);
                put_frame(o, kind, bi, jobs[bi].best_key[cc][0], jobs[bi].best_key[cc][1], jobs[bi].best_key[cc][2],
                          jobs[bi].best[cc].f, jobs[bi].best[cc].lk);
            }
        }
        /* The cheapest dispatcher frame for each contract and address: fewest pulses, first in order. */
        for (unsigned c = 0; c < NS; c++) {
            unsigned bi = nlay;
            size_t bx = 0;
            for (unsigned i = 0; i < nlay; i++)
                for (size_t x = 0; x < jobs[i].sol[c].n; x++)
                    if (bi == nlay || __builtin_popcountll(jobs[i].sol[c].m[x].f) <
                                          __builtin_popcountll(jobs[bi].sol[c].m[bx].f)) { bi = i; bx = x; }
            if (bi < nlay) {
                char kind[32];
                snprintf(kind, sizeof kind, "dispatch-%s", cname[c]);
                put_frame(o, kind, bi, 9, 0, 0, jobs[bi].sol[c].m[bx].f, jobs[bi].sol[c].m[bx].lk);
            }
        }
        fclose(o);
    }
    if (dump && !BRUTE && NLINKS)
        for (unsigned c = 0; c < NS; c++) {
            char name[64];
            snprintf(name, sizeof name, "solutions-%s.txt", cname[c]);
            FILE *o = fopen(name, "w");
            if (!o) { perror(name); return 2; }
            for (unsigned i = 0; i < nlay; i++)
                for (size_t x = 0; x < jobs[i].sol[c].n; x++)
                    fprintf(o, "%u %llx %x\n", i, (unsigned long long)jobs[i].sol[c].m[x].f, jobs[i].sol[c].m[x].lk);
            fclose(o);
        }
    printf("  \"done\": 1\n}\n");
    return 0;
}
