/* The lane searches of journal/medium_lane.md. A grid 3 wide and 6 + L high:
 * cell 0 in rows 0-2, a lane of L rows, cell 1 in the top three rows.
 *
 *   lane SCALE           prints the counts as JSON and writes lane-programs.txt,
 *                        the chosen candidates for the witnesses
 *   lane SCALE checks    the checks added after the run
 *   lane replay PROGRAMS the search simulator on a program file, in the lines of lane_run */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TICKS = 24, AUXT = 16, LANET = 18, MAXN = 16, MAXK = 6 };
typedef struct { unsigned n, t[MAXN], s[MAXN]; } pulses;
typedef struct { unsigned t, i, u, j; } link_t;
static unsigned base, word[2];
static pulses gate, shared, k0, k1, skip;
static link_t lk[2];
static unsigned L, N, c1;
static uint32_t FULLM, COL2;
static FILE *progs;

static int read_pulses(FILE *f, pulses *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > MAXN) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}
static void shape(unsigned lane) {
    L = lane, N = 3 * (6 + L), c1 = 9 + 3 * L;
    FULLM = (1u << N) - 1, COL2 = 0;
    for (unsigned i = 2; i < N; i += 3) COL2 |= 1u << i;
}
static uint32_t cell(unsigned m) { return base | (m & 1) << word[0] | (m >> 1 & 1) << word[1]; }
static uint32_t field(unsigned m0, uint32_t lb, unsigned m1) { return cell(m0) | lb << 9 | cell(m1) << c1; }

typedef struct { uint32_t end, act[TICKS], ent[3]; unsigned entered; } outcome;
/* One site per bit; a pulse goes north on 0 and east on 1, then the site flips. */
static int sim(uint32_t bits, const uint32_t finj[TICKS], const link_t *l, unsigned nl, outcome *o) {
    uint32_t inj[TICKS], pend = 0;
    memcpy(inj, finj, sizeof inj);
    o->entered = 0, o->ent[0] = o->ent[1] = o->ent[2] = 0;
    for (unsigned t = 0; t < TICKS; t++) {
        if (pend & inj[t]) return 0;
        uint32_t a = pend | inj[t];
        o->act[t] = a;
        uint32_t n = ((a & ~bits) << 3) & FULLM, e = (a & bits & ~COL2) << 1;
        for (unsigned x = 0; x < 3; x++)
            if (n >> (c1 + x) & 1) o->ent[x] |= 1u << (t + 1), o->entered++;
        bits ^= a;
        pend = n | e;
        for (unsigned k = 0; k < nl; k++) if (l[k].t == t && (a >> l[k].i & 1)) inj[l[k].u] |= 1u << l[k].j;
    }
    if (pend) return 0;
    o->end = bits;
    return 1;
}
/* Frame f in cell 0: 0, 1 the query for input 0, 1; 2, 3 the lesson for key 0, 1. */
static void frame0(unsigned f, uint32_t inj[TICKS]) {
    memset(inj, 0, TICKS * sizeof *inj);
    const pulses *part[2] = {f < 2 ? &gate : &shared, f < 2 ? NULL : f == 3 ? &k1 : &k0};
    for (unsigned q = 0; q < 2; q++)
        for (unsigned k = 0; part[q] && k < part[q]->n; k++) inj[part[q]->t[k]] |= 1u << part[q]->s[k];
    if (f < 2) inj[f ? 0 : 4] |= 1u << 1;
}
static unsigned want0(unsigned f, unsigned m0) { return f < 2 ? m0 : ((m0 & ~(1u << (f & 1))) | (f & 1) << (f & 1)); }

static void emit(const char *name, uint32_t lb, const uint32_t inj[TICKS], const link_t *l, unsigned nl) {
    unsigned n = 0;
    for (unsigned t = 0; t < TICKS; t++) n += (unsigned)__builtin_popcount(inj[t]);
    fprintf(progs, "%s %u %u %u", name, L, lb, n);
    for (unsigned t = 0; t < TICKS; t++)
        for (uint32_t r = inj[t]; r; r &= r - 1) fprintf(progs, " %u %u", t, (unsigned)__builtin_ctz(r));
    fprintf(progs, " %u", nl);
    for (unsigned k = 0; k < nl; k++) fprintf(progs, " %u %u %u %u", l[k].t, l[k].i, l[k].u, l[k].j);
    fprintf(progs, "\n");
}

/* Question 1. */
static unsigned slot_site[8], nsites, K1;
static uint32_t fr[4][TICKS], aux[TICKS];
static unsigned long long pass[4][MAXK + 1], all4[MAXK + 1], strict_any[MAXK + 1], strict4[MAXK + 1];
static int best4 = -1, bestf[4] = {-1, -1, -1, -1};
static uint32_t best4_lb, best4_aux[TICKS], bestf_lb[4], bestf_aux[4][TICKS];
static uint32_t cur_lb;
static int passes(unsigned f, int *strict) {
    uint32_t inj[TICKS];
    outcome o;
    for (unsigned t = 0; t < TICKS; t++) inj[t] = fr[f][t] | aux[t];
    *strict = 1;
    for (unsigned m0 = 0; m0 < 4; m0++)
        for (unsigned m1 = 0; m1 < 4; m1++) {
            if (!sim(field(m0, cur_lb, m1), inj, lk, f < 2 ? 0 : 2, &o)) return 0;
            if (o.end != field(want0(f, m0), cur_lb, m1)) return 0;
            *strict &= !o.entered;
        }
    return 1;
}
static void drain(unsigned depth, unsigned from) {
    int ok4 = 1, st4 = 1;
    for (unsigned f = 0; f < 4; f++) {
        int st, ok = passes(f, &st);
        ok4 &= ok, st4 &= ok && st;
        if (!ok) continue;
        pass[f][depth]++;
        strict_any[depth] += (unsigned)st;
        if (bestf[f] < 0 || (int)depth < bestf[f]) bestf[f] = (int)depth, bestf_lb[f] = cur_lb, memcpy(bestf_aux[f], aux, sizeof aux);
    }
    if (ok4) {
        all4[depth]++;
        strict4[depth] += (unsigned)st4;
        if (best4 < 0 || (int)depth < best4) best4 = (int)depth, best4_lb = cur_lb, memcpy(best4_aux, aux, sizeof aux);
    }
    if (depth == K1) return;
    for (unsigned s = from; s < nsites * AUXT; s++) {
        aux[s % AUXT] |= 1u << slot_site[s / AUXT];
        drain(depth + 1, s + 1);
        aux[s % AUXT] &= ~(1u << slot_site[s / AUXT]);
    }
}
static void question1(unsigned lane) {
    shape(lane);
    K1 = lane == 2 ? 3 : 4;
    nsites = 0;
    for (unsigned r = 0; r < L; r++) slot_site[nsites++] = 9 + 3 * r;
    slot_site[nsites++] = c1, slot_site[nsites++] = c1 + 3, slot_site[nsites++] = c1 + 6;
    memset(pass, 0, sizeof pass), memset(all4, 0, sizeof all4), memset(strict_any, 0, sizeof strict_any), memset(strict4, 0, sizeof strict4);
    best4 = -1, bestf[0] = bestf[1] = bestf[2] = bestf[3] = -1;
    for (unsigned f = 0; f < 4; f++) frame0(f, fr[f]);
    for (cur_lb = 0; cur_lb < 1u << (3 * L); cur_lb++) drain(0, 0);
    printf("    {\"lane_rows\": %u, \"max_auxiliary\": %u,\n", L, K1);
    static const char *const names[4] = {"query0", "query1", "lesson0", "lesson1"};
    for (unsigned f = 0; f < 4; f++) {
        printf("     \"%s_by_pulses\": [", names[f]);
        for (unsigned k = 0; k <= K1; k++) printf("%s%llu", k ? ", " : "", pass[f][k]);
        printf("],\n");
    }
    printf("     \"all_four_by_pulses\": [");
    for (unsigned k = 0; k <= K1; k++) printf("%s%llu", k ? ", " : "", all4[k]);
    printf("],\n     \"passes_with_nothing_entering_cell1_by_pulses\": [");
    for (unsigned k = 0; k <= K1; k++) printf("%s%llu", k ? ", " : "", strict_any[k]);
    printf("],\n     \"all_four_with_nothing_entering_by_pulses\": [");
    for (unsigned k = 0; k <= K1; k++) printf("%s%llu", k ? ", " : "", strict4[k]);
    printf("]}");
    char name[32];
    for (unsigned f = 0; f < 4; f++) {
        uint32_t inj[TICKS];
        if (best4 >= 0) {
            for (unsigned t = 0; t < TICKS; t++) inj[t] = fr[f][t] | best4_aux[t];
            snprintf(name, sizeof name, "drain-all-L%u-%s", L, names[f]);
            emit(name, best4_lb, inj, lk, f < 2 ? 0 : 2);
        } else if (bestf[f] >= 0) {
            for (unsigned t = 0; t < TICKS; t++) inj[t] = fr[f][t] | bestf_aux[f][t];
            snprintf(name, sizeof name, "drain-one-L%u-%s", L, names[f]);
            emit(name, bestf_lb[f], inj, lk, f < 2 ? 0 : 2);
        }
    }
}

/* Question 2: the lane alone, 3 wide and L high. */
typedef struct { uint32_t lb; unsigned d, k; uint64_t mask; } sol;
static sol *found[2];
static size_t nfound[2], cap[2];
static unsigned long long q2count[2][MAXK + 1];
static uint64_t q2mask;
static uint32_t q2inj[TICKS];
static void lane_eval(unsigned depth) {
    unsigned n = 3 * L;
    uint32_t full = (1u << n) - 1, col2 = 0, bits = cur_lb, pend = 0, arr[3] = {0, 0, 0};
    for (unsigned i = 2; i < n; i += 3) col2 |= 1u << i;
    for (unsigned t = 0; t < TICKS; t++) {
        if (pend & q2inj[t]) return;
        uint32_t a = pend | q2inj[t], up = a & ~bits;
        for (unsigned x = 0; x < 3; x++) if (up >> (n - 3 + x) & 1) arr[x] |= 1u << (t + 1);
        pend = ((up << 3) & full) | (a & bits & ~col2) << 1;
        bits ^= a;
    }
    if (pend || bits != cur_lb) return;
    for (unsigned d = 0; d <= 6; d++)
        for (unsigned a = 0; a < 2; a++) {
            if (arr[1] != 1u << ((a ? 0 : 4) + d) || arr[2] != 1u << (7 + d) || (arr[0] & ~(1u << (2 + d) | 1u << (6 + d)))) continue;
            if (nfound[a] == cap[a]) found[a] = realloc(found[a], (cap[a] = cap[a] ? 2 * cap[a] : 1024) * sizeof(sol));
            found[a][nfound[a]++] = (sol){cur_lb, d, depth, q2mask};
            q2count[a][depth]++;
        }
}
static void lane_rec(unsigned depth, unsigned from) {
    lane_eval(depth);
    if (depth == MAXK) return;
    for (unsigned s = from; s < L * LANET; s++) {
        q2inj[s % LANET] |= 1u << (3 * (s / LANET)), q2mask |= 1ull << s;
        lane_rec(depth + 1, s + 1);
        q2inj[s % LANET] &= ~(1u << (3 * (s / LANET))), q2mask &= ~(1ull << s);
    }
}
static int by_key(const void *x, const void *y) {
    const sol *a = x, *b = y;
    if (a->lb != b->lb) return a->lb < b->lb ? -1 : 1;
    if (a->d != b->d) return a->d < b->d ? -1 : 1;
    return a->mask < b->mask ? -1 : a->mask > b->mask;
}
/* Cell 1's query through the lane, on the whole grid: right answers and everything returned, of 32. */
static unsigned through(const sol *s, unsigned a, uint32_t inj[TICKS]) {
    memset(inj, 0, TICKS * sizeof *inj);
    uint32_t lane_only[TICKS] = {0};
    for (uint64_t r = s->mask; r; r &= r - 1) {
        unsigned b = (unsigned)__builtin_ctzll(r);
        lane_only[b % LANET] |= 1u << (9 + 3 * (b / LANET));
    }
    outcome o;
    if (!sim(field(0, s->lb, 0), lane_only, NULL, 0, &o)) return 0;
    memcpy(inj, lane_only, sizeof lane_only);
    inj[1 + s->d] |= 1u << (c1 + 3), inj[9 + s->d] |= 1u << (c1 + 6);
    if (!(o.ent[0] >> (2 + s->d) & 1)) inj[2 + s->d] |= 1u << c1;
    if (!(o.ent[0] >> (6 + s->d) & 1)) inj[6 + s->d] |= 1u << c1;
    unsigned good = 0;
    for (unsigned m0 = 0; m0 < 4; m0++)
        for (unsigned m1 = 0; m1 < 4; m1++)
            good += sim(field(m0, s->lb, m1), inj, NULL, 0, &o) && o.end == field(m0, s->lb, m1) &&
                    (o.act[6 + s->d] >> (c1 + 8) & 1) == (m1 >> a & 1);
    return good;
}
static void question2(unsigned lane) {
    shape(lane);
    nfound[0] = nfound[1] = 0;
    memset(q2count, 0, sizeof q2count);
    for (cur_lb = 0; cur_lb < 1u << (3 * L); cur_lb++) lane_rec(0, 0);
    qsort(found[0], nfound[0], sizeof(sol), by_key);
    unsigned long long pairs = 0;
    sol b0 = {0}, b1 = {0};
    int have = 0;
    for (size_t x = 0; x < nfound[1]; x++) {
        const sol *s = &found[1][x];
        for (uint64_t r = s->mask; r; r &= r - 1) {
            unsigned b = (unsigned)__builtin_ctzll(r);
            for (unsigned t = 0; t < LANET; t++) {
                unsigned b2 = b / LANET * LANET + t;
                if (s->mask >> b2 & 1) continue;
                sol key = {s->lb, s->d, s->k, s->mask ^ 1ull << b ^ 1ull << b2};
                const sol *hit = bsearch(&key, found[0], nfound[0], sizeof(sol), by_key);
                if (!hit) continue;
                pairs++;
                if (!have || s->k < b1.k) have = 1, b1 = *s, b0 = *hit;
            }
        }
    }
    printf("    {\"lane_rows\": %u,\n", L);
    for (unsigned a = 0; a < 2; a++) {
        printf("     \"input%u_by_pulses\": [", a);
        for (unsigned k = 0; k <= MAXK; k++) printf("%s%llu", k ? ", " : "", q2count[a][k]);
        printf("],\n");
    }
    printf("     \"keyed_pairs\": %llu", pairs);
    const sol *pick[2] = {have ? &b0 : nfound[0] ? &found[0][0] : NULL, have ? &b1 : nfound[1] ? &found[1][0] : NULL};
    if (!have)
        for (unsigned a = 0; a < 2; a++)
            for (size_t x = 0; x < nfound[a]; x++) if (found[a][x].k < pick[a]->k) pick[a] = &found[a][x];
    for (unsigned a = 0; a < 2; a++) {
        if (!pick[a]) continue;
        uint32_t inj[TICKS];
        unsigned good = through(pick[a], a, inj);
        printf(",\n     \"chosen_input%u\": {\"lane_bits\": %u, \"delay\": %u, \"lane_pulses\": %u, \"whole_grid_cases_right\": \"%u/16\"}",
               a, pick[a]->lb, pick[a]->d, pick[a]->k, good);
        char name[32];
        snprintf(name, sizeof name, "%s-L%u-query%u", have ? "enter-keyed" : "enter-one", L, a);
        emit(name, pick[a]->lb, inj, NULL, 0);
    }
    printf("}");
}

/* Question 3. */
static void question3(unsigned lane) {
    shape(lane);
    unsigned yes_settings = 0, no_settings = 0, yes_return = 0, no_return = 0, settings = 0;
    int emitted = 0;
    printf("    {\"lane_rows\": %u, \"signals\": [", L);
    int first = 1;
    for (uint32_t lb = 0; lb < 1u << (3 * L); lb++) {
        uint32_t yes[3] = {~0u, ~0u, ~0u}, no[3] = {~0u, ~0u, ~0u};
        int valid = 1, returns = 1;
        for (unsigned a = 0; a < 2 && valid; a++)
            for (unsigned m0 = 0; m0 < 4 && valid; m0++) {
                outcome o;
                uint32_t inj[TICKS];
                frame0(a, inj);
                /* Cell 1 starts in state 0; a run that does not drain is not a setting. */
                if (!sim(field(m0, lb, 0), inj, NULL, 0, &o)) { valid = 0; break; }
                returns &= (o.end >> 9 & ((1u << (3 * L)) - 1)) == lb;
                unsigned ans = m0 >> a & 1;
                for (unsigned x = 0; x < 3; x++) yes[x] &= ans ? o.ent[x] : ~o.ent[x], no[x] &= ans ? ~o.ent[x] : o.ent[x];
            }
        if (!valid) continue;
        settings++;
        unsigned ny = 0, nn = 0;
        for (unsigned x = 0; x < 3; x++) ny += (unsigned)__builtin_popcount(yes[x]), nn += (unsigned)__builtin_popcount(no[x]);
        yes_settings += ny > 0, no_settings += nn > 0, yes_return += ny && returns, no_return += nn && returns;
        if (!ny && !nn) continue;
        printf("%s\n      {\"lane_bits\": %u, \"lane_returns\": %s, \"yes\": [", first ? "" : ",", lb, returns ? "true" : "false");
        first = 0;
        int c = 0;
        for (unsigned x = 0; x < 3; x++) for (unsigned t = 0; t < 32; t++) if (yes[x] >> t & 1) printf("%s[%u, %u]", c++ ? ", " : "", t, x);
        printf("], \"no\": [");
        c = 0;
        for (unsigned x = 0; x < 3; x++) for (unsigned t = 0; t < 32; t++) if (no[x] >> t & 1) printf("%s[%u, %u]", c++ ? ", " : "", t, x);
        printf("]}");
        if (!emitted || (returns && emitted == 1)) {
            for (unsigned a = 0; a < 2; a++) {
                uint32_t inj[TICKS];
                char name[32];
                frame0(a, inj);
                snprintf(name, sizeof name, "signal%s-L%u-query%u", returns ? "-returns" : "", L, a);
                emit(name, lb, inj, NULL, 0);
            }
            emitted = returns ? 2 : 1;
        }
    }
    printf("],\n     \"settings_that_drain\": %u, \"settings_with_yes\": %u, \"settings_with_no\": %u, \"with_yes_and_lane_returns\": %u, \"with_no_and_lane_returns\": %u}",
           settings, yes_settings, no_settings, yes_return, no_return);
}

/* Checks added after the run (journal/medium_lane.md): what the zero counts rest on. */
static unsigned long long ck_return[MAXK + 1], ck_deliver[2][MAXK + 1], ck_cases, ck_differ;
static void check_eval(unsigned depth) {
    unsigned n = 3 * L;
    uint32_t full = (1u << n) - 1, col2 = 0, bits = cur_lb, pend = 0, arr[3] = {0, 0, 0};
    for (unsigned i = 2; i < n; i += 3) col2 |= 1u << i;
    for (unsigned t = 0; t < TICKS; t++) {
        if (pend & q2inj[t]) return;
        uint32_t a = pend | q2inj[t], up = a & ~bits;
        for (unsigned x = 0; x < 3; x++) if (up >> (n - 3 + x) & 1) arr[x] |= 1u << (t + 1);
        pend = ((up << 3) & full) | (a & bits & ~col2) << 1;
        bits ^= a;
    }
    /* The lane alone against the whole grid: same entries into cell 1 and same lane bits. */
    {
        uint32_t whole[TICKS] = {0};
        outcome o;
        for (unsigned t = 0; t < TICKS; t++)
            for (unsigned r = 0; r < L; r++) whole[t] |= (q2inj[t] >> (3 * r) & 1) << (9 + 3 * r);
        /* Cell 1 all 1s sends every entry east and out, so the whole grid drains whenever the lane does. */
        int ran = sim(cur_lb << 9 | 0x1FFu << c1, whole, NULL, 0, &o);
        ck_cases++;
        ck_differ += ran != !pend || (ran && (o.ent[0] != arr[0] || o.ent[1] != arr[1] || o.ent[2] != arr[2] ||
                                              (o.end >> 9 & full) != bits));
    }
    if (pend) return;
    ck_return[depth] += bits == cur_lb;
    for (unsigned a = 0; a < 2; a++) {
        int any = 0;
        for (unsigned d = 0; d <= 6; d++)
            any |= arr[1] == 1u << ((a ? 0 : 4) + d) && arr[2] == 1u << (7 + d) && !(arr[0] & ~(1u << (2 + d) | 1u << (6 + d)));
        ck_deliver[a][depth] += (unsigned)any;
    }
}
static void check_rec(unsigned depth, unsigned from) {
    check_eval(depth);
    if (depth == MAXK) return;
    for (unsigned s = from; s < L * LANET; s++) {
        q2inj[s % LANET] |= 1u << (3 * (s / LANET));
        check_rec(depth + 1, s + 1);
        q2inj[s % LANET] &= ~(1u << (3 * (s / LANET)));
    }
}
static void checks(void) {
    printf("{\n  \"entrance_without_the_return_condition\": [\n");
    for (unsigned l = 1; l <= 2; l++) {
        shape(l);
        memset(ck_return, 0, sizeof ck_return), memset(ck_deliver, 0, sizeof ck_deliver);
        for (cur_lb = 0; cur_lb < 1u << (3 * L); cur_lb++) check_rec(0, 0);
        printf("    {\"lane_rows\": %u, \"lane_returns_by_pulses\": [", L);
        for (unsigned k = 0; k <= MAXK; k++) printf("%s%llu", k ? ", " : "", ck_return[k]);
        for (unsigned a = 0; a < 2; a++) {
            printf("], \"delivers_input%u_by_pulses\": [", a);
            for (unsigned k = 0; k <= MAXK; k++) printf("%s%llu", k ? ", " : "", ck_deliver[a][k]);
        }
        printf("]}%s\n", l < 2 ? "," : "");
    }
    /* Flush line: each site and tick where a pulse enters cell 1 in some but not all of the
     * eight query cases, with the cases it enters in. Cases are 4 * input + state of cell 0. */
    shape(0);
    uint32_t ent[8][3];
    for (unsigned c = 0; c < 8; c++) {
        outcome o;
        uint32_t inj[TICKS];
        frame0(c >> 2, inj);
        sim(field(c & 3, 0, 0), inj, NULL, 0, &o);
        memcpy(ent[c], o.ent, sizeof o.ent);
    }
    printf("  ],\n  \"flush_line_entries_that_vary\": [");
    int first = 1;
    for (unsigned t = 0; t < 32; t++)
        for (unsigned x = 0; x < 3; x++) {
            unsigned m = 0;
            for (unsigned c = 0; c < 8; c++) m |= (ent[c][x] >> t & 1) << c;
            if (m && m != 255) printf("%s\n    {\"tick\": %u, \"site\": %u, \"cases\": \"%u%u%u%u %u%u%u%u\"}", first ? "" : ",", t, x,
                                      m & 1, m >> 1 & 1, m >> 2 & 1, m >> 3 & 1, m >> 4 & 1, m >> 5 & 1, m >> 6 & 1, m >> 7 & 1), first = 0;
        }
    printf("\n  ],\n  \"answers\": \"0101 0011\",\n  \"lane_alone_against_whole_grid\": {\"cases\": %llu, \"differ\": %llu}\n}\n", ck_cases, ck_differ);
}

/* Red-team checks (journal/medium_lane.md): the search simulator on any program file, in the
 * lines of lane_run, so that it can be compared with learn.simulate and libsg. */
static int replay(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 2; }
    char name[64];
    unsigned lanes, lb, n, nl;
    while (fscanf(f, "%63s %u %u %u", name, &lanes, &lb, &n) == 4) {
        uint32_t inj[TICKS] = {0};
        link_t l[8];
        shape(lanes);
        for (unsigned k = 0; k < n; k++) {
            unsigned t, s;
            if (fscanf(f, "%u %u", &t, &s) != 2) return 2;
            inj[t] |= 1u << s;
        }
        if (fscanf(f, "%u", &nl) != 1 || nl > 8) return 2;
        for (unsigned k = 0; k < nl; k++) if (fscanf(f, "%u %u %u %u", &l[k].t, &l[k].i, &l[k].u, &l[k].j) != 4) return 2;
        for (unsigned m0 = 0; m0 < 4; m0++)
            for (unsigned m1 = 0; m1 < 4; m1++) {
                outcome o;
                if (!sim(field(m0, lb, m1), inj, l, nl, &o)) { printf("%s %u %u error\n", name, m0, m1); continue; }
                printf("%s %u %u %06x", name, m0, m1, o.end);
                for (unsigned t = 0; t < TICKS; t++) printf(" %x", o.act[t]);
                printf("\n");
            }
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "replay")) { base = 240, word[0] = 3, word[1] = 1; return replay(argv[2]); }
    if (argc != 2 && !(argc == 3 && !strcmp(argv[2], "checks"))) { fprintf(stderr, "usage: lane SCALE [checks]\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    char name[24];
    unsigned nl;
    while (fscanf(f, "%23s", name) == 1) {
        int ok;
        if (!strcmp(name, "layout")) ok = fscanf(f, "%u %u %u", &base, &word[0], &word[1]) == 3;
        else if (!strcmp(name, "gate")) ok = read_pulses(f, &gate);
        else if (!strcmp(name, "shared")) ok = read_pulses(f, &shared);
        else if (!strcmp(name, "k0")) ok = read_pulses(f, &k0);
        else if (!strcmp(name, "k1")) ok = read_pulses(f, &k1);
        else if (!strcmp(name, "lesson_complement") || !strcmp(name, "query_complement")) ok = read_pulses(f, &skip);
        else if (!strcmp(name, "links"))
            ok = fscanf(f, "%u", &nl) == 1 && nl == 2 &&
                 fscanf(f, "%u %u %u %u %u %u %u %u", &lk[0].t, &lk[0].i, &lk[0].u, &lk[0].j, &lk[1].t, &lk[1].i, &lk[1].u, &lk[1].j) == 8;
        else ok = 0;
        if (!ok) { fprintf(stderr, "bad entry %s\n", name); return 2; }
    }
    fclose(f);
    if (argc == 3) { checks(); return 0; }
    progs = fopen("lane-programs.txt", "w");
    if (!progs) return 2;
    printf("{\n  \"drain\": [\n");
    for (unsigned l = 0; l <= 2; l++) question1(l), printf(l < 2 ? ",\n" : "\n");
    printf("  ],\n  \"entrance\": [\n");
    for (unsigned l = 1; l <= 2; l++) question2(l), printf(l < 2 ? ",\n" : "\n");
    printf("  ],\n  \"signal\": [\n");
    for (unsigned l = 0; l <= 2; l++) question3(l), printf(l < 2 ? ",\n" : "\n");
    printf("  ]\n}\n");
    fclose(progs);
    return 0;
}
