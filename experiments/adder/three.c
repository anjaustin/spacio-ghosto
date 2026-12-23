/* For journal/three_adders.md: a + b + carry in built three ways. The gates of adder.c; a column of switches, where the rule itself
 * adds; and networks of lookup tables evaluated here, outside the runtime. Built on adder.c, included whole with its main set aside.
 *
 *   three DIR column-limit                         the widest column the runtime builds, and 128 drawn cases at that width
 *   three DIR column-sound W all|N                 every case, or N drawn and eight named: sum, exits, pulses, switches
 *   three DIR column-dump W all|N                  the column and what it does, in words, for column.py
 *   three DIR lut-sound FORM W all|N               a table form (2, 3, 5, 9 or 17 inputs a table) by lookup and on NEON
 *   three DIR time W LOOPS                         sizes and times of the column and every table form, medians of nine
 *   three DIR reveal gates W STRIDE all|N|changes SHARD SHARDS    what one case reveals of each change to the gates
 *   three DIR reveal column W 0 all|changes SHARD SHARDS          and to the column
 *   three DIR lut-faults FORM W all|128            what one case reveals of each change to a table form
 *
 * The backend is NEON on an ARM64 host unless ADDER_BACKEND=scalar. */
#define ADDER_NO_MAIN
#include "adder.c"
#ifdef __aarch64__
#include <arm_neon.h>
#endif

/* ---- the column ---- */

/* One grid a site wide and w + 1 tall. A pulse into site i at tick 0 where bit i of b is 1, and into site 0 at tick 1 for the carry in.
 * Every site on every tick is a place. */
static int column(net *n, unsigned w) {
    memset(n, 0, sizeof *n);
    if (!w || 2 * w + 1 > 63) return 1;
    n->bits = 2 * w + 1, n->column = w, n->grids = 1, n->grid[0][0] = 1, n->grid[0][1] = (uint8_t)(w + 1), n->sites = w + 1, n->ticks = w + 3;
    for (unsigned i = 0; i < w; i++) n->pulse[n->pulses++] = (pulse){0, (uint16_t)i, (uint16_t)(w + i)};
    n->pulse[n->pulses++] = (pulse){1, 0, (uint16_t)(2 * w)};
    qsort(n->pulse, n->pulses, sizeof *n->pulse, by_place);
    return 0;
}
static int build_column(sg_runtime *rt, unsigned w, unsigned stride) {
    (void)rt, (void)stride;
    if (column(&N, w) || N.ticks * N.sites > MAXPLACE) return 1;
    PLACES = 0;
    for (unsigned t = 0; t < N.ticks; t++) for (unsigned s = 0; s < N.sites; s++) PLACE[PLACES][0] = (uint16_t)t, PLACE[PLACES++][1] = (uint16_t)s;
    return 0;
}
/* What the rule says the column does on the cases v, by this code and not the runtime's: the exits into REF, the pulses into WANTP, the
 * final switches twice over. */
static void refer_column(const uint64_t *v, unsigned lanes) {
    const unsigned w = N.column, S = N.sites, T = N.ticks;
    memset(REF, 0, (size_t)T * S * sizeof *REF), memset(WANTP, 0, (size_t)T * S * sizeof *WANTP);
    for (unsigned lane = 0; lane < lanes; lane++) {
        uint64_t held = start_of(&N, v[lane]).w[0], here = 0;
        for (unsigned t = 0; t < T; t++) {
            uint64_t next = 0;
            if (t == 0) here |= v[lane] >> w & ((1ull << w) - 1);
            if (t == 1) here |= v[lane] >> 2 * w & 1;
            for (uint64_t u = here; u; u &= u - 1) {
                const unsigned s = (unsigned)__builtin_ctzll(u);
                WANTP[(size_t)t * S + s].w[lane / 64] |= bit(lane);
                if (held >> s & 1) REF[(size_t)t * S + s][2 + lane / 64] |= bit(lane); /* leaves east */
                else if (s + 1 < S) next |= 1ull << (s + 1);                          /* goes north: the carry */
                else REF[(size_t)t * S + s][lane / 64] |= bit(lane);
                held ^= 1ull << s;
            }
            here = next;
        }
        want_final[lane] = want_final2[lane] = (sg_plane){{held}};
    }
}
static uint64_t column_sum(const sg_plane *final, unsigned w) { return ~final->w[0] & ((1ull << (w + 1)) - 1); }
static uint64_t case_of(int every, unsigned long long at, unsigned long long drawn, unsigned w) {
    return every ? at : at < drawn ? step() & ((1ull << (2 * w + 1)) - 1) : named((unsigned)(at - drawn), w);
}
/* cases; with the right sum; with the rule's exits; with the rule's pulses at every site and tick; with the rule's final switches; that failed */
static int column_sound(sg_runtime *rt, unsigned w, const char *how) {
    const int every = !strcmp(how, "all");
    const unsigned long long drawn = every ? 0 : strtoull(how, NULL, 10), total = every ? 1ull << (2 * w + 1) : drawn + NAMED;
    unsigned long long t[6] = {0};
    const char *call;
    sg_error why;
    sg_program *p;
    if (build_column(rt, w, 0) || !(p = make(&N, &call, &why))) return 1;
    rng_state = 20261224u + w;
    for (unsigned long long first = 0; first < total; first += SG_LANES) {
        const unsigned lanes = total - first < SG_LANES ? (unsigned)(total - first) : SG_LANES;
        uint64_t v[SG_LANES], ans[2], exh[2], fin[2], failed[2], a2[2], spa[2], f2[2], x2[2];
        for (unsigned lane = 0; lane < lanes; lane++) v[lane] = case_of(every, first + lane, drawn, w);
        if (run_net(rt, &N, p, v, lanes, 1, &O)) return 1;
        refer_column(v, lanes);
        differ(&N, &O, lanes, want, want_final, ans, exh, fin, failed);
        gather(&N);
        differ_sparse(&N, &O, lanes, want2, want_final2, a2, spa, f2, x2);
        for (unsigned lane = 0; lane < lanes; lane++) t[1] += !O.status[lane] && column_sum(&O.final[lane], w) == sum_of(v[lane], w);
        t[0] += lanes, t[2] += lanes - popcount2(exh), t[3] += lanes - popcount2(spa), t[4] += lanes - popcount2(fin), t[5] += popcount2(failed);
    }
    sg_program_free(p);
    printf("column width %u %s sites %u ticks %u cases %llu sum %llu exits %llu pulses %llu switches %llu failed %llu\n", w, every ? "every" : "drawn", N.sites, N.ticks,
           t[0], t[1], t[2], t[3], t[4], t[5]);
    return 0;
}
static int column_dump(sg_runtime *rt, unsigned w, const char *how) {
    const int every = !strcmp(how, "all");
    const unsigned long long total = every ? 1ull << (2 * w + 1) : strtoull(how, NULL, 10);
    const char *call;
    sg_error why;
    sg_program *p;
    if (build_column(rt, w, 0) || !(p = make(&N, &call, &why))) return 1;
    printf("whole %u %u %u\n", w, N.ticks, N.sites);
    printf("grid %u %u\n", N.grid[0][0], N.grid[0][1]);
    for (unsigned i = 0; i < N.pulses; i++) printf("pulse %u %u %u\n", N.pulse[i].tick, N.pulse[i].site, N.pulse[i].bit);
    rng_state = 20261224u + w;
    for (unsigned long long first = 0; first < total; first += SG_LANES) {
        const unsigned lanes = total - first < SG_LANES ? (unsigned)(total - first) : SG_LANES;
        uint64_t v[SG_LANES];
        for (unsigned lane = 0; lane < lanes; lane++) v[lane] = case_of(every, first + lane, total, w);
        if (run_net(rt, &N, p, v, lanes, 1, &O)) return 1;
        for (unsigned lane = 0; lane < lanes; lane++) {
            unsigned any = 0;
            printf("case %llu %llu %llx %llx ", (unsigned long long)v[lane], (unsigned long long)column_sum(&O.final[lane], w),
                   (unsigned long long)start_of(&N, v[lane]).w[0], (unsigned long long)O.final[lane].w[0]);
            for (unsigned t = 0; t < N.ticks; t++)
                for (unsigned s = 0; s < N.sites; s++)
                    for (unsigned d = 0; d < 2; d++)
                        if (SEEN[(size_t)t * N.sites + s][2 * d + lane / 64] >> lane % 64 & 1) printf("%s%u.%u.%u", any++ ? "," : "", t, s, d);
            printf("%s\n", any ? "" : "-");
        }
    }
    sg_program_free(p);
    return 0;
}
/* The widest column the runtime builds. At that width, which no 64-bit case holds, 128 drawn cases straight through the runtime against
 * addition done a word at a time: this part was added after the design was frozen. */
static int column_limit(sg_runtime *rt) {
    static sg_plane first[SG_LANES], final[SG_LANES], a[SG_LANES], b[SG_LANES];
    static sg_point in[SG_SITES + 1];
    sg_error status[SG_LANES], e = SG_OK;
    const char *call = "sg_program_new";
    unsigned w = 0, right = 0, inputs = 0;
    sg_program *p = NULL;
    for (;; w++) { /* a column of w + 1 bits */
        sg_program *q = sg_program_new(w + 4);
        e = q ? SG_OK : SG_LIMIT;
        if (!e) call = "sg_grid", e = sg_grid(q, 1, w + 2);
        if (e) { sg_program_free(q); break; }
        sg_program_free(p), p = q;
    }
    printf("column-limit builds to %u refused at %u by %s: %s\n", w, w + 1, call, sg_error_text(e));
    if (!p) return 1;
    rng_state = 20261224u;
    for (unsigned lane = 0; lane < SG_LANES; lane++) {
        unsigned carry = (unsigned)(step() & 1);
        for (unsigned k = 0; k < SG_WORDS; k++) a[lane].w[k] = step(), b[lane].w[k] = step();
        for (unsigned s = w; s < SG_SITES; s++) clear_bit(&a[lane], s), clear_bit(&b[lane], s);
        if (lane == 0) for (unsigned s = 0; s < w; s++) put(&a[lane], s), clear_bit(&b[lane], s); /* the longest carry: all ones and one more */
        if (lane == 0) carry = 1;
        for (unsigned k = 0; k < SG_WORDS; k++) first[lane].w[k] = ~a[lane].w[k];
        for (unsigned s = w + 1; s < SG_SITES; s++) clear_bit(&first[lane], s);
        put(&first[lane], w);
        status[lane] = (sg_error)carry; /* kept here until the inputs are made */
    }
    for (unsigned s = 0; s < w; s++) {
        in[inputs] = (sg_point){0, (uint16_t)s, {{0, 0}}};
        for (unsigned lane = 0; lane < SG_LANES; lane++) if (has(&b[lane], s)) in[inputs].lanes.w[lane / 64] |= bit(lane);
        inputs++;
    }
    in[inputs] = (sg_point){1, 0, {{0, 0}}};
    for (unsigned lane = 0; lane < SG_LANES; lane++) if (status[lane]) in[inputs].lanes.w[lane / 64] |= bit(lane);
    inputs++;
    if (sg_execute_lanes(rt, p, first, SG_LANES, in, inputs, NULL, 0, final, status)) return 1;
    for (unsigned lane = 0; lane < SG_LANES; lane++) {
        sg_plane sum = {{0}};
        unsigned carry = (unsigned)(in[inputs - 1].lanes.w[lane / 64] >> lane % 64 & 1), same = !status[lane];
        for (unsigned k = 0; k < SG_WORDS; k++) {
            const uint64_t x = a[lane].w[k] + b[lane].w[k], y = x + carry;
            carry = (x < a[lane].w[k]) | (y < x), sum.w[k] = y;
        }
        for (unsigned s = 0; s <= w; s++) same &= has(&sum, s) == !has(&final[lane], s);
        right += same;
    }
    printf("column-limit width %u sites %u ticks %u cases %u right %u\n", w, w + 1, w + 3, (unsigned)SG_LANES, right);
    sg_program_free(p);
    return 0;
}

/* ---- tables ---- */

enum { MAXPART = 512, MAXSRC = 17, MAXTAB = 8, POOLSIZE = 1 << 18, NEONMAX = 9 };
/* A source is input bit b written -1 - b, or output bit o of an earlier part p written 16p + o. */
typedef struct { uint8_t k, m; uint32_t entries; uint16_t *t; } lut;
typedef struct { uint8_t tab; int16_t src[MAXSRC]; } part;
typedef struct { unsigned parts, tabs, outs, bits, pooled; lut tab[MAXTAB]; part p[MAXPART]; int16_t out[MAXOUT]; uint16_t pool[POOLSIZE]; } lutnet;
static lutnet L, SMALL;
static uint16_t VAL[MAXPART];

/* One case by lookup. With a trace, the index each part read. */
static uint64_t lut_eval(const lutnet *n, uint64_t v, uint32_t *trace) {
    uint64_t sum = 0;
    for (unsigned p = 0; p < n->parts; p++) {
        const lut *t = &n->tab[n->p[p].tab];
        uint32_t index = 0;
        for (unsigned j = 0; j < t->k; j++) {
            const int s = n->p[p].src[j];
            index |= (uint32_t)(s < 0 ? v >> (-1 - s) & 1 : (uint64_t)VAL[s >> 4] >> (s & 15) & 1) << j;
        }
        VAL[p] = t->t[index];
        if (trace) trace[p] = index;
    }
    for (unsigned i = 0; i < n->outs; i++) {
        const int s = n->out[i];
        sum |= (s < 0 ? v >> (-1 - s) & 1 : (uint64_t)VAL[s >> 4] >> (s & 15) & 1) << i;
    }
    return sum;
}
static uint16_t *pooled(lutnet *n, uint32_t entries) {
    uint16_t *t = n->pool + n->pooled;
    n->pooled += entries;
    return n->pooled <= POOLSIZE ? t : NULL;
}
/* The nine gates a bit as 2-input tables that are the gate files' own answers. */
static int lut_gates(sg_runtime *rt, lutnet *n, unsigned w) {
    memset(n, 0, offsetof(lutnet, pool));
    if (adder(&X, w) || X.gates > MAXPART) return 1;
    n->bits = X.bits, n->parts = X.gates, n->outs = X.outs, n->tabs = FILES;
    for (unsigned f = 0; f < FILES; f++) {
        const alone *a = alone_of(rt, f, WINDOW);
        if (!a) return 1;
        n->tab[f] = (lut){2, 1, 4, pooled(n, 4)};
        for (unsigned i = 0; i < 4; i++) n->tab[f].t[i] = a->answers >> i & 1;
    }
    for (unsigned k = 0; k < X.gates; k++) {
        n->p[k].tab = X.g[k].file;
        for (unsigned j = 0; j < 2; j++) n->p[k].src[j] = (int16_t)(X.g[k].src[j] < 0 ? X.g[k].src[j] : 16 * X.g[k].src[j]);
    }
    for (unsigned i = 0; i < X.outs; i++) n->out[i] = (int16_t)(16 * X.out_gate[i]);
    return 0;
}
/* Slices of at most slice bits, each one table of 2z + 1 inputs: a, then b, then the carry in; z sum bits out and the carry. Each table is
 * the gate files' tables run on every entry. checked counts the entries that are also a + b + carry. slice 0 is the gates themselves. */
static int lut_form(sg_runtime *rt, lutnet *n, unsigned w, unsigned slice, unsigned long long *entries, unsigned long long *checked) {
    unsigned made[MAXSRC] = {0}; /* the table of each slice size, plus one */
    *entries = *checked = 0;
    if (!slice) {
        if (lut_gates(rt, n, w)) return 1;
        *entries = *checked = 4 * FILES;
        return 0;
    }
    memset(n, 0, offsetof(lutnet, pool));
    n->bits = 2 * w + 1;
    for (unsigned at = 0; at < w;) {
        const unsigned z = w - at < slice ? w - at : slice, k = 2 * z + 1;
        if (!made[z]) {
            lut *t = &n->tab[n->tabs];
            if (n->tabs == MAXTAB || k > MAXSRC || lut_gates(rt, &SMALL, z)) return 1;
            *t = (lut){(uint8_t)k, (uint8_t)(z + 1), 1u << k, pooled(n, 1u << k)};
            if (!t->t) return 1;
            for (uint32_t i = 0; i < t->entries; i++) t->t[i] = (uint16_t)lut_eval(&SMALL, i, NULL), *checked += t->t[i] == sum_of(i, z);
            *entries += t->entries, made[z] = ++n->tabs;
        }
        part *p = &n->p[n->parts];
        if (n->parts == MAXPART) return 1;
        p->tab = (uint8_t)(made[z] - 1);
        for (unsigned j = 0; j < z; j++) p->src[j] = (int16_t)(-1 - (int)(at + j)), p->src[z + j] = (int16_t)(-1 - (int)(w + at + j));
        p->src[2 * z] = (int16_t)(n->parts ? 16 * (n->parts - 1) + n->tab[n->p[n->parts - 1].tab].m - 1 : -1 - (int)(2 * w));
        for (unsigned j = 0; j < z; j++) n->out[n->outs++] = (int16_t)(16 * n->parts + j);
        at += z, n->parts++;
    }
    n->out[n->outs++] = (int16_t)(16 * (n->parts - 1) + n->tab[n->p[n->parts - 1].tab].m - 1);
    return 0;
}
static unsigned slice_of(unsigned inputs) { return inputs == 2 ? 0 : (inputs - 1) / 2; }
static int form_ok(unsigned inputs) { return inputs == 2 || inputs == 3 || inputs == 5 || inputs == 9 || inputs == 17; }
/* The network as bytes: "SGL1"; parts, tables, outputs and input bits; each table's inputs, outputs and entries, a byte an entry if it
 * fits; each part's table and sources; each output's source. */
static size_t lut_bytes(const lutnet *n, uint8_t *out) {
    uint8_t *b = out;
    memcpy(b, "SGL1", 4), b += 4;
    w16(&b, n->parts), w16(&b, n->tabs), w16(&b, n->outs), w16(&b, n->bits);
    for (unsigned t = 0; t < n->tabs; t++) {
        *b++ = n->tab[t].k, *b++ = n->tab[t].m;
        for (uint32_t i = 0; i < n->tab[t].entries; i++) if (n->tab[t].m > 8) w16(&b, n->tab[t].t[i]); else *b++ = (uint8_t)n->tab[t].t[i];
    }
    for (unsigned p = 0; p < n->parts; p++) {
        *b++ = n->p[p].tab;
        for (unsigned j = 0; j < n->tab[n->p[p].tab].k; j++) w16(&b, (uint16_t)n->p[p].src[j]);
    }
    for (unsigned i = 0; i < n->outs; i++) w16(&b, (uint16_t)n->out[i]);
    return (size_t)(b - out);
}

/* 128 cases at once: each signal is the cases where it is 1, and a table is a tree of selections on its inputs. */
#ifdef __aarch64__
typedef uint64x2_t wide;
static inline wide wide_all(unsigned on) { return vdupq_n_u64(on ? ~0ull : 0); }
static inline wide wide_pick(wide x, wide one, wide zero) { return vbslq_u64(x, one, zero); }
static inline wide wide_load(const uint64_t *w) { return vld1q_u64(w); }
static inline void wide_store(uint64_t *w, wide x) { vst1q_u64(w, x); }
#else
typedef struct { uint64_t w[2]; } wide;
static inline wide wide_all(unsigned on) { return (wide){{on ? ~0ull : 0, on ? ~0ull : 0}}; }
static inline wide wide_pick(wide x, wide one, wide zero) { return (wide){{(x.w[0] & one.w[0]) | (~x.w[0] & zero.w[0]), (x.w[1] & one.w[1]) | (~x.w[1] & zero.w[1])}}; }
static inline wide wide_load(const uint64_t *w) { return (wide){{w[0], w[1]}}; }
static inline void wide_store(uint64_t *w, wide x) { w[0] = x.w[0], w[1] = x.w[1]; }
#endif
static sg_lanes LANE_IN[64], LANE_OUT[MAXOUT];
static void lanes_of(const uint64_t *v, unsigned lanes, unsigned bits) {
    for (unsigned b = 0; b < bits; b++) {
        LANE_IN[b] = (sg_lanes){{0, 0}};
        for (unsigned lane = 0; lane < lanes; lane++) LANE_IN[b].w[lane / 64] |= (v[lane] >> b & 1) << lane % 64;
    }
}
/* 1 if a table is too large to work this way. */
static int lut_lanes(const lutnet *n) {
    static wide signal[MAXPART][NEONMAX], node[1 << NEONMAX];
    wide x[NEONMAX];
    for (unsigned p = 0; p < n->parts; p++) {
        const lut *t = &n->tab[n->p[p].tab];
        if (t->k > NEONMAX) return 1;
        for (unsigned j = 0; j < t->k; j++) {
            const int s = n->p[p].src[j];
            x[j] = s < 0 ? wide_load(LANE_IN[-1 - s].w) : signal[s >> 4][s & 15];
        }
        for (unsigned o = 0; o < t->m; o++) {
            for (uint32_t i = 0; i < t->entries; i++) node[i] = wide_all(t->t[i] >> o & 1);
            for (unsigned j = 0; j < t->k; j++)
                for (uint32_t i = 0; i < t->entries >> (j + 1); i++) node[i] = wide_pick(x[j], node[2 * i + 1], node[2 * i]);
            signal[p][o] = node[0];
        }
    }
    for (unsigned i = 0; i < n->outs; i++) {
        const int s = n->out[i];
        wide_store(LANE_OUT[i].w, s < 0 ? wide_load(LANE_IN[-1 - s].w) : signal[s >> 4][s & 15]);
    }
    return 0;
}
/* cases; right by lookup; right 128 at once, where the tables allow it */
static int lut_sound(sg_runtime *rt, unsigned inputs, unsigned w, const char *how) {
    const int every = !strcmp(how, "all");
    const unsigned long long drawn = every ? 0 : strtoull(how, NULL, 10), total = every ? 1ull << (2 * w + 1) : drawn + NAMED;
    unsigned long long entries, checked, t[3] = {0};
    int vector = 1;
    if (!form_ok(inputs) || 2 * w + 1 > 63 || lut_form(rt, &L, w, slice_of(inputs), &entries, &checked)) return 1;
    rng_state = 20261224u + w;
    for (unsigned long long first = 0; first < total; first += SG_LANES) {
        const unsigned lanes = total - first < SG_LANES ? (unsigned)(total - first) : SG_LANES;
        uint64_t v[SG_LANES];
        for (unsigned lane = 0; lane < lanes; lane++) v[lane] = case_of(every, first + lane, drawn, w), t[1] += lut_eval(&L, v[lane], NULL) == sum_of(v[lane], w);
        lanes_of(v, lanes, L.bits);
        if (vector && lut_lanes(&L)) vector = 0;
        for (unsigned lane = 0; vector && lane < lanes; lane++) {
            uint64_t got = 0;
            for (unsigned i = 0; i < L.outs; i++) got |= (LANE_OUT[i].w[lane / 64] >> lane % 64 & 1) << i;
            t[2] += got == sum_of(v[lane], w);
        }
        t[0] += lanes;
    }
    printf("lut L%u width %u %s parts %u tables %u entries %llu entries-that-add %llu cases %llu lookup %llu", inputs, w, every ? "every" : "drawn", L.parts, L.tabs,
           entries, checked, t[0], t[1]);
    if (vector) printf(" at-once %llu\n", t[2]); else printf(" at-once none\n");
    return 0;
}

/* ---- time ---- */

static const sg_program *TIMED;
static sg_runtime *TIMER;
static uint64_t CASES[SG_LANES];
static uint32_t TRACE[SG_LANES][MAXPART];
static unsigned time_answer(void) { return (unsigned)run_net(TIMER, &N, TIMED, CASES, SG_LANES, 0, &O); }
static unsigned time_all(void) { return (unsigned)run_net(TIMER, &N, TIMED, CASES, SG_LANES, 1, &O); }
static unsigned time_check(void) {
    uint64_t ans[2], exh[2], fin[2], failed[2], a2[2], spa[2], f2[2], x2[2];
    refer_column(CASES, SG_LANES);
    differ(&N, &O, SG_LANES, want, want_final, ans, exh, fin, failed);
    gather(&N);
    differ_sparse(&N, &O, SG_LANES, want2, want_final2, a2, spa, f2, x2);
    return popcount2(exh) + popcount2(spa) + popcount2(fin) + popcount2(failed);
}
static uint64_t time_lookup(void) {
    uint64_t sink = 0;
    for (unsigned lane = 0; lane < SG_LANES; lane++) sink += lut_eval(&L, CASES[lane], NULL);
    return sink;
}
static uint64_t time_trace(void) {
    uint64_t sink = 0;
    for (unsigned lane = 0; lane < SG_LANES; lane++) sink += lut_eval(&L, CASES[lane], TRACE[lane]);
    return sink;
}
static uint64_t time_form(void) {
    lanes_of(CASES, SG_LANES, L.bits);
    return LANE_IN[0].w[0];
}
static uint64_t time_lanes(void) {
    lanes_of(CASES, SG_LANES, L.bits);
    return (uint64_t)lut_lanes(&L) + LANE_OUT[0].w[0];
}
static int time_three(sg_runtime *rt, unsigned w, unsigned loops) {
    static const unsigned forms[] = {2, 3, 5, 9, 17};
    const char *call;
    sg_error why;
    sg_program *p;
    double answer, all, check, c_once, forming = 0;
    volatile uint64_t sink = 0;
    if (build_column(rt, w, 0) || !(p = make(&N, &call, &why))) return 1;
    rng_state = 20261224u + w;
    draw_cases(CASES, N.bits);
    TIMED = p, TIMER = rt;
    TIME(answer, loops, sink += time_answer());
    TIME(all, loops, sink += time_all());
    TIME(check, loops, sink += time_check());
    if (time_check()) return 1;
    TIME(c_once, 1000u * loops, sink += ref_all(CASES, w, 1));
    printf("{\"width\": %u, \"backend\": \"%s\", \"column\": {\"sites\": %u, \"ticks\": %u, \"links\": %u, \"pulses\": %u, \"description_bytes\": %zu, \"proof_cases\": 2, "
           "\"site_ticks\": %u, \"ns\": {\"answer\": %.2f, \"read_all\": %.2f, \"check\": %.2f}}, \"c_ns\": %.4f, \"tables\": {",
           w, getenv("ADDER_BACKEND") ? getenv("ADDER_BACKEND") : HOST, N.sites, N.ticks, N.links, N.pulses, describe(&N, DESC), N.ticks * N.sites, answer / SG_LANES,
           all / SG_LANES, check / SG_LANES, c_once / SG_LANES);
    sg_program_free(p);
    for (unsigned f = 0; f < sizeof forms / sizeof *forms; f++) {
        unsigned long long entries, checked;
        double lookup, trace, at_once = 0;
        if (lut_form(rt, &L, w, slice_of(forms[f]), &entries, &checked)) return 1;
        const int vector = !lut_lanes(&L);
        TIME(lookup, 10u * loops, sink += time_lookup());
        TIME(trace, 10u * loops, sink += time_trace());
        if (vector) TIME(at_once, 10u * loops, sink += time_lanes());
        if (!f) TIME(forming, 10u * loops, sink += time_form());
        printf("%s\"L%u\": {\"parts\": %u, \"tables\": %u, \"entries\": %llu, \"description_bytes\": %zu, \"ns\": {\"lookup\": %.2f, \"lookup_with_trace\": %.2f, \"at_once\": ",
               f ? ", " : "", forms[f], L.parts, L.tabs, entries, lut_bytes(&L, (uint8_t *)SEEN), lookup / SG_LANES, trace / SG_LANES);
        if (vector) printf("%.2f}}", at_once / SG_LANES); else printf("null}}");
    }
    printf("}, \"forming_128_cases_ns\": %.2f}\n", forming / SG_LANES);
    return 0;
}

/* ---- what one case reveals ---- */

/* For each kind: tried; refused; that run; harmful, with a wrong sum on some case that did not fail. Then over the cases of the harmful:
 * cases; that failed; with a wrong sum; with that or a wrong final switch; with those or a different reading at the places; with a wrong sum
 * or a different whole exhaust; with any of them. Then the changes that are not harmful: those the switches, the places or a failure show
 * on some case; those only the whole exhaust shows; those nothing shows. In a column the sum is the final switches. */
static void judge3(sg_runtime *rt, const change *g, const uint64_t *v, unsigned lanes, unsigned w, unsigned stride) {
    unsigned long long *t = tally[g->kind];
    uint64_t ans[2], exh[2], fin[2], failed[2], a2[2], spa[2], f2[2], x2[2], ok[2], level[5][2];
    const char *call;
    sg_error why;
    sg_program *p;
    (void)w, (void)stride;
    t[0]++;
    apply(g);
    if (!(p = make(&X, &call, &why))) { t[1]++; return; }
    const int bad = run_net(rt, &X, p, v, lanes, 1, &O);
    sg_program_free(p);
    if (bad) { t[1]++; return; }
    differ(&X, &O, lanes, want, want_final, ans, exh, fin, failed);
    gather(&X);
    differ_sparse(&X, &O, lanes, want2, want_final2, a2, spa, f2, x2);
    for (unsigned q = 0; q < 2; q++) {
        const uint64_t ran = q ? (lanes <= 64 ? 0 : lanes < 128 ? bit(lanes) - 1 : ~0ull) : (lanes < 64 ? bit(lanes) - 1 : ~0ull);
        if (X.column) ans[q] = fin[q];
        ok[q] = ran & ~failed[q];
        level[0][q] = ok[q] & ans[q], level[1][q] = ok[q] & (ans[q] | fin[q]), level[2][q] = ok[q] & (ans[q] | fin[q] | spa[q]);
        level[3][q] = ok[q] & (ans[q] | exh[q]), level[4][q] = ok[q] & (ans[q] | fin[q] | spa[q] | exh[q]);
    }
    t[2]++;
    if (level[0][0] | level[0][1]) {
        t[3]++, t[4] += lanes, t[5] += popcount2(failed);
        for (unsigned e = 0; e < 5; e++) t[6 + e] += popcount2(level[e]);
    } else if (failed[0] | failed[1] | level[2][0] | level[2][1]) t[11]++;
    else if (level[4][0] | level[4][1]) t[12]++;
    else t[13]++;
}
static const sweeper REVEAL_GATES = {build_gates_places, refer_both, judge3, "reveal gates", 14}, REVEAL_COLUMN = {build_column, refer_column, judge3, "reveal column", 14};

/* Every one-element change to a table network: one bit of one entry flipped; one input of one part taken from any other input or earlier
 * part; one output taken from anywhere else. For each sort: changes; harmful; over the cases of the harmful: cases, with a wrong sum, with
 * that or a different trace; then the changes that are not harmful: those the trace shows on some case, and those it does not. */
static int lut_faults(sg_runtime *rt, unsigned inputs, unsigned w, const char *how) {
    static const char *const sort[3] = {"entry", "input", "output"};
    static uint32_t ref[SG_LANES][MAXPART], now[MAXPART];
    const int every = !strcmp(how, "all");
    unsigned long long entries, checked, t[3][7] = {{0}};
    uint64_t v[SG_LANES], sum[SG_LANES];
    if (!form_ok(inputs) || 2 * w + 1 > 63 || (every && 2 * w + 1 > 7) || lut_form(rt, &L, w, slice_of(inputs), &entries, &checked)) return 1;
    const unsigned cases = every ? 1u << L.bits : SG_LANES;
    rng_state = 20261224u + 1000u * w;
    for (unsigned c = 0; c < cases; c++) v[c] = every ? c : step() & ((1ull << L.bits) - 1), sum[c] = lut_eval(&L, v[c], ref[c]);
    for (unsigned c = 0; c < cases; c++) if (sum[c] != sum_of(v[c], w)) return 1;
#define TRY_IT(kind) do { \
        unsigned wrong = 0, shown = 0; \
        for (unsigned c = 0; c < cases; c++) { \
            const int off = lut_eval(&L, v[c], now) != sum[c]; \
            wrong += off, shown += off || memcmp(now, ref[c], L.parts * sizeof *now); \
        } \
        t[kind][0]++; \
        if (wrong) t[kind][1]++, t[kind][2] += cases, t[kind][3] += wrong, t[kind][4] += shown; \
        else if (shown) t[kind][5]++; \
        else t[kind][6]++; \
    } while (0)
    for (unsigned k = 0; k < L.tabs; k++)
        for (uint32_t i = 0; i < L.tab[k].entries; i++)
            for (unsigned o = 0; o < L.tab[k].m; o++) {
                L.tab[k].t[i] ^= (uint16_t)(1u << o);
                TRY_IT(0);
                L.tab[k].t[i] ^= (uint16_t)(1u << o);
            }
    for (unsigned p = 0; p < L.parts; p++)
        for (unsigned j = 0; j < L.tab[L.p[p].tab].k; j++) {
            const int16_t was = L.p[p].src[j];
            for (int s = -(int)L.bits; s < (int)(16 * p); s++) {
                if (s == was || (s >= 0 && (unsigned)(s & 15) >= L.tab[L.p[s >> 4].tab].m)) continue;
                L.p[p].src[j] = (int16_t)s;
                TRY_IT(1);
            }
            L.p[p].src[j] = was;
        }
    for (unsigned i = 0; i < L.outs; i++) {
        const int16_t was = L.out[i];
        for (int s = -(int)L.bits; s < (int)(16 * L.parts); s++) {
            if (s == was || (s >= 0 && (unsigned)(s & 15) >= L.tab[L.p[s >> 4].tab].m)) continue;
            L.out[i] = (int16_t)s;
            TRY_IT(2);
        }
        L.out[i] = was;
    }
#undef TRY_IT
    for (unsigned k = 0; k < 3; k++) {
        printf("lut-faults L%u width %u %s cases %u %s", inputs, w, every ? "every" : "drawn", cases, sort[k]);
        for (unsigned q = 0; q < 7; q++) printf(" %llu", t[k][q]);
        printf("\n");
    }
    return 0;
}

int main(int argc, char **argv) {
    static uint8_t buf[MAXFILE];
    size_t sect[SECTIONS + 1];
    char path[512];
    if (argc < 3) { fprintf(stderr, "usage: three DIR column-limit | column-sound W all|N | column-dump W all|N | lut-sound FORM W all|N | time W LOOPS |\n             reveal gates|column W STRIDE all|N|changes SHARD SHARDS | lut-faults FORM W all|128\n"); return 2; }
    sg_runtime *rt = open_backend(getenv("ADDER_BACKEND") ? getenv("ADDER_BACKEND") : HOST);
    for (unsigned f = 0; f < FILES; f++) {
        snprintf(path, sizeof path, "%s/%s.cell", argv[1], file_name[f]);
        const size_t n = load(path, buf);
        if (verify(rt, buf, n) || !parse(buf, n - TAIL, &GATE[f], sect) || GATE[f].taps != 1 || GATE[f].starts != 1 || GATE[f].bits != 2 || GATE[f].sites > 8) return 1;
        for (unsigned i = 0; i < GATE[f].conds; i++) if (GATE[f].when[i].value != 1) return 1;
    }
    int r = 2;
    if (!strcmp(argv[2], "column-limit") && argc == 3) r = column_limit(rt);
    else if (!strcmp(argv[2], "column-sound") && argc == 5) r = column_sound(rt, (unsigned)atoi(argv[3]), argv[4]);
    else if (!strcmp(argv[2], "column-dump") && argc == 5) r = column_dump(rt, (unsigned)atoi(argv[3]), argv[4]);
    else if (!strcmp(argv[2], "lut-sound") && argc == 6) r = lut_sound(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5]);
    else if (!strcmp(argv[2], "time") && argc == 5) r = time_three(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]));
    else if (!strcmp(argv[2], "reveal") && argc == 9)
        r = sweep(rt, (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]), argv[6], (unsigned)atoi(argv[7]), (unsigned)atoi(argv[8]), !strcmp(argv[3], "column") ? &REVEAL_COLUMN : &REVEAL_GATES);
    else if (!strcmp(argv[2], "lut-faults") && argc == 6) r = lut_faults(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5]);
    sg_close(rt);
    return r;
}
