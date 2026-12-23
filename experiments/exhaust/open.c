/* For journal/exhaust_open.md. Built on the cell tool's reader and builder:
 * that file is included whole, with its main set aside. Every count here comes
 * from one observer: sg_execute_lanes with taps on every edge site on every
 * tick and on the declared taps.
 *
 *   open one FILE SHARD SHARDS [beyond]   every one-element change; with beyond, each
 *                                         one seen by neither is run on starts beyond the declared
 *   open tile FILE K SHARD SHARDS         the same sweep on K copies of FILE side by side
 *   open two FILE SHARD SHARDS            every pair of local changes to two elements
 *   open sample FILE N                    N random pairs of one-element changes
 *   open closed FILE -                    how many declared cases end in a declared start
 *   open after FILE OP... < escapes       what the operations OP make of an escape's wrong states
 *   open composite PATH LABEL SHARD SHARDS   the sweep on a composite of journal/closed_loop.md
 *   open confuse FILE SHARD SHARDS        whether a changed cell's exhaust is valid for another case
 *   open conceal FILE SHARD SHARDS        what an observer of some grids only can tell
 *   open wrong FILE - < escapes           the wrong states the escapes of FILE leave
 *   open scrub OP... < wrong states       the fewest probes, and the shortest sequence, that catch them all
 *   open concert FILE K SHARD SHARDS [held]  for K copies: distances between valid exhausts, and sessions an observer
 *                                         accepts who knows every input, and with held the start too
 *   open probes FILE -                    of every site on every tick, which the exhaust fixes
 *   open random FILE N                    the same for N cells with the links of FILE drawn at random
 *   open bare WIDTH HEIGHT                the same for a grid with no links, every start and every driven set
 *   open bench FILE REFERENCE LOOPS       time per case beside the C function of that name in ../cellfile/ref.c
 *   open join DIR sound GATES COUNT       chains of the gates in DIR: every one, or COUNT drawn; against their parts
 *   open join DIR faults GATES COUNT SHARD SHARDS   every one-element change of each chain */
#define main cell_main
#include "../cellfile/cell.c"
#undef main

enum { MAXEDGE = 64, MAXOBS = SG_TICKS * MAXEDGE + MAXT, STATUS = 0, ANSWER = 16, FINAL = 32 };

/* How a cell is observed, and where each part of a record of 128 runs lies:
 * words 0-15 the statuses, 16-31 the answers, then the final switches, then
 * for each tick and edge site the runs that leave north and those that leave east. */
typedef struct {
    unsigned nedge, ntaps, finw, exits, rec;
    uint16_t edge[MAXEDGE];
    uint8_t north[MAXEDGE], east[MAXEDGE];
    uint32_t edge_at[SG_TICKS], answer_at[MAXT];
    sg_point in[MAXC], tpl[MAXOBS];
} plan;
static plan P0, P1;

static int plan_of(const cell *c, plan *pl) {
    uint8_t north[SG_SITES] = {0}, east[SG_SITES] = {0};
    for (unsigned g = 0, at = 0; g < c->grids; g++) {
        unsigned gw = c->grid[g][0], size = gw * c->grid[g][1];
        for (unsigned k = 0; k < size; k++) north[at + k] = k + gw >= size, east[at + k] = k % gw == gw - 1;
        at += size;
    }
    pl->nedge = 0;
    for (unsigned i = 0; i < c->sites; i++) {
        if (!north[i] && !east[i]) continue;
        if (pl->nedge == MAXEDGE) return 1;
        pl->north[pl->nedge] = north[i], pl->east[pl->nedge] = east[i], pl->edge[pl->nedge++] = (uint16_t)i;
    }
    pl->ntaps = 0;
    for (unsigned t = 0; t < c->ticks; t++) {
        pl->edge_at[t] = pl->ntaps;
        for (unsigned e = 0; e < pl->nedge; e++) pl->tpl[pl->ntaps++] = (sg_point){(uint16_t)t, pl->edge[e], {{0, 0}}};
        for (unsigned i = 0; i < c->taps; i++)
            if (c->tap[i][0] == t) pl->answer_at[i] = pl->ntaps, pl->tpl[pl->ntaps++] = (sg_point){(uint16_t)t, c->tap[i][1], {{0, 0}}};
    }
    const unsigned values = 1u << c->bits;
    for (unsigned i = 0; i < c->conds; i++) {
        pl->in[i] = (sg_point){c->when[i].tick, c->when[i].site, {{0, 0}}};
        for (unsigned lane = 0; lane < SG_LANES; lane++)
            if (((lane & (values - 1)) >> c->when[i].bit & 1) == c->when[i].value) pl->in[i].lanes.w[lane / 64] |= bit(lane);
    }
    pl->finw = (c->sites + 63) / 64;
    pl->exits = FINAL + SG_LANES * pl->finw;
    pl->rec = pl->exits + 4 * c->ticks * pl->nedge;
    return 0;
}

/* n runs from the given starts; run k has input value k mod 2^bits. Returns 1 if the call is refused. */
static int observe(sg_runtime *rt, const cell *c, const plan *pl, const sg_program *p, const sg_plane *initial, unsigned n,
                   uint64_t *rec) {
    static sg_point taps[MAXOBS];
    sg_plane final[SG_LANES];
    sg_error status[SG_LANES];
    sg_lanes way[MAXEDGE];
    memcpy(taps, pl->tpl, pl->ntaps * sizeof *taps);
    memset(rec, 0, pl->rec * sizeof *rec);
    if (sg_execute_lanes(rt, p, initial, n, pl->in, c->conds, taps, pl->ntaps, final, status)) return 1;
    for (unsigned lane = 0; lane < n; lane++) {
        ((uint8_t *)(rec + STATUS))[lane] = (uint8_t)status[lane];
        for (unsigned w = 0; w < pl->finw; w++) rec[FINAL + lane * pl->finw + w] = final[lane].w[w];
    }
    for (unsigned i = 0; i < c->taps; i++)
        rec[ANSWER + 2 * i] = taps[pl->answer_at[i]].lanes.w[0], rec[ANSWER + 2 * i + 1] = taps[pl->answer_at[i]].lanes.w[1];
    for (unsigned e = 0; e < pl->nedge; e++) {
        way[e] = (sg_lanes){{0, 0}};
        for (unsigned lane = 0; lane < n; lane++) if (has(&initial[lane], pl->edge[e])) way[e].w[lane / 64] |= bit(lane);
    }
    uint64_t *x = rec + pl->exits;
    for (unsigned t = 0; t < c->ticks; t++)
        for (unsigned e = 0; e < pl->nedge; e++, x += 4)
            for (unsigned q = 0; q < 2; q++) {
                uint64_t active = taps[pl->edge_at[t] + e].lanes.w[q];
                x[q] = pl->north[e] ? active & ~way[e].w[q] : 0;
                x[2 + q] = pl->east[e] ? active & way[e].w[q] : 0;
                way[e].w[q] ^= active;
            }
    return 0;
}

/* Every declared case, 128 a record. Returns 0 if the cell builds and every case runs. */
static int declared(sg_runtime *rt, const cell *c, const plan *pl, uint64_t *recs) {
    sg_program *p = build(c);
    if (!p) return 1;
    const unsigned cases = c->starts << c->bits;
    int bad = 0;
    for (unsigned first = 0; !bad && first < cases; first += SG_LANES, recs += pl->rec) {
        unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
        sg_plane initial[SG_LANES];
        for (unsigned lane = 0; lane < n; lane++) initial[lane] = c->start[(first + lane) >> c->bits];
        bad = observe(rt, c, pl, p, initial, n, recs);
        for (unsigned w = 0; w < ANSWER; w++) bad |= recs[w] != 0;
    }
    sg_program_free(p);
    return bad;
}

static uint64_t *R0, *R1; /* the declared cases of the original and of a changed cell */
static unsigned batches;
/* -1 if the changed cell does not build or run every declared case; else 1
 * where an answer differs, 2 a final switch, 4 the exhaust. */
static int judge(sg_runtime *rt, cell *x) {
    qsort(x->when, x->conds, sizeof *x->when, by_slot);
    if (plan_of(x, &P1) || P1.rec != P0.rec || declared(rt, x, &P1, R1)) return -1;
    int flags = 0;
    for (unsigned b = 0; b < batches; b++) {
        const uint64_t *a = R0 + (size_t)b * P0.rec, *z = R1 + (size_t)b * P0.rec;
        flags |= memcmp(a + ANSWER, z + ANSWER, (FINAL - ANSWER) * 8) ? 1 : 0;
        flags |= memcmp(a + FINAL, z + FINAL, (P0.exits - FINAL) * 8) ? 2 : 0;
        flags |= memcmp(a + P0.exits, z + P0.exits, (P0.rec - P0.exits) * 8) ? 4 : 0;
    }
    return flags;
}

/* Starts beyond the declared ones: all of them for a small cell, else 65,536 from a fixed generator. */
static uint64_t *B0, wide[65536];
static unsigned long long beyond_cases;
static sg_plane start_of(const cell *c, unsigned long long q) {
    unsigned long long s = q >> c->bits;
    return (sg_plane){{c->sites <= 18 ? s : wide[s]}};
}
static int beyond_run(sg_runtime *rt, const cell *c, const plan *pl, uint64_t *keep) {
    static uint64_t one[FINAL + SG_LANES * SG_WORDS + 4 * SG_TICKS * MAXEDGE];
    sg_program *p = build(c);
    if (!p) return 0;
    int same = 1;
    for (unsigned long long first = 0, b = 0; same && first < beyond_cases; first += SG_LANES, b++) {
        unsigned n = beyond_cases - first < SG_LANES ? (unsigned)(beyond_cases - first) : SG_LANES;
        sg_plane initial[SG_LANES];
        for (unsigned lane = 0; lane < n; lane++) initial[lane] = start_of(c, first + lane);
        uint64_t *rec = keep ? keep + b * pl->rec : one;
        if (observe(rt, c, pl, p, initial, n, rec)) { same = 0; break; }
        if (!keep) same = !memcmp(rec, B0 + b * pl->rec, pl->rec * 8);
    }
    sg_program_free(p);
    return same;
}
static int beyond_start(sg_runtime *rt, const cell *c) {
    if (c->sites > 64) return 1;
    uint64_t rng = 20261222, mask = c->sites == 64 ? ~0ull : (1ull << c->sites) - 1;
    for (unsigned s = 0; s < 65536; s++) rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17, wide[s] = rng & mask;
    beyond_cases = (c->sites <= 18 ? 1ull << c->sites : 65536ull) << c->bits;
    B0 = malloc((size_t)((beyond_cases + SG_LANES - 1) / SG_LANES) * P0.rec * 8);
    return !B0 || !beyond_run(rt, c, &P0, B0);
}

enum { DELETE, MOVE_PULSE, MOVE_SOURCE, MOVE_DELIVERY, ADD_PULSE, ADD_LINK, KINDS };
static const char *const kind_name[KINDS] = {"delete", "move-pulse", "move-source", "move-delivery", "add-pulse", "add-link"};
typedef struct { uint8_t kind, element; uint16_t index, a, b, c, d; } change;

static void apply(cell *x, const change *g) {
    unsigned k = g->index;
    switch (g->kind) {
    case DELETE:
        if (g->element == 'f') memmove(x->pulse[k], x->pulse[k + 1], (--x->fixed - k) * sizeof *x->pulse);
        else if (g->element == 'c') memmove(&x->when[k], &x->when[k + 1], (--x->conds - k) * sizeof *x->when);
        else memmove(x->link[k], x->link[k + 1], (--x->links - k) * sizeof *x->link);
        break;
    case MOVE_PULSE:
        if (g->element == 'f') x->pulse[k][0] = g->a, x->pulse[k][1] = g->b;
        else x->when[k].tick = g->a, x->when[k].site = g->b;
        break;
    case MOVE_SOURCE: x->link[k][0] = g->a, x->link[k][1] = g->b; break;
    case MOVE_DELIVERY: x->link[k][2] = g->a, x->link[k][3] = g->b; break;
    case ADD_PULSE: x->pulse[x->fixed][0] = g->a, x->pulse[x->fixed++][1] = g->b; break;
    default: {
        uint16_t l[4] = {g->a, g->b, g->c, g->d};
        memcpy(x->link[x->links++], l, sizeof l);
    }
    }
}

static change *list;
static size_t listed, room;
static void add(int kind, char element, unsigned index, unsigned a, unsigned b, unsigned c, unsigned d) {
    if (listed == room && !(list = realloc(list, (room = room ? 2 * room : 4096) * sizeof *list))) exit(2);
    list[listed++] = (change){(uint8_t)kind, (uint8_t)element, (uint16_t)index, (uint16_t)a, (uint16_t)b, (uint16_t)c, (uint16_t)d};
}
/* Every one-element change, in the order of the closure's sweep. */
static void all_changes(const cell *c, int additions) {
    const unsigned T = c->ticks, S = c->sites;
    listed = 0;
    for (unsigned k = 0; k < c->fixed; k++) {
        add(DELETE, 'f', k, 0, 0, 0, 0);
        for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++)
            if (t != c->pulse[k][0] || s != c->pulse[k][1]) add(MOVE_PULSE, 'f', k, t, s, 0, 0);
    }
    for (unsigned k = 0; k < c->conds; k++) {
        add(DELETE, 'c', k, 0, 0, 0, 0);
        for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++)
            if (t != c->when[k].tick || s != c->when[k].site) add(MOVE_PULSE, 'c', k, t, s, 0, 0);
    }
    for (unsigned k = 0; k < c->links; k++) {
        add(DELETE, 'l', k, 0, 0, 0, 0);
        for (unsigned end = 0; end < 2; end++)
            for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++)
                if (t != c->link[k][2 * end] || s != c->link[k][2 * end + 1])
                    add(end ? MOVE_DELIVERY : MOVE_SOURCE, 'l', k, t, s, 0, 0);
    }
    if (!additions) return;
    for (unsigned t = 0; c->fixed < MAXF && t < T; t++) for (unsigned s = 0; s < S; s++) add(ADD_PULSE, 'f', c->fixed, t, s, 0, 0);
    for (unsigned t = 0; c->links < MAXL && t < T; t++) for (unsigned s = 0; s < S; s++)
        for (unsigned t2 = 0; t2 < T; t2++) for (unsigned s2 = 0; s2 < S; s2++) add(ADD_LINK, 'l', c->links, t, s, t2, s2);
}
/* Deletions, and each field of each element moved by one. */
static void nudge(const cell *c, int kind, char element, unsigned k, unsigned t, unsigned s) {
    if (t > 0) add(kind, element, k, t - 1, s, 0, 0);
    if (t + 1 < c->ticks) add(kind, element, k, t + 1, s, 0, 0);
    if (s > 0) add(kind, element, k, t, s - 1, 0, 0);
    if (s + 1 < c->sites) add(kind, element, k, t, s + 1, 0, 0);
}
static void local_changes(const cell *c) {
    listed = 0;
    for (unsigned k = 0; k < c->fixed; k++) add(DELETE, 'f', k, 0, 0, 0, 0), nudge(c, MOVE_PULSE, 'f', k, c->pulse[k][0], c->pulse[k][1]);
    for (unsigned k = 0; k < c->conds; k++) add(DELETE, 'c', k, 0, 0, 0, 0), nudge(c, MOVE_PULSE, 'c', k, c->when[k].tick, c->when[k].site);
    for (unsigned k = 0; k < c->links; k++) {
        add(DELETE, 'l', k, 0, 0, 0, 0);
        nudge(c, MOVE_SOURCE, 'l', k, c->link[k][0], c->link[k][1]);
        nudge(c, MOVE_DELIVERY, 'l', k, c->link[k][2], c->link[k][3]);
    }
}

static void show(const change *g) { printf(" %s %c %u %u %u %u %u", kind_name[g->kind], g->element, g->index, g->a, g->b, g->c, g->d); }

/* The original cell c: its plan, its declared cases, and room for a changed cell's. */
static int ready(sg_runtime *rt, const cell *c) {
    if (plan_of(c, &P0)) return 1;
    batches = ((c->starts << c->bits) + SG_LANES - 1) / SG_LANES;
    R0 = malloc((size_t)batches * P0.rec * 8), R1 = malloc((size_t)batches * P0.rec * 8);
    return !R0 || !R1 || declared(rt, c, &P0, R0);
}

/* tried, ran, outcome and exhaust, escapes, answer escapes, exhaust only, neither; then of neither: same, different */
static void sweep(sg_runtime *rt, const cell *c, const char *name, unsigned shard, unsigned shards, int beyond) {
    static cell x;
    unsigned long long tally[KINDS][9] = {{0}};
    all_changes(c, 1);
    for (size_t i = shard; i < listed; i += shards) {
        const change *g = &list[i];
        unsigned long long *k = tally[g->kind];
        x = *c;
        apply(&x, g);
        k[0]++;
        int r = judge(rt, &x);
        if (r < 0) continue;
        k[1]++;
        if (r & 3 && r & 4) k[2]++;
        else if (r & 3) {
            k[3]++, k[4] += r & 1;
            printf("escape %s", name), show(g), printf(" %s\n", r & 1 ? "answer" : "final");
        } else if (r & 4) k[5]++;
        else {
            k[6]++;
            if (beyond) k[beyond_run(rt, &x, &P1, NULL) ? 7 : 8]++;
        }
    }
    for (int k = 0; k < KINDS; k++) {
        printf("total %s %s", name, kind_name[k]);
        for (int q = 0; q < (beyond ? 9 : 7); q++) printf(" %llu", tally[k][q]);
        printf("\n");
    }
}

/* k copies of c side by side on their own grids, driven by the same input bits. */
static int tile(const cell *c, unsigned k, cell *out) {
    if (k * c->grids > MAXG || k * c->fixed > MAXF || k * c->conds > MAXC || k * c->links >= MAXL || k * c->taps > MAXT ||
        k * c->sites > SG_SITES || k > 4)
        return 1;
    memset(out, 0, sizeof *out);
    out->ticks = c->ticks, out->bits = c->bits, out->sites = k * c->sites;
    for (unsigned j = 0; j < k; j++) {
        unsigned off = j * c->sites;
        for (unsigned i = 0; i < c->grids; i++) memcpy(out->grid[out->grids++], c->grid[i], sizeof *c->grid);
        for (unsigned i = 0; i < c->fixed; i++) out->pulse[out->fixed][0] = c->pulse[i][0], out->pulse[out->fixed++][1] = (uint16_t)(off + c->pulse[i][1]);
        for (unsigned i = 0; i < c->conds; i++) out->when[out->conds] = c->when[i], out->when[out->conds++].site = (uint16_t)(off + c->when[i].site);
        for (unsigned i = 0; i < c->links; i++, out->links++)
            out->link[out->links][0] = c->link[i][0], out->link[out->links][1] = (uint16_t)(off + c->link[i][1]),
            out->link[out->links][2] = c->link[i][2], out->link[out->links][3] = (uint16_t)(off + c->link[i][3]);
        for (unsigned i = 0; i < c->taps; i++) out->tap[out->taps][0] = c->tap[i][0], out->tap[out->taps++][1] = (uint16_t)(off + c->tap[i][1]);
    }
    qsort(out->when, out->conds, sizeof *out->when, by_slot);
    /* every combination of the copies' starts if that is at most 256, else 256 from a fixed generator */
    unsigned long long combos = 1;
    for (unsigned j = 0; j < k; j++) combos *= c->starts;
    out->starts = combos <= MAXS ? (unsigned)combos : MAXS;
    uint64_t rng = 20261222u + k;
    for (unsigned s = 0; s < out->starts; s++) {
        unsigned long long pick = s;
        if (combos > MAXS) rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17, pick = rng % combos;
        for (unsigned j = 0; j < k; j++, pick /= c->starts)
            for (unsigned i = 0; i < c->sites; i++)
                if (has(&c->start[pick % c->starts], i)) out->start[s].w[(j * c->sites + i) / 64] |= 1ull << (j * c->sites + i) % 64;
    }
    return 0;
}

static int different_elements(const change *a, const change *b) { return a->element != b->element || a->index != b->index; }
/* Both changes at once: moves first, then deletions from the higher index down. */
static void apply_two(cell *x, const change *a, const change *b) {
    if (a->kind == DELETE && (b->kind != DELETE || b->index > a->index)) { const change *t = a; a = b, b = t; }
    apply(x, a), apply(x, b);
}
static unsigned long long pair_tally[7];
static void count_pair(sg_runtime *rt, const cell *c, const char *name, const change *a, const change *b) {
    static cell x;
    x = *c;
    apply_two(&x, a, b);
    pair_tally[0]++;
    int r = judge(rt, &x);
    if (r < 0) return;
    pair_tally[1]++;
    if (r & 3 && r & 4) pair_tally[2]++;
    else if (r & 3) {
        pair_tally[3]++, pair_tally[4] += r & 1;
        printf("escape %s", name), show(a), show(b), printf(" %s\n", r & 1 ? "answer" : "final");
    } else if (r & 4) pair_tally[5]++;
    else pair_tally[6]++;
}

/* The rest is for journal/exhaust_clear.md. */

/* A cell that agrees with nothing declared here: how many declared cases end in a declared start. */
static int closed(sg_runtime *rt, const cell *c, const char *name) {
    if (ready(rt, c)) return 1;
    unsigned cases = c->starts << c->bits, inside = 0;
    for (unsigned q = 0; q < cases; q++) {
        const uint64_t *f = R0 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw;
        unsigned found = 0;
        for (unsigned s = 0; !found && s < c->starts; s++) found = !memcmp(f, c->start[s].w, P0.finw * 8);
        inside += found;
    }
    printf("%s cases %u end_in_a_declared_start %u\n", name, cases, inside);
    return 0;
}

/* The operations that may follow, and one wrong state W beside the right one F. */
enum { MAXOPS = 2, DEPTH = 3 };
static cell op_cell[MAXOPS];
static plan op_plan[MAXOPS];
static sg_program *op_program[MAXOPS];
static unsigned ops;
typedef struct { unsigned tried, caught, by_exhaust, silent_healed, silent_wrong; int hidden[DEPTH + 1]; } next;
static void follow(sg_runtime *rt, const sg_plane *w, const sg_plane *f, unsigned depth, next *o) {
    static uint64_t rec[DEPTH + 1][2][FINAL + SG_LANES * SG_WORDS + 4 * SG_TICKS * MAXEDGE];
    for (unsigned j = 0; j < ops; j++) {
        const cell *c = &op_cell[j];
        const plan *pl = &op_plan[j];
        const unsigned values = 1u << c->bits;
        sg_plane start[2][SG_LANES];
        for (unsigned v = 0; v < values; v++) start[0][v] = *w, start[1][v] = *f;
        uint64_t *a = rec[depth][0], *b = rec[depth][1];
        if (observe(rt, c, pl, op_program[j], start[0], values, a) || observe(rt, c, pl, op_program[j], start[1], values, b)) exit(3);
        uint64_t exhaust[2] = {0, 0}, other[2] = {0, 0};
        for (unsigned k = pl->exits; k < pl->rec; k++) exhaust[k & 1] |= a[k] ^ b[k];
        for (unsigned k = ANSWER; k < FINAL; k++) other[k & 1] |= a[k] ^ b[k];
        for (unsigned v = 0; v < values; v++) {
            int st = ((const uint8_t *)a)[v] != ((const uint8_t *)b)[v], ex = (int)(exhaust[v / 64] >> v % 64 & 1),
                an = (int)(other[v / 64] >> v % 64 & 1);
            sg_plane wf = {{0}}, ff = {{0}};
            memcpy(wf.w, a + FINAL + v * pl->finw, pl->finw * 8), memcpy(ff.w, b + FINAL + v * pl->finw, pl->finw * 8);
            int wrong = memcmp(&wf, &ff, sizeof wf) != 0;
            if (depth == 1) {
                o->tried++;
                if (st || ex || an) o->caught++, o->by_exhaust += ex;
                else if (wrong) o->silent_wrong++;
                else o->silent_healed++;
            }
            if (st || ex || an || !wrong) continue;
            o->hidden[depth] = 1;
            if (depth < DEPTH) follow(rt, &wf, &ff, depth + 1, o);
        }
    }
}

static int parse_change(const char *line, char *name, change *g) {
    char kind[24], element;
    unsigned index, a, b, c, d;
    if (sscanf(line, "escape %63s %23s %c %u %u %u %u %u", name, kind, &element, &index, &a, &b, &c, &d) != 8) return 0;
    for (int k = 0; k < KINDS; k++)
        if (!strcmp(kind, kind_name[k])) {
            *g = (change){(uint8_t)k, (uint8_t)element, (uint16_t)index, (uint16_t)a, (uint16_t)b, (uint16_t)c, (uint16_t)d};
            return 1;
        }
    return 0;
}

/* For each escape of this cell on standard input: its wrong states, and what the next operations make of them. */
static int after(sg_runtime *rt, const cell *c, const char *name) {
    static cell x;
    char line[256], who[64];
    change g;
    if (ready(rt, c)) return 1;
    const unsigned cases = c->starts << c->bits;
    while (fgets(line, sizeof line, stdin)) {
        if (!parse_change(line, who, &g) || strcmp(who, name)) continue;
        x = *c;
        apply(&x, &g);
        if (judge(rt, &x) < 0) return 1;
        static sg_plane W[MAXS << MAXBITS], F[MAXS << MAXBITS];
        unsigned states = 0, with_catch = 0, with_exhaust_catch = 0, with_silent = 0, hidden[DEPTH + 1] = {0}, least = ~0u, most = 0, per = 0;
        for (unsigned q = 0; q < cases; q++) {
            sg_plane w = {{0}}, f = {{0}};
            memcpy(w.w, R1 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw, P0.finw * 8);
            memcpy(f.w, R0 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw, P0.finw * 8);
            if (!memcmp(&w, &f, sizeof w)) continue;
            unsigned seen = 0;
            for (unsigned k = 0; !seen && k < states; k++) seen = !memcmp(&W[k], &w, sizeof w) && !memcmp(&F[k], &f, sizeof f);
            if (seen) continue;
            W[states] = w, F[states++] = f;
            next o = {0};
            follow(rt, &w, &f, 1, &o);
            per = o.tried;
            with_catch += o.caught > 0, with_exhaust_catch += o.by_exhaust > 0, with_silent += o.caught < o.tried;
            if (o.caught < least) least = o.caught;
            if (o.caught > most) most = o.caught;
            for (unsigned k = 1; k <= DEPTH; k++) hidden[k] += (unsigned)o.hidden[k];
        }
        printf("%s %s %c %u %u %u %u %u | wrong states %u | caught by some next operation %u, through the exhaust %u | "
               "next operations that catch one: %u to %u of %u | with a silent next operation %u | "
               "still wrong and silent after 1, 2, 3 operations: %u %u %u\n",
               name, kind_name[g.kind], g.element, g.index, g.a, g.b, g.c, g.d, states, with_catch, with_exhaust_catch, least,
               most, per, with_silent, hidden[1], hidden[2], hidden[3]);
    }
    return 0;
}

/* A composite of journal/closed_loop.md as one cell, built as experiments/routing/loop.c builds it. */
typedef struct { unsigned n, t[16], s[16], m, lk[4][4]; } frame;
static int frame_pulses(FILE *f, frame *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > 16) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}
static int composite(const char *path, cell *c) {
    enum { OPT = 12, CELL = 9, X = 18, Y = 19 };
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 1; }
    unsigned base = 0, site[2] = {0, 0}, delta = 0, target = 1, yes[2] = {0, 0}, no[2] = {0, 0}, invt = 0;
    int inv = -1;
    frame router = {0}, cbase = {0}, links = {0}, ryes = {0}, rno = {0};
    char word[16], val[8];
    while (fscanf(f, "%15s", word) == 1) {
        int ok = 1;
        if (!strcmp(word, "layout")) ok = fscanf(f, "%u %u %u", &base, &site[0], &site[1]) == 3;
        else if (!strcmp(word, "route") || !strcmp(word, "source")) ok = fscanf(f, "%7s", val) == 1;
        else if (!strcmp(word, "offset")) ok = fscanf(f, "%u", &delta) == 1;
        else if (!strcmp(word, "target")) ok = fscanf(f, "%u", &target) == 1 && target < 2;
        else if (!strcmp(word, "router")) ok = frame_pulses(f, &router);
        else if (!strcmp(word, "yes")) ok = fscanf(f, "%u %u", &yes[0], &yes[1]) == 2;
        else if (!strcmp(word, "no")) ok = fscanf(f, "%u %u", &no[0], &no[1]) == 2;
        else if (!strcmp(word, "inverter")) { ok = fscanf(f, "%u", &invt) == 1; inv = (int)invt; }
        else if (!strcmp(word, "base")) ok = frame_pulses(f, &cbase);
        else if (!strcmp(word, "links")) {
            ok = fscanf(f, "%u", &links.m) == 1 && links.m <= 4;
            for (unsigned k = 0; ok && k < links.m; k++)
                ok = fscanf(f, "%u %u %u %u", &links.lk[k][0], &links.lk[k][1], &links.lk[k][2], &links.lk[k][3]) == 4;
        } else if (!strcmp(word, "routed_yes")) ok = frame_pulses(f, &ryes);
        else if (!strcmp(word, "routed_no")) ok = frame_pulses(f, &rno);
        else ok = 0;
        if (!ok) { fprintf(stderr, "%s: bad entry %s\n", path, word); return 1; }
    }
    fclose(f);
    memset(c, 0, sizeof *c);
    c->ticks = delta + OPT;
    if (inv >= 0 && (unsigned)inv + 5 > c->ticks) c->ticks = (unsigned)inv + 5;
    c->grids = 3, c->bits = 1, c->sites = 20, c->starts = 16;
    c->grid[0][0] = c->grid[0][1] = c->grid[1][0] = c->grid[1][1] = 3, c->grid[2][0] = 1, c->grid[2][1] = 2;
    const unsigned off = target * CELL, d = delta;
    for (unsigned k = 0; k < router.n; k++) add_pulse(c, router.t[k], router.s[k]);
    for (unsigned k = 0; k < cbase.n; k++) add_pulse(c, d + cbase.t[k], off + cbase.s[k]);
    add_cond(c, 0, 1, 0, 1), add_cond(c, 4, 1, 0, 0);
    for (unsigned k = 0; k < links.m; k++) add_link(c, d + links.lk[k][0], off + links.lk[k][1], d + links.lk[k][2], off + links.lk[k][3]);
    for (unsigned k = 0; k < ryes.n; k++) add_link(c, yes[0], yes[1], d + ryes.t[k], off + ryes.s[k]);
    for (unsigned k = 0; k < rno.n; k++) add_link(c, no[0], no[1], d + rno.t[k], off + rno.s[k]);
    if (inv >= 0) {
        unsigned t = (unsigned)inv;
        add_pulse(c, t + 1, X), add_pulse(c, t + 3, X);
        add_link(c, yes[0], yes[1], t, X), add_link(c, yes[0], yes[1], t + 2, X), add_link(c, t + 2, Y, t + 4, Y);
    }
    add_tap(c, yes[0], yes[1]), add_tap(c, no[0], no[1]);
    for (unsigned s = 0; s < 16; s++) {
        uint64_t one[2];
        for (unsigned h = 0; h < 2; h++) one[h] = base | (uint64_t)(s >> 2 * h & 1) << site[0] | (uint64_t)(s >> (2 * h + 1) & 1) << site[1];
        c->start[s] = (sg_plane){{one[0] | one[1] << CELL}};
    }
    return 0;
}

/* The rest is for journal/exhaust_verify.md. */

/* The exhaust of each declared case as a string of bits, one for each tick, edge site and direction. */
static unsigned key_bytes;
static void case_keys(const uint64_t *recs, uint8_t *keys) {
    const unsigned slots = (P0.rec - P0.exits) / 2;
    memset(keys, 0, (size_t)batches * SG_LANES * key_bytes);
    for (unsigned b = 0; b < batches; b++) {
        const uint64_t *x = recs + (size_t)b * P0.rec + P0.exits;
        for (unsigned k = 0; k < slots; k++)
            for (unsigned q = 0; q < 2; q++)
                for (uint64_t w = x[2 * k + q]; w; w &= w - 1)
                    keys[((size_t)b * SG_LANES + 64 * q + (unsigned)__builtin_ctzll(w)) * key_bytes + k / 8] |= (uint8_t)(1u << k % 8);
    }
}
static unsigned answer_of(const uint64_t *recs, unsigned q) {
    const uint64_t *a = recs + (size_t)(q / SG_LANES) * P0.rec + ANSWER;
    unsigned lane = q % SG_LANES, out = 0;
    for (unsigned i = 0; i < MAXT; i++) out |= (unsigned)(a[2 * i + lane / 64] >> lane % 64 & 1) << i;
    return out;
}
static uint8_t *K0, *K1;
static int by_key(const void *a, const void *b) { return memcmp(K0 + (size_t)*(const unsigned *)a * key_bytes, K0 + (size_t)*(const unsigned *)b * key_bytes, key_bytes); }

/* Part 1. One line: changes that run, their cases, cases with a changed
 * exhaust, of those in the valid set; accepted by the blind observer, and
 * with a wrong answer; accepted by the one who knows the input, and with a
 * wrong answer; changes with a wrong-answer impersonation for each observer. */
static int confuse(sg_runtime *rt, const cell *c, const char *name, unsigned shard, unsigned shards) {
    static cell x;
    static unsigned order[MAXS << MAXBITS], group_of[MAXS << MAXBITS], group_answer[MAXS << MAXBITS];
    static uint64_t group_values[MAXS << MAXBITS][2];
    if (ready(rt, c)) return 1;
    const unsigned cases = c->starts << c->bits, values = 1u << c->bits;
    key_bytes = ((P0.rec - P0.exits) / 2 + 7) / 8;
    K0 = malloc((size_t)batches * SG_LANES * key_bytes), K1 = malloc((size_t)batches * SG_LANES * key_bytes);
    if (!K0 || !K1) return 1;
    case_keys(R0, K0);
    for (unsigned q = 0; q < cases; q++) order[q] = q;
    qsort(order, cases, sizeof *order, by_key);
    unsigned groups = 0;
    for (unsigned i = 0; i < cases; i++) {
        unsigned q = order[i];
        if (!i || by_key(&order[i - 1], &order[i])) group_of[groups] = q, group_answer[groups] = answer_of(R0, q), groups++;
        else if (group_answer[groups - 1] != answer_of(R0, q)) { fprintf(stderr, "%s: an exhaust with two answers\n", name); return 1; }
        group_values[groups - 1][(q & (values - 1)) / 64] |= 1ull << (q & (values - 1)) % 64;
    }
    unsigned long long t[10] = {0};
    all_changes(c, 1);
    for (size_t i = shard; i < listed; i += shards) {
        x = *c;
        apply(&x, &list[i]);
        if (judge(rt, &x) < 0) continue;
        case_keys(R1, K1);
        t[0]++, t[1] += cases;
        unsigned any0 = 0, any1 = 0;
        for (unsigned q = 0; q < cases; q++) {
            const uint8_t *k = K1 + (size_t)q * key_bytes;
            if (!memcmp(k, K0 + (size_t)q * key_bytes, key_bytes)) continue;
            t[2]++;
            unsigned lo = 0, hi = groups;
            while (lo < hi) { /* the first group whose exhaust is not below this one */
                unsigned mid = (lo + hi) / 2;
                if (memcmp(K0 + (size_t)group_of[mid] * key_bytes, k, key_bytes) < 0) lo = mid + 1; else hi = mid;
            }
            if (lo == groups || memcmp(K0 + (size_t)group_of[lo] * key_bytes, k, key_bytes)) continue;
            t[3]++;
            unsigned answer = answer_of(R1, q), v = q & (values - 1);
            if (answer != group_answer[lo]) continue;
            unsigned wrong = answer != answer_of(R0, q), with_input = (unsigned)(group_values[lo][v / 64] >> v % 64 & 1);
            t[4]++, t[5] += wrong, t[6] += with_input, t[7] += with_input & wrong;
            any0 |= wrong, any1 |= with_input & wrong;
        }
        t[8] += any0, t[9] += any1;
    }
    printf("total %s %u", name, groups);
    for (int k = 0; k < 10; k++) printf(" %llu", t[k]);
    printf("\n");
    return 0;
}

/* Part 2. For each set of grids the observer may see: the distinct
 * restricted exhausts and those with two answers (shard 0 only); then, for
 * every change that runs, a count by the grids and directions in which its
 * exhaust differs and by whether an answer or a final switch does. */
static int conceal(sg_runtime *rt, const cell *c, const char *name, unsigned shard, unsigned shards) {
    static cell x;
    static unsigned order[MAXS << MAXBITS];
    static unsigned long long bucket[1 << 12];
    if (ready(rt, c) || c->grids > 8) return 1;
    const unsigned cases = c->starts << c->bits, slots = (P0.rec - P0.exits) / 2, te = c->ticks * P0.nedge;
    uint8_t grid_of[MAXEDGE];
    for (unsigned e = 0; e < P0.nedge; e++) {
        unsigned g = 0, at = 0;
        while (P0.edge[e] >= at + (unsigned)c->grid[g][0] * c->grid[g][1]) at += (unsigned)c->grid[g][0] * c->grid[g][1], g++;
        grid_of[e] = (uint8_t)g;
    }
    if (!shard) {
        key_bytes = (slots + 7) / 8;
        uint8_t *full = malloc((size_t)batches * SG_LANES * key_bytes);
        K0 = malloc((size_t)batches * SG_LANES * key_bytes);
        if (!full || !K0) return 1;
        case_keys(R0, full);
        /* sets of grids as bits 0-7; then north alone (256) and east alone (512) */
        for (unsigned set = 1; set < (1u << c->grids) + 2; set++) {
            unsigned grids = set < 1u << c->grids ? set : (1u << c->grids) - 1, dirs = set < 1u << c->grids ? 3 : set == 1u << c->grids ? 1 : 2;
            memset(K0, 0, (size_t)batches * SG_LANES * key_bytes);
            for (unsigned k = 0; k < slots; k++)
                if (grids >> grid_of[(k / 2) % P0.nedge] & 1 && dirs >> (k & 1) & 1)
                    for (unsigned q = 0; q < cases; q++) K0[(size_t)q * key_bytes + k / 8] |= full[(size_t)q * key_bytes + k / 8] & (uint8_t)(1u << k % 8);
            for (unsigned q = 0; q < cases; q++) order[q] = q;
            qsort(order, cases, sizeof *order, by_key);
            unsigned distinct = 0, mixed = 0, open = 0;
            for (unsigned i = 0; i < cases; i++) {
                if (!i || by_key(&order[i - 1], &order[i])) distinct++, open = 0;
                else if (!open && answer_of(R0, order[i]) != answer_of(R0, order[i - 1])) mixed++, open = 1;
            }
            printf("seen %s %u %u %u %u\n", name, grids, dirs, distinct, mixed);
        }
    }
    all_changes(c, 1);
    for (size_t i = shard; i < listed; i += shards) {
        x = *c;
        apply(&x, &list[i]);
        int r = judge(rt, &x);
        if (r < 0) continue;
        unsigned grids = 0, dirs = 0;
        for (unsigned b = 0; b < batches; b++) {
            const uint64_t *a = R0 + (size_t)b * P0.rec + P0.exits, *z = R1 + (size_t)b * P0.rec + P0.exits;
            for (unsigned k = 0; k < te; k++) {
                unsigned n = (a[4 * k] ^ z[4 * k]) | (a[4 * k + 1] ^ z[4 * k + 1]) ? 1 : 0, e = (a[4 * k + 2] ^ z[4 * k + 2]) | (a[4 * k + 3] ^ z[4 * k + 3]) ? 2 : 0;
                if (n | e) grids |= 1u << grid_of[k % P0.nedge], dirs |= n | e;
            }
        }
        bucket[grids | dirs << 8 | (unsigned)(r & 3) << 10]++;
    }
    for (unsigned k = 0; k < 1 << 12; k++)
        if (bucket[k]) printf("bucket %s %u %u %u %u %llu\n", name, k & 255, k >> 8 & 3, k >> 10 & 1, k >> 11 & 1, bucket[k]);
    return 0;
}

/* Part 3. One probe (operation j, input value v) on a wrong state w beside the right one f. */
typedef struct { sg_plane w, f; } pair;
static void probe(sg_runtime *rt, unsigned j, const pair *p, uint8_t *caught, pair *then) {
    static uint64_t rec[2][FINAL + SG_LANES * SG_WORDS + 4 * SG_TICKS * MAXEDGE];
    const cell *c = &op_cell[j];
    const plan *pl = &op_plan[j];
    const unsigned values = 1u << c->bits;
    sg_plane start[2][SG_LANES];
    for (unsigned v = 0; v < values; v++) start[0][v] = p->w, start[1][v] = p->f;
    if (observe(rt, c, pl, op_program[j], start[0], values, rec[0]) || observe(rt, c, pl, op_program[j], start[1], values, rec[1])) exit(3);
    uint64_t differ[2] = {0, 0};
    for (unsigned k = ANSWER; k < FINAL; k++) differ[k & 1] |= rec[0][k] ^ rec[1][k];
    for (unsigned k = pl->exits; k < pl->rec; k++) differ[k & 1] |= rec[0][k] ^ rec[1][k];
    for (unsigned v = 0; v < values; v++) {
        caught[v] = ((const uint8_t *)rec[0])[v] != ((const uint8_t *)rec[1])[v] || (differ[v / 64] >> v % 64 & 1);
        then[v] = (pair){{{0}}, {{0}}};
        memcpy(then[v].w.w, rec[0] + FINAL + v * pl->finw, pl->finw * 8), memcpy(then[v].f.w, rec[1] + FINAL + v * pl->finw, pl->finw * 8);
    }
}
static unsigned long long scrubs;
static unsigned scrub_example[8], scrub_now[8], scrub_have;
/* How many sequences of the given length, continuing this one, catch every pair left. */
static void sequences(sg_runtime *rt, const pair *left, unsigned n, unsigned at, unsigned length, unsigned probes) {
    if (!n) {
        unsigned long long rest = 1;
        for (unsigned k = at; k < length; k++) rest *= probes;
        if (!scrub_have) { memcpy(scrub_example, scrub_now, sizeof scrub_now); for (unsigned k = at; k < length; k++) scrub_example[k] = 0; scrub_have = 1; }
        scrubs += rest;
        return;
    }
    if (at == length) return;
    for (unsigned j = 0, first = 0; j < ops; first += 1u << op_cell[j].bits, j++) {
        const unsigned values = 1u << op_cell[j].bits;
        pair *next = malloc((size_t)values * n * sizeof *next);
        unsigned *kept = calloc(values, sizeof *kept);
        uint8_t *dead = calloc(values, 1), caught[SG_LANES];
        pair then[SG_LANES];
        if (!next || !kept || !dead) exit(2);
        for (unsigned i = 0; i < n; i++) {
            probe(rt, j, &left[i], caught, then);
            for (unsigned v = 0; v < values; v++) {
                if (caught[v]) continue;
                if (!memcmp(&then[v].w, &then[v].f, sizeof then[v].w)) dead[v] = 1; /* repaired without being caught */
                else next[(size_t)v * n + kept[v]++] = then[v];
            }
        }
        for (unsigned v = 0; v < values; v++)
            if (!dead[v]) scrub_now[at] = first + v, sequences(rt, next + (size_t)v * n, kept[v], at + 1, length, probes);
        free(next), free(kept), free(dead);
    }
}
static int scrub(sg_runtime *rt) {
    static pair all[MAXS << MAXBITS];
    static uint32_t catches[MAXS << MAXBITS];
    unsigned n = 0, probes = 0;
    unsigned long long w, f;
    while (scanf("pair %llx %llx\n", &w, &f) == 2) {
        pair p = {{{w}}, {{f}}};
        unsigned seen = 0;
        for (unsigned k = 0; !seen && k < n; k++) seen = !memcmp(&all[k], &p, sizeof p);
        if (!seen) all[n++] = p;
    }
    for (unsigned j = 0; j < ops; j++) probes += 1u << op_cell[j].bits;
    if (probes > 16) return 1;
    unsigned per_probe[16] = {0};
    for (unsigned i = 0; i < n; i++)
        for (unsigned j = 0, first = 0; j < ops; first += 1u << op_cell[j].bits, j++) {
            uint8_t caught[SG_LANES];
            pair then[SG_LANES];
            probe(rt, j, &all[i], caught, then);
            for (unsigned v = 0; v < 1u << op_cell[j].bits; v++) if (caught[v]) catches[i] |= 1u << (first + v), per_probe[first + v]++;
        }
    unsigned best = probes + 1, covers = 0, example = 0;
    for (unsigned set = 1; set < 1u << probes; set++) {
        unsigned size = (unsigned)__builtin_popcount(set), ok = 1;
        if (size > best) continue;
        for (unsigned i = 0; ok && i < n; i++) ok = (catches[i] & set) != 0;
        if (!ok) continue;
        if (size < best) best = size, covers = 0, example = set;
        covers++;
    }
    printf("wrong states %u | probes %u | each probe catches:", n, probes);
    for (unsigned k = 0; k < probes; k++) printf(" %u", per_probe[k]);
    printf(" | smallest cover %u probes, %u such covers, one is probes", best, covers);
    for (unsigned k = 0; k < probes; k++) if (example >> k & 1) printf(" %u", k);
    printf("\n");
    for (unsigned length = 1; length <= 4; length++) {
        scrubs = 0, scrub_have = 0;
        sequences(rt, all, n, 0, length, probes);
        unsigned long long total = 1;
        for (unsigned k = 0; k < length; k++) total *= probes;
        printf("sequences of %u probes that catch every wrong state: %llu of %llu", length, scrubs, total);
        if (scrub_have) { printf(" | one is"); for (unsigned k = 0; k < length; k++) printf(" %u", scrub_example[k]); }
        printf("\n");
    }
    return 0;
}

/* The distinct wrong states of the escapes of this cell on standard input, each beside the right one. */
static int wrong(sg_runtime *rt, const cell *c, const char *name) {
    static cell x;
    char line[256], who[64];
    change g;
    if (ready(rt, c) || P0.finw != 1) return 1;
    while (fgets(line, sizeof line, stdin)) {
        if (!parse_change(line, who, &g) || strcmp(who, name)) continue;
        x = *c;
        apply(&x, &g);
        if (judge(rt, &x) < 0) return 1;
        for (unsigned q = 0; q < c->starts << c->bits; q++) {
            size_t at = (size_t)(q / SG_LANES) * P0.rec + FINAL + q % SG_LANES;
            if (R1[at] != R0[at]) printf("pair %llx %llx\n", (unsigned long long)R1[at], (unsigned long long)R0[at]);
        }
    }
    return 0;
}

/* The rest is for journal/exhaust_ratio.md: an observer who knows every input
 * and keeps the set of starts the correct cell could have begun in. */
enum { MAXX = 8192, MEMO = 1 << 21 };
typedef struct { uint32_t gen; uint16_t t, x; uint8_t w, r; uint64_t c[4]; unsigned long long val[3]; } memo;
static struct {
    sg_runtime *rt;
    const cell *right;      /* the correct cell */
    cell *faulty;
    sg_program *program;    /* of the faulty cell, built when a state outside the declared ones is met */
    unsigned starts, values, groups, extra;
    unsigned *group_of;     /* a case with each valid exhaust, in order of exhaust */
    unsigned *group_answer;
    uint64_t *with;         /* [value][group]: the starts that show that exhaust with that input */
    uint16_t *next_right;   /* [start][value]: where the correct cell goes */
    uint8_t *answer_right;
    int32_t *shows;         /* [state][value] of the faulty cell: the valid exhaust it shows, or -1 */
    uint8_t *answers;
    uint16_t *goes;
    uint8_t *known;
    sg_plane *outside;      /* states of the faulty cell that are not declared */
    memo *table;
    uint32_t gen;
    unsigned long long filled;
} W;

static int group_with(const uint8_t *key) {
    unsigned lo = 0, hi = W.groups;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (memcmp(K0 + (size_t)W.group_of[mid] * key_bytes, key, key_bytes) < 0) lo = mid + 1; else hi = mid;
    }
    return lo < W.groups && !memcmp(K0 + (size_t)W.group_of[lo] * key_bytes, key, key_bytes) ? (int)lo : -1;
}
static unsigned state_id(const sg_plane *s) {
    for (unsigned i = 0; i < W.starts; i++) if (!memcmp(s, &W.right->start[i], sizeof *s)) return i;
    for (unsigned i = 0; i < W.extra; i++) if (!memcmp(s, &W.outside[i], sizeof *s)) return W.starts + i;
    if (W.extra == MAXX) { fprintf(stderr, "too many states\n"); exit(4); }
    W.outside[W.extra] = *s;
    return W.starts + W.extra++;
}
/* What the faulty cell does from a state outside the declared ones. */
static void meet(unsigned x) {
    static uint64_t rec[FINAL + SG_LANES * SG_WORDS + 4 * SG_TICKS * MAXEDGE];
    static uint8_t key[(2 * SG_TICKS * MAXEDGE + 7) / 8];
    if (W.known[x]) return;
    W.known[x] = 1;
    if (!W.program && !(W.program = build(W.faulty))) exit(4);
    sg_plane start[SG_LANES];
    for (unsigned v = 0; v < W.values; v++) start[v] = W.outside[x - W.starts];
    if (observe(W.rt, W.faulty, &P1, W.program, start, W.values, rec)) exit(4);
    const unsigned slots = (P1.rec - P1.exits) / 2;
    for (unsigned v = 0; v < W.values; v++) {
        size_t at = (size_t)x * W.values + v;
        W.shows[at] = -1;
        if (((const uint8_t *)rec)[v]) continue;
        memset(key, 0, key_bytes);
        for (unsigned k = 0; k < slots; k++) if (rec[P1.exits + 2 * k + v / 64] >> v % 64 & 1) key[k / 8] |= (uint8_t)(1u << k % 8);
        unsigned answer = 0;
        for (unsigned i = 0; i < MAXT; i++) answer |= (unsigned)(rec[ANSWER + 2 * i + v / 64] >> v % 64 & 1) << i;
        int g = group_with(key);
        sg_plane then = {{0}};
        memcpy(then.w, rec + FINAL + v * P1.finw, P1.finw * 8);
        W.answers[at] = (uint8_t)answer, W.goes[at] = (uint16_t)state_id(&then);
        if (g >= 0 && W.group_answer[g] == answer) W.shows[at] = g;
    }
}
/* Sessions of r more operations that the observer accepts: [0] wrong in an answer, [1] wrong only in the state, [2] right. */
static void sessions(unsigned t, unsigned x, const uint64_t *c, unsigned w, unsigned r, unsigned long long *out) {
    if (!r) { out[0] = w, out[1] = !w && x != t, out[2] = !w && x == t; return; }
    uint64_t h = (uint64_t)t * 0x9E3779B97F4A7C15ull ^ (uint64_t)x * 0xC2B2AE3D27D4EB4Full ^ (uint64_t)(w << 4 | r) * 0x165667B19E3779F9ull;
    for (unsigned i = 0; i < 4; i++) h = (h ^ c[i]) * 0xFF51AFD7ED558CCDull, h ^= h >> 29;
    memo *e = &W.table[h & (MEMO - 1)];
    for (; e->gen == W.gen; e = e == W.table + MEMO - 1 ? W.table : e + 1)
        if (e->t == t && e->x == x && e->w == w && e->r == r && !memcmp(e->c, c, sizeof e->c)) { memcpy(out, e->val, sizeof e->val); return; }
    unsigned long long sum[3] = {0, 0, 0};
    if (x >= W.starts) meet(x);
    for (unsigned v = 0; v < W.values; v++) {
        size_t at = (size_t)x * W.values + v;
        int g = W.shows[at];
        if (g < 0) continue;
        uint64_t left[4] = {0, 0, 0, 0}, any = 0;
        const uint64_t *m = W.with + ((size_t)v * W.groups + (unsigned)g) * 4;
        for (unsigned i = 0; i < 4; i++)
            for (uint64_t bits = c[i] & m[i]; bits; bits &= bits - 1) {
                unsigned to = W.next_right[(64 * i + (unsigned)__builtin_ctzll(bits)) * W.values + v];
                left[to / 64] |= 1ull << to % 64, any = 1;
            }
        if (!any) continue;
        unsigned long long sub[3];
        sessions(W.next_right[t * W.values + v], W.goes[at], left, w | (W.answers[at] != W.answer_right[t * W.values + v]), r - 1, sub);
        sum[0] += sub[0], sum[1] += sub[1], sum[2] += sub[2];
    }
    if (++W.filled > MEMO / 2) { fprintf(stderr, "memo full\n"); exit(4); }
    /* the walk above may have filled this slot's neighbourhood: find the free slot again */
    for (e = &W.table[h & (MEMO - 1)]; e->gen == W.gen; e = e == W.table + MEMO - 1 ? W.table : e + 1) {}
    e->gen = W.gen, e->t = (uint16_t)t, e->x = (uint16_t)x, e->w = (uint8_t)w, e->r = (uint8_t)r;
    memcpy(e->c, c, sizeof e->c), memcpy(e->val, sum, sizeof sum), memcpy(out, sum, sizeof sum);
}
static unsigned bits_apart(const uint8_t *a, const uint8_t *b) {
    unsigned d = 0;
    for (unsigned i = 0; i < key_bytes; i++) d += (unsigned)__builtin_popcount((unsigned)(a[i] ^ b[i]));
    return d;
}

static int concert(sg_runtime *rt, const cell *c, const char *name, unsigned shard, unsigned shards, int held) {
    enum { LENGTHS = 4, FAR = 256 };
    static cell x;
    static unsigned order[MAXS << MAXBITS];
    if (ready(rt, c) || c->starts > 256) return 1;
    const unsigned cases = c->starts << c->bits, values = 1u << c->bits, S = c->starts;
    key_bytes = ((P0.rec - P0.exits) / 2 + 7) / 8;
    K0 = malloc((size_t)batches * SG_LANES * key_bytes), K1 = malloc((size_t)batches * SG_LANES * key_bytes);
    W.rt = rt, W.right = c, W.faulty = &x, W.starts = S, W.values = values;
    W.group_of = malloc(cases * sizeof(unsigned)), W.group_answer = malloc(cases * sizeof(unsigned));
    W.next_right = malloc(cases * sizeof(uint16_t)), W.answer_right = malloc(cases);
    W.shows = malloc((size_t)(S + MAXX) * values * sizeof(int32_t)), W.answers = malloc((size_t)(S + MAXX) * values);
    W.goes = malloc((size_t)(S + MAXX) * values * sizeof(uint16_t)), W.known = malloc(S + MAXX);
    W.outside = malloc(MAXX * sizeof(sg_plane)), W.table = calloc(MEMO, sizeof(memo));
    uint64_t (*inputs)[2] = calloc(cases, sizeof *inputs);
    unsigned *group_at = malloc(cases * sizeof(unsigned));
    if (!K0 || !K1 || !W.table || !W.shows || !inputs || !group_at) return 1;
    case_keys(R0, K0);
    for (unsigned q = 0; q < cases; q++) order[q] = q;
    qsort(order, cases, sizeof *order, by_key);
    for (unsigned i = 0; i < cases; i++) {
        unsigned q = order[i];
        if (!i || by_key(&order[i - 1], &order[i])) W.group_of[W.groups] = q, W.group_answer[W.groups++] = answer_of(R0, q);
        group_at[q] = W.groups - 1;
        inputs[W.groups - 1][(q & (values - 1)) / 64] |= 1ull << (q & (values - 1)) % 64;
    }
    W.with = calloc((size_t)values * W.groups * 4, sizeof(uint64_t));
    if (!W.with) return 1;
    for (unsigned q = 0; q < cases; q++) {
        unsigned s = q >> c->bits, v = q & (values - 1);
        W.with[((size_t)v * W.groups + group_at[q]) * 4 + s / 64] |= 1ull << s % 64;
        sg_plane then = {{0}};
        memcpy(then.w, R0 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw, P0.finw * 8);
        unsigned to = state_id(&then);
        if (to >= S) { fprintf(stderr, "%s: not closed\n", name); return 1; }
        W.next_right[q] = (uint16_t)to, W.answer_right[q] = (uint8_t)answer_of(R0, q);
    }
    if (!shard) { /* Part 1: least bits between two valid exhausts: any; with different answers; with an input in common; both */
        unsigned least[4] = {~0u, ~0u, ~0u, ~0u};
        for (unsigned a = 0; a < W.groups; a++) for (unsigned b = a + 1; b < W.groups; b++) {
            unsigned d = bits_apart(K0 + (size_t)W.group_of[a] * key_bytes, K0 + (size_t)W.group_of[b] * key_bytes);
            unsigned other = W.group_answer[a] != W.group_answer[b], common = (inputs[a][0] & inputs[b][0]) | (inputs[a][1] & inputs[b][1]) ? 1 : 0;
            if (d < least[0]) least[0] = d;
            if (other && d < least[1]) least[1] = d;
            if (common && d < least[2]) least[2] = d;
            if (other && common && d < least[3]) least[3] = d;
        }
        printf("distance %s %u %d %d %d %d\n", name, W.groups, (int)least[0], (int)least[1], (int)least[2], (int)least[3]);
    }
    unsigned long long ran = 0, counted = 0, impersonators = 0, total[LENGTHS + 1][3] = {{0}}, with_answer[LENGTHS + 1] = {0},
                       with_state[LENGTHS + 1] = {0}, theirs[LENGTHS + 1] = {0}, moved[2][FAR + 1] = {{0}};
    uint64_t every[4] = {0, 0, 0, 0};
    for (unsigned s = 0; s < S; s++) every[s / 64] |= 1ull << s % 64;
    all_changes(c, 1);
    for (size_t i = shard; i < listed; i += shards) {
        x = *c;
        apply(&x, &list[i]);
        int r = judge(rt, &x);
        if (r < 0) continue;
        ran++;
        case_keys(R1, K1);
        for (unsigned q = 0; q < cases; q++) { /* what the faulty cell shows from each declared state */
            const uint8_t *k = K1 + (size_t)q * key_bytes, *k0 = K0 + (size_t)q * key_bytes;
            unsigned answer = answer_of(R1, q), same = !memcmp(k, k0, key_bytes);
            int g = same ? (int)group_at[q] : group_with(k);
            W.shows[q] = g >= 0 && W.group_answer[g] == answer ? g : -1;
            if (!same) {
                unsigned d = bits_apart(k, k0);
                moved[0][d < FAR ? d : FAR]++;
                if (W.shows[q] >= 0 && answer != W.answer_right[q]) moved[1][d < FAR ? d : FAR]++;
            }
        }
        if (!(r & 3)) continue;
        counted++;
        W.extra = 0, W.filled = 0, W.gen++, W.program = NULL;
        memset(W.known, 0, S + MAXX);
        for (unsigned q = 0; q < cases; q++) {
            const uint64_t *f = R1 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw;
            W.answers[q] = (uint8_t)answer_of(R1, q);
            if (!memcmp(f, c->start[W.next_right[q]].w, P0.finw * 8)) { W.goes[q] = W.next_right[q]; continue; }
            sg_plane then = {{0}};
            memcpy(then.w, f, P0.finw * 8);
            W.goes[q] = (uint16_t)state_id(&then);
        }
        unsigned long long mine[LENGTHS + 1][3] = {{0}};
        for (unsigned length = 1; length <= LENGTHS; length++)
            for (unsigned t = 0; t < S; t++) {
                unsigned long long out[3];
                uint64_t only[4] = {0, 0, 0, 0};
                only[t / 64] = 1ull << t % 64;
                sessions(t, t, held ? only : every, 0, length, out); /* held: the observer knows the start too */
                for (int k = 0; k < 3; k++) mine[length][k] += out[k];
            }
        for (unsigned length = 1; length <= LENGTHS; length++) {
            for (int k = 0; k < 3; k++) total[length][k] += mine[length][k];
            with_answer[length] += mine[length][0] > 0, with_state[length] += mine[length][1] > 0;
            if (mine[1][0]) theirs[length] += mine[length][0] + mine[length][1] + mine[length][2];
        }
        impersonators += mine[1][0] > 0;
        if (W.program) sg_program_free(W.program);
    }
    for (int k = 0; k < 2; k++) for (unsigned d = 0; d <= FAR; d++) if (moved[k][d]) printf("moved %s %s %u %llu\n", name, k ? "accepted-wrong" : "all", d, moved[k][d]);
    printf("total %s %llu %llu %llu", name, ran, counted, impersonators);
    for (unsigned length = 1; length <= LENGTHS; length++)
        printf(" | %llu %llu %llu %llu %llu %llu", total[length][0], total[length][1], total[length][2], with_answer[length], with_state[length], theirs[length]);
    printf("\n");
    return 0;
}

/* The rest is for journal/exhaust_atoms.md: a probe is one site on one tick, a flip one site's switch ending changed. */
enum { MAXCASE = MAXS << MAXBITS, KEYW = 2 * SG_TICKS * MAXEDGE / 64, PROBEW = 24 };
typedef struct { unsigned groups, vary, fixed, flips, flips_fixed; } verdict;
static uint64_t (*AK)[KEYW], (*AP)[PROBEW], *AF, loose[PROBEW]; /* per case: exhaust, probes, flips; probes the exhaust leaves open */
static uint16_t *AIN;
static unsigned akw;
static int by_case_exhaust(const void *a, const void *b) { return memcmp(AK[*(const unsigned *)a], AK[*(const unsigned *)b], akw * 8); }
static int by_input_exhaust(const void *a, const void *b) {
    unsigned x = AIN[*(const unsigned *)a], y = AIN[*(const unsigned *)b];
    return x != y ? (x < y ? -1 : 1) : by_case_exhaust(a, b);
}
static uint64_t step(uint64_t *rng) { *rng ^= *rng << 13, *rng ^= *rng >> 7, *rng ^= *rng << 17; return *rng; }
static int watch_room(void) {
    if (!AK) AK = malloc(MAXCASE * sizeof *AK), AP = malloc(MAXCASE * sizeof *AP), AF = malloc(MAXCASE * 8), AIN = malloc(MAXCASE * 2);
    return !AK || !AP || !AF || !AIN;
}
/* n runs of p into cases first and up: 1 if the call is refused or a run fails. */
static int watch(sg_runtime *rt, const cell *c, const plan *pl, const sg_program *p, const sg_plane *initial, unsigned n, unsigned first) {
    static sg_point taps[PROBEW * 64];
    sg_plane final[SG_LANES];
    sg_error status[SG_LANES];
    const unsigned sites = c->sites, nt = c->ticks * sites;
    if (nt > PROBEW * 64 || sites > 64 || 2 * c->ticks * pl->nedge > KEYW * 64) return 1;
    for (unsigned t = 0; t < c->ticks; t++) for (unsigned s = 0; s < sites; s++) taps[t * sites + s] = (sg_point){(uint16_t)t, (uint16_t)s, {{0, 0}}};
    if (sg_execute_lanes(rt, p, initial, n, pl->in, c->conds, taps, nt, final, status)) return 1;
    for (unsigned lane = 0; lane < n; lane++) {
        if (status[lane]) return 1;
        memset(AK[first + lane], 0, sizeof *AK), memset(AP[first + lane], 0, sizeof *AP);
        AF[first + lane] = initial[lane].w[0] ^ final[lane].w[0];
    }
    for (unsigned k = 0; k < nt; k++)
        for (unsigned q = 0; q < 2; q++)
            for (uint64_t bits = taps[k].lanes.w[q]; bits; bits &= bits - 1) AP[first + 64 * q + (unsigned)__builtin_ctzll(bits)][k / 64] |= 1ull << k % 64;
    for (unsigned e = 0; e < pl->nedge; e++) {
        sg_lanes way = {{0, 0}};
        for (unsigned lane = 0; lane < n; lane++) if (has(&initial[lane], pl->edge[e])) way.w[lane / 64] |= bit(lane);
        for (unsigned t = 0; t < c->ticks; t++)
            for (unsigned q = 0; q < 2; q++) {
                uint64_t active = taps[t * sites + pl->edge[e]].lanes.w[q];
                uint64_t out[2] = {pl->north[e] ? active & ~way.w[q] : 0, pl->east[e] ? active & way.w[q] : 0};
                for (unsigned d = 0; d < 2; d++)
                    for (uint64_t bits = out[d]; bits; bits &= bits - 1) {
                        unsigned k = 2 * (t * pl->nedge + e) + d;
                        AK[first + 64 * q + (unsigned)__builtin_ctzll(bits)][k / 64] |= 1ull << k % 64;
                    }
                way.w[q] ^= active;
            }
    }
    return 0;
}
/* Over n cases grouped by cmp: the probes and flips that vary, and those on which every group agrees. */
static void settle(unsigned n, int (*cmp)(const void *, const void *), verdict *v) {
    static unsigned ord[MAXCASE];
    uint64_t any[PROBEW] = {0}, all[PROBEW], gor[PROBEW], gand[PROBEW], fany = 0, fall = ~0ull, floose = 0, fo = 0, fa = 0;
    memset(all, 255, sizeof all), memset(loose, 0, sizeof loose);
    for (unsigned i = 0; i < n; i++) ord[i] = i;
    qsort(ord, n, sizeof *ord, cmp);
    *v = (verdict){0, 0, 0, 0, 0};
    for (unsigned i = 0; i < n; i++) {
        const unsigned q = ord[i];
        if (!i || cmp(&ord[i - 1], &ord[i])) {
            v->groups++, fo = 0, fa = ~0ull;
            memset(gor, 0, sizeof gor), memset(gand, 255, sizeof gand);
        }
        fo |= AF[q], fa &= AF[q], fany |= AF[q], fall &= AF[q], floose |= fo & ~fa;
        for (unsigned w = 0; w < PROBEW; w++)
            gor[w] |= AP[q][w], gand[w] &= AP[q][w], any[w] |= AP[q][w], all[w] &= AP[q][w], loose[w] |= gor[w] & ~gand[w];
    }
    for (unsigned w = 0; w < PROBEW; w++)
        v->vary += (unsigned)__builtin_popcountll(any[w] & ~all[w]), v->fixed += (unsigned)__builtin_popcountll(any[w] & ~all[w] & ~loose[w]);
    v->flips = (unsigned)__builtin_popcountll(fany & ~fall), v->flips_fixed = (unsigned)__builtin_popcountll(fany & ~fall & ~floose);
}
/* Every declared case of c: v[0] by exhaust alone, v[1] knowing the input. 1 if the cell does not build or run. */
static int survey(sg_runtime *rt, const cell *c, verdict v[2], unsigned *taps_fixed) {
    static plan pl;
    const unsigned cases = c->starts << c->bits;
    sg_program *p;
    if (watch_room() || plan_of(c, &pl) || !(p = build(c))) return 1;
    int bad = 0;
    for (unsigned first = 0; !bad && first < cases; first += SG_LANES) {
        unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
        sg_plane initial[SG_LANES];
        for (unsigned lane = 0; lane < n; lane++) initial[lane] = c->start[(first + lane) >> c->bits], AIN[first + lane] = (uint16_t)((first + lane) & ((1u << c->bits) - 1));
        bad = watch(rt, c, &pl, p, initial, n, first);
    }
    sg_program_free(p);
    if (bad) return 1;
    akw = (2 * c->ticks * pl.nedge + 63) / 64;
    settle(cases, by_input_exhaust, &v[1]);
    settle(cases, by_case_exhaust, &v[0]);
    if (taps_fixed)
        for (unsigned i = *taps_fixed = 0; i < c->taps; i++) {
            unsigned k = c->tap[i][0] * c->sites + c->tap[i][1];
            *taps_fixed += !(loose[k / 64] >> k % 64 & 1);
        }
    return 0;
}
/* A grid with no links: every set of sites driven on tick 0, every start. */
static int bare(sg_runtime *rt, unsigned width, unsigned height) {
    static cell x;
    static plan pl;
    const unsigned sites = width * height;
    if (!sites || sites > 9 || watch_room()) return 1;
    x.ticks = width + height + 1, x.grids = 1, x.grid[0][0] = (uint8_t)width, x.grid[0][1] = (uint8_t)height, x.sites = sites;
    if (plan_of(&x, &pl)) return 1;
    akw = (2 * x.ticks * pl.nedge + 63) / 64;
    /* [0] one site driven, [1] more: sets, sets with every varying probe fixed, probes, fixed, flips, fixed, most exhausts */
    unsigned long long tally[2][7] = {{0}}, refused = 0;
    for (unsigned set = 1; set < 1u << sites; set++) {
        x.fixed = 0;
        for (unsigned s = 0; s < sites; s++) if (set >> s & 1) x.pulse[x.fixed][0] = 0, x.pulse[x.fixed++][1] = (uint16_t)s;
        sg_program *p = build(&x);
        if (!p) { refused++; continue; }
        int bad = 0;
        for (unsigned first = 0; !bad && first < 1u << sites; first += SG_LANES) {
            unsigned n = (1u << sites) - first < SG_LANES ? (1u << sites) - first : SG_LANES;
            sg_plane initial[SG_LANES];
            for (unsigned lane = 0; lane < n; lane++) initial[lane] = (sg_plane){{first + lane}}, AIN[first + lane] = 0;
            bad = watch(rt, &x, &pl, p, initial, n, first);
        }
        sg_program_free(p);
        if (bad) { refused++; continue; }
        verdict v;
        settle(1u << sites, by_case_exhaust, &v);
        unsigned long long *k = tally[x.fixed > 1];
        k[0]++, k[1] += v.vary == v.fixed, k[2] += v.vary, k[3] += v.fixed, k[4] += v.flips, k[5] += v.flips_fixed;
        if (v.groups > k[6]) k[6] = v.groups;
    }
    for (int m = 0; m < 2; m++)
        printf("bare %ux%u %s sets %llu all-fixed %llu probes %llu fixed %llu flips %llu fixed %llu most-exhausts %llu refused %llu\n", width, height,
               m ? "several" : "one", tally[m][0], tally[m][1], tally[m][2], tally[m][3], tally[m][4], tally[m][5], tally[m][6], refused);
    return 0;
}

/* The rest is for journal/bench_gaps.md: a cell beside the C function that computes the same thing. */
#include "../cellfile/ref.c"
typedef unsigned (*gate_fn)(unsigned, unsigned);
typedef unsigned (*memory_fn)(unsigned, unsigned, unsigned);
static gate_fn volatile ref_gate; /* volatile: the compiler cannot see which function is called */
static memory_fn volatile ref_memory;
static unsigned ref_call(const cell *c, unsigned q) {
    unsigned v = q & ((1u << c->bits) - 1);
    return ref_gate ? ref_gate(v & 1, v >> 1) : ref_memory(q >> c->bits, v >> 1, v & 1);
}
static int bench(sg_runtime *rt, const cell *c, const char *file, const char *what, unsigned loops) {
    static const struct { const char *name; gate_fn fn; } gates[] = {
        {"0", g_zero}, {"a AND NOT b", g_a_and_not_b}, {"NOT b", g_not_b}, {"b AND NOT a", g_b_and_not_a}, {"NOT a", g_not_a},
        {"AND", g_and}, {"a", g_a}, {"b", g_b}, {"OR", g_or}, {"1", g_one}};
    static const struct { const char *name; memory_fn fn; int lesson; } memories[] = {
        {"four-key lesson", lesson4, 1}, {"four-key query", query4, 0}, {"eight-key query", query8, 0}};
    static sg_plane initial[MAXS << MAXBITS];
    static unsigned expect[MAXS << MAXBITS];
    static uint64_t rec[FINAL + SG_LANES * SG_WORDS + 4 * SG_TICKS * MAXEDGE];
    gate_fn gate = NULL;
    memory_fn memory = NULL;
    int lesson = 0;
    for (unsigned i = 0; i < sizeof gates / sizeof *gates; i++) if (!strcmp(what, gates[i].name)) gate = gates[i].fn;
    for (unsigned i = 0; i < sizeof memories / sizeof *memories; i++) if (!strcmp(what, memories[i].name)) memory = memories[i].fn, lesson = memories[i].lesson;
    if ((!gate && !memory) || ready(rt, c)) return 1;
    ref_gate = gate, ref_memory = memory;
    const unsigned cases = c->starts << c->bits;
    unsigned agree = 0;
    for (unsigned q = 0; q < cases; q++) { /* the cell against the function: answer and next state */
        unsigned s = q >> c->bits, out = ref_call(c, q);
        unsigned answer = lesson ? 0 : out, next = lesson ? out : s;
        initial[q] = c->start[s], expect[q] = out;
        agree += (answer_of(R0, q) != 0) == answer && /* a memory answers on one of several taps */
                 !memcmp(R0 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw, c->start[next].w, P0.finw * 8);
    }
    sg_program *p = build(c);
    if (!p) return 1;
    sg_point taps[MAXT];
    sg_plane final[SG_LANES];
    sg_error status[SG_LANES];
    for (unsigned i = 0; i < c->taps; i++) taps[i] = (sg_point){c->tap[i][0], c->tap[i][1], {{0, 0}}};
    double building, answer_only, with_exhaust, reference, twice, checked;
    volatile unsigned sink = 0;
    TIME(building, loops, { sg_program *b = build(c); sink += b != NULL; sg_program_free(b); });
    TIME(answer_only, loops, {
        for (unsigned first = 0; first < cases; first += SG_LANES) {
            unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
            sink += (unsigned)sg_execute_lanes(rt, p, initial + first, n, P0.in, c->conds, taps, c->taps, final, status) + (unsigned)final[0].w[0];
        }
    });
    TIME(with_exhaust, loops, {
        for (unsigned first = 0; first < cases; first += SG_LANES) {
            unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
            sink += (unsigned)observe(rt, c, &P0, p, initial + first, n, rec) + (unsigned)rec[P0.exits];
        }
    });
    const unsigned many = loops * 64; /* the function is short: more loops for the same clock */
    TIME(reference, many, { for (unsigned q = 0; q < cases; q++) sink += ref_call(c, q); });
    TIME(twice, many, {
        for (unsigned q = 0; q < cases; q++) {
            unsigned one = ref_call(c, q);
            unsigned two = ref_call(c, q);
            sink += one + (one != two);
        }
    });
    TIME(checked, many, {
        for (unsigned q = 0; q < cases; q++) {
            unsigned one = ref_call(c, q);
            sink += one + (one != expect[q]);
        }
    });
    sg_program_free(p);
    printf("{\"file\": \"%s\", \"name\": \"%s\", \"backend\": \"%s\", \"cases\": %u, \"agree\": %u, \"build_ns\": %.1f, \"ns_per_case\": {\"cell_answer\": %.3f, "
           "\"cell_exhaust\": %.3f, \"reference\": %.3f, \"reference_twice\": %.3f, \"reference_checked\": %.3f}}\n",
           file, what, getenv("OPEN_BACKEND") ? getenv("OPEN_BACKEND") : HOST, cases, agree, building, answer_only / cases, with_exhaust / cases,
           reference / cases, twice / cases, checked / cases);
    return 0;
}

/* The rest is for journal/join.md and journal/join_nets.md: parts on their own grids, joined by links from taps. */
enum { WINDOW = 12, MAXCHAIN = 6, GATES = 16, MAXPART = 8, FROM_TAP = 64, MAXALONE = 256, PAIRS = 24, CLASSES = 3 };
typedef struct { uint16_t tick, site; uint8_t east; } an_exit;
/* A part run alone for some number of ticks: for each of its cases the exits, the taps that fire and the final switches. */
typedef struct { const cell *c; unsigned ticks, *count; an_exit **exit; uint8_t *taps; uint64_t *final; } alone;
/* A whole: its parts in order, the tick each starts on, and for each input bit of each part where its pulses for 0 and
 * for 1 come from: an input bit of the whole, or FROM_TAP + 8 * part + tap. */
typedef struct { unsigned parts, bits, ticks, at[MAXPART], src[MAXPART][MAXBITS][2]; const cell *part[MAXPART]; } whole;
static alone ALONE[MAXALONE];
static unsigned alones, gate_table[GATES], pair_of[PAIRS][2];
static cell GATE[GATES], MEMORY[2];
static const char *const memory_name[2] = {"lesson4", "query4"};

static const alone *alone_of(sg_runtime *rt, const cell *c, unsigned ticks) {
    static plan pl;
    static cell x;
    static sg_plane initial[SG_LANES];
    for (unsigned i = 0; i < alones; i++) if (ALONE[i].c == c && ALONE[i].ticks == ticks) return &ALONE[i];
    const unsigned cases = c->starts << c->bits;
    alone *a = &ALONE[alones];
    sg_program *p;
    x = *c, x.ticks = ticks;
    if (alones == MAXALONE || cases > SG_LANES || plan_of(&x, &pl) || !(p = build(&x))) return NULL;
    for (unsigned q = 0; q < cases; q++) initial[q] = x.start[q >> x.bits];
    int bad = watch(rt, &x, &pl, p, initial, cases, 0);
    sg_program_free(p);
    *a = (alone){c, ticks, malloc(cases * sizeof *a->count), malloc(cases * sizeof *a->exit), malloc(cases), malloc(cases * 8)};
    if (bad || !a->count || !a->exit || !a->taps || !a->final) return NULL;
    for (unsigned q = 0; q < cases; q++) {
        const unsigned bits = 2 * ticks * pl.nedge;
        unsigned n = 0;
        a->taps[q] = 0, a->final[q] = initial[q].w[0] ^ AF[q];
        for (unsigned i = 0; i < x.taps; i++) {
            unsigned k = x.tap[i][0] * x.sites + x.tap[i][1];
            a->taps[q] |= (uint8_t)((AP[q][k / 64] >> k % 64 & 1) << i);
        }
        for (unsigned b = 0; b < bits; b++) n += (unsigned)(AK[q][b / 64] >> b % 64 & 1);
        if (!(a->exit[q] = malloc((n + 1) * sizeof **a->exit))) return NULL;
        a->count[q] = 0;
        for (unsigned b = 0; b < bits; b++)
            if (AK[q][b / 64] >> b % 64 & 1)
                a->exit[q][a->count[q]++] = (an_exit){(uint16_t)(b / 2 / pl.nedge), pl.edge[b / 2 % pl.nedge], (uint8_t)(b & 1)};
    }
    alones++;
    return a;
}
static int load_parts(sg_runtime *rt, const char *dir) {
    static uint8_t buf[MAXFILE];
    size_t sect[SECTIONS + 1];
    char path[512];
    unsigned pairs = 0;
    if (watch_room()) return 1;
    for (unsigned g = 0; g < GATES + 2; g++) {
        cell *c = g < GATES ? &GATE[g] : &MEMORY[g - GATES];
        if (g < GATES) snprintf(path, sizeof path, "%s/gate-%c%u.cell", dir, g < 6 ? 'a' : 'b', g < 6 ? g : g - 6);
        else snprintf(path, sizeof path, "%s/%s.cell", dir, memory_name[g - GATES]);
        size_t n = load(path, buf);
        if (verify(rt, buf, n) || !parse(buf, n - TAIL, c, sect)) return 1;
        if (g >= GATES) continue;
        const alone *a = alone_of(rt, c, WINDOW);
        if (!a || c->taps != 1 || c->starts != 1 || c->ticks != WINDOW || c->bits != 2) return 1;
        for (unsigned v = 0; v < 4; v++) gate_table[g] |= (unsigned)(a->taps[v] & 1) << v;
    }
    for (unsigned f = 0; f < GATES; f++)
        for (unsigned o = 0; o < GATES; o++)
            if (gate_table[o] == (gate_table[f] ^ 15)) {
                if (pairs == PAIRS) return 1;
                pair_of[pairs][0] = f, pair_of[pairs++][1] = o;
            }
    return pairs != PAIRS;
}
/* 1 if the whole does not fit the limits of a cell. tap_of: the part and tap behind each tap of the whole. */
static int assemble(const whole *w, cell *out, unsigned off[MAXPART], unsigned tap_of[MAXT]) {
    unsigned read[MAXPART] = {0};
    memset(out, 0, sizeof *out);
    out->ticks = w->ticks, out->bits = w->bits, out->starts = 1;
    for (unsigned k = 0; k < w->parts; k++) {
        if (w->part[k]->starts > 1 && out->starts > 1) return 1;
        if (w->part[k]->starts > 1) out->starts = w->part[k]->starts;
        for (unsigned b = 0; b < w->part[k]->bits; b++)
            for (unsigned v = 0; v < 2; v++)
                if (w->src[k][b][v] >= FROM_TAP) read[(w->src[k][b][v] - FROM_TAP) / 8] |= 1u << (w->src[k][b][v] - FROM_TAP) % 8;
    }
    for (unsigned k = 0; k < w->parts; k++) {
        const cell *c = w->part[k];
        const unsigned at = w->at[k];
        off[k] = out->sites;
        if (out->grids + c->grids > MAXG || out->sites + c->sites > 64) return 1;
        memcpy(out->grid[out->grids], c->grid, c->grids * sizeof *c->grid), out->grids += c->grids;
        for (unsigned i = 0; i < out->starts; i++)
            for (unsigned s = 0; s < c->sites; s++) if (has(&c->start[c->starts > 1 ? i : 0], s)) put(&out->start[i], off[k] + s);
        for (unsigned i = 0; i < c->fixed; i++) {
            if (out->fixed == MAXF) return 1;
            out->pulse[out->fixed][0] = (uint16_t)(at + c->pulse[i][0]), out->pulse[out->fixed++][1] = (uint16_t)(off[k] + c->pulse[i][1]);
        }
        for (unsigned i = 0; i < c->conds; i++) {
            const cond *x = &c->when[i];
            const unsigned from = w->src[k][x->bit][x->value];
            if (from >= FROM_TAP) { /* the join: from the tap, to where this part's file puts the pulse */
                const unsigned p = (from - FROM_TAP) / 8, t = (from - FROM_TAP) % 8;
                if (out->links == MAXL) return 1;
                uint16_t *l = out->link[out->links++];
                l[0] = (uint16_t)(w->at[p] + w->part[p]->tap[t][0]), l[1] = (uint16_t)(off[p] + w->part[p]->tap[t][1]);
                l[2] = (uint16_t)(at + x->tick), l[3] = (uint16_t)(off[k] + x->site);
            } else {
                if (out->conds == MAXC) return 1;
                out->when[out->conds++] = (cond){(uint16_t)(at + x->tick), (uint16_t)(off[k] + x->site), (uint8_t)from, x->value};
            }
        }
        for (unsigned i = 0; i < c->links; i++) {
            if (out->links == MAXL) return 1;
            uint16_t *l = out->link[out->links++];
            l[0] = (uint16_t)(at + c->link[i][0]), l[1] = (uint16_t)(off[k] + c->link[i][1]);
            l[2] = (uint16_t)(at + c->link[i][2]), l[3] = (uint16_t)(off[k] + c->link[i][3]);
        }
        out->sites += c->sites;
    }
    for (unsigned k = 0; k < w->parts; k++) /* a tap nobody reads is an answer of the whole */
        for (unsigned t = 0; t < w->part[k]->taps; t++) {
            if (read[k] >> t & 1) continue;
            if (out->taps == MAXT) return 1;
            tap_of[out->taps] = 8 * k + t;
            out->tap[out->taps][0] = (uint16_t)(w->at[k] + w->part[k]->tap[t][0]), out->tap[out->taps++][1] = (uint16_t)(off[k] + w->part[k]->tap[t][1]);
        }
    qsort(out->when, out->conds, sizeof *out->when, by_slot);
    return 0;
}
/* Which of its own cases each part is on in case q of the whole, by the parts' own tables.
 * 1 if some input is driven for 0 and for 1 at once, or for neither. */
static int compose(const whole *w, const alone *const *a, unsigned q, unsigned on[MAXPART]) {
    for (unsigned k = 0; k < w->parts; k++) {
        const cell *c = w->part[k];
        unsigned value = 0;
        for (unsigned b = 0; b < c->bits; b++) {
            unsigned is[2];
            for (unsigned v = 0; v < 2; v++) {
                const unsigned from = w->src[k][b][v];
                is[v] = from < FROM_TAP ? (q >> from & 1) == v : a[(from - FROM_TAP) / 8]->taps[on[(from - FROM_TAP) / 8]] >> (from - FROM_TAP) % 8 & 1;
            }
            if (w->src[k][b][0] != w->src[k][b][1] && is[0] == is[1]) return 1;
            value |= (w->src[k][b][1] < FROM_TAP ? q >> w->src[k][b][1] & 1 : is[1]) << b;
        }
        on[k] = (c->starts > 1 ? q >> w->bits << c->bits : 0) | value;
    }
    return 0;
}
/* tally: cases, with the composed answers, with the assembled exhaust, with the parts' own final switches.
 * 1 if the whole does not build or run, 2 if it is not a whole its parts' tables can speak for. */
static int sound(sg_runtime *rt, const whole *w, unsigned long long tally[4]) {
    static cell x;
    static plan pl;
    static sg_plane initial[SG_LANES];
    const alone *a[MAXPART];
    unsigned off[MAXPART], tap_of[MAXT], on[MAXPART], edge_of[SG_SITES];
    sg_program *p;
    for (unsigned k = 0; k < w->parts; k++) if (!(a[k] = alone_of(rt, w->part[k], w->ticks - w->at[k]))) return 1;
    if (assemble(w, &x, off, tap_of) || plan_of(&x, &pl) || !(p = build(&x))) return 1;
    const unsigned cases = x.starts << x.bits;
    int bad = 0;
    for (unsigned first = 0; !bad && first < cases; first += SG_LANES) {
        const unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
        for (unsigned lane = 0; lane < n; lane++) initial[lane] = x.start[(first + lane) >> x.bits];
        bad = watch(rt, &x, &pl, p, initial, n, first);
    }
    sg_program_free(p);
    if (bad) return 1;
    for (unsigned q = 0; q < cases; q++) if (compose(w, a, q, on)) return 2;
    for (unsigned e = 0; e < pl.nedge; e++) edge_of[pl.edge[e]] = e;
    for (unsigned q = 0; q < cases; q++) {
        uint64_t key[KEYW] = {0}, final = 0;
        unsigned right = 1;
        compose(w, a, q, on);
        for (unsigned k = 0; k < w->parts; k++) {
            final |= a[k]->final[on[k]] << off[k];
            for (unsigned i = 0; i < a[k]->count[on[k]]; i++) {
                const an_exit *z = &a[k]->exit[on[k]][i];
                unsigned b = 2 * ((z->tick + w->at[k]) * pl.nedge + edge_of[off[k] + z->site]) + z->east;
                key[b / 64] |= 1ull << b % 64;
            }
        }
        for (unsigned i = 0; i < x.taps; i++) {
            unsigned t = x.tap[i][0] * x.sites + x.tap[i][1];
            right &= (AP[q][t / 64] >> t % 64 & 1) == (a[tap_of[i] / 8]->taps[on[tap_of[i] / 8]] >> tap_of[i] % 8 & 1u);
        }
        tally[0]++, tally[1] += right, tally[2] += !memcmp(AK[q], key, sizeof key), tally[3] += AF[q] == (x.start[q >> x.bits].w[0] ^ final);
    }
    return 0;
}
static void part(whole *w, const cell *c, unsigned at) {
    w->part[w->parts] = c, w->at[w->parts] = at;
    for (unsigned b = 0; b < MAXBITS; b++) w->src[w->parts][b][0] = w->src[w->parts][b][1] = b;
    w->parts++;
}
static void feed(whole *w, unsigned k, unsigned b, unsigned from) { w->src[k][b][0] = w->src[k][b][1] = from; }
static unsigned long long chains_of(unsigned n) { unsigned long long t = 1; for (unsigned k = 0; k < n; k++) t *= GATES; return t << (n - 1); }
enum { CHAIN, NET, INTO, OUT, THROUGH, SHAPES };
static const char *const shape_name[SHAPES] = {"chain", "net", "into", "out", "through"};
static const char *const class_name[SHAPES][CLASSES] = {{"all", "", ""}, {"all", "read-twice", "meeting"}, {"all", "lesson4", "query4"},
                                                        {"all", "", ""}, {"all", "", ""}};
static const unsigned long long shape_count[SHAPES] = {0, 0, 4 * PAIRS, 2 * GATES, 4 * PAIRS * GATES};
/* Whole number i of a shape. Returns the classes it is in, as bits. */
static unsigned shape(int kind, unsigned n, unsigned long long i, uint64_t *rng, whole *w, char *said, size_t room) {
    unsigned in = 1;
    memset(w, 0, sizeof *w);
    said[0] = 0;
    if (kind == CHAIN) { /* each gate takes the answer of the one before on one input and a fresh input bit on the other */
        w->bits = n + 1, w->ticks = WINDOW * n;
        for (unsigned k = 0; k < n; k++) part(w, &GATE[i % GATES], WINDOW * k), i /= GATES;
        for (unsigned k = 1; k < n; k++, i >>= 1) feed(w, k, i & 1, FROM_TAP + 8 * (k - 1)), feed(w, k, !(i & 1), k + 1);
    } else if (kind == NET) { /* each input of gate k is one of three input bits or the tap of an earlier gate */
        unsigned reads[MAXPART] = {0};
        w->bits = 3, w->ticks = WINDOW * n;
        for (unsigned k = 0; k < n; k++) {
            unsigned taps = 0;
            part(w, &GATE[step(rng) % GATES], WINDOW * k);
            for (unsigned b = 0; b < 2; b++) {
                unsigned from = (unsigned)(step(rng) % (3 + k));
                feed(w, k, b, from < 3 ? from : FROM_TAP + 8 * (from - 3));
                if (from >= 3) taps++, in |= ++reads[from - 3] == 2 ? 2 : 0;
            }
            if (taps == 2) in |= 4;
        }
    } else { /* a value and its opposite into a memory, a memory's two taps out to a gate, or both */
        const unsigned x = (unsigned)(i % GATES), way = (unsigned)(i / GATES % 2);
        const unsigned long long j = kind == THROUGH ? i / (2 * GATES) : i;
        const unsigned memory = kind == INTO ? (unsigned)(j % 2) : 1, fed = (unsigned)((kind == INTO ? j / 2 : j) % 2);
        const unsigned pair = (unsigned)((kind == INTO ? j / 4 : j / 2) % PAIRS);
        unsigned at = 0;
        w->bits = kind == OUT ? 2 : 3;
        if (kind != OUT) {
            part(w, &GATE[pair_of[pair][0]], 0), part(w, &GATE[pair_of[pair][1]], 0), at = WINDOW;
            snprintf(said, room, " g%u g%u", pair_of[pair][0], pair_of[pair][1]);
        }
        const unsigned m = w->parts;
        part(w, &MEMORY[memory], at), at += MEMORY[memory].ticks;
        snprintf(said + strlen(said), room - strlen(said), " %s", memory_name[memory]);
        if (kind != OUT) w->src[m][fed][1] = FROM_TAP, w->src[m][fed][0] = FROM_TAP + 8, feed(w, m, !fed, 2);
        if (kind == INTO) in |= 2u << memory;
        else {
            part(w, &GATE[x], at), at += WINDOW;
            feed(w, m + 1, 0, FROM_TAP + 8 * m + way), feed(w, m + 1, 1, FROM_TAP + 8 * m + !way);
            snprintf(said + strlen(said), room - strlen(said), " g%u", x);
        }
        w->ticks = at;
    }
    if (kind == CHAIN || kind == NET)
        for (unsigned k = 0; k < w->parts; k++) snprintf(said + strlen(said), room - strlen(said), " g%u", (unsigned)(w->part[k] - GATE));
    return in;
}
/* The rest is for journal/join_redteam.md. */
enum { SOUND, FAULTS, RUNS, PAIRS_OF, NEXT, AFTER, SAVE, DISTINCT, MODES, SAMPLED = 50000, MAXSEEN = 4096 };
static const char *const mode_name[MODES] = {"sound", "faults", "runs", "pairs", "next", "after", "save", "distinct"};
static const int mode_args[MODES] = {7, 9, 9, 9, 9, 9, 8, 7};

/* For the runs of one record: those where an answer differs, a final switch, the exhaust; and the parts whose exhaust differs. */
static unsigned differ(const cell *c, const uint64_t *a, const uint64_t *z, unsigned n, const uint8_t *part_of, uint64_t ans[2], uint64_t fin[2],
                       uint64_t exh[2]) {
    unsigned parts = 0;
    ans[0] = ans[1] = fin[0] = fin[1] = exh[0] = exh[1] = 0;
    for (unsigned i = 0; i < c->taps; i++) for (unsigned q = 0; q < 2; q++) ans[q] |= a[ANSWER + 2 * i + q] ^ z[ANSWER + 2 * i + q];
    for (unsigned lane = 0; lane < n; lane++)
        if (memcmp(a + FINAL + lane * P0.finw, z + FINAL + lane * P0.finw, P0.finw * 8)) fin[lane / 64] |= bit(lane);
    for (unsigned k = 0; k < c->ticks * P0.nedge; k++)
        for (unsigned q = 0; q < 2; q++) {
            const uint64_t d = (a[P0.exits + 4 * k + q] ^ z[P0.exits + 4 * k + q]) | (a[P0.exits + 4 * k + 2 + q] ^ z[P0.exits + 4 * k + 2 + q]);
            exh[q] |= d;
            if (d && part_of) parts |= 1u << part_of[k % P0.nedge];
        }
    return parts;
}
/* Attacks 1 and 2. One line for a whole: changes that run; that change an answer; of those, with the exhaust differing in one
 * part only; then changes and cases with a wrong answer and that case's own exhaust untouched; with a wrong switch, the answer
 * right and the exhaust untouched; with a wrong answer and the exhaust of some start on that input; and of those, with the
 * answer of that start as well. */
static int runs(sg_runtime *rt, const cell *c, const char *label, const unsigned *off, unsigned parts) {
    static cell x;
    unsigned long long t[11] = {0};
    const unsigned cases = c->starts << c->bits, values = 1u << c->bits;
    uint8_t part_of[MAXEDGE];
    for (unsigned e = 0; e < P0.nedge; e++) {
        unsigned p = 0;
        while (p + 1 < parts && P0.edge[e] >= off[p + 1]) p++;
        part_of[e] = (uint8_t)p;
    }
    key_bytes = ((P0.rec - P0.exits) / 2 + 7) / 8;
    free(K0), free(K1);
    K0 = malloc((size_t)batches * SG_LANES * key_bytes), K1 = malloc((size_t)batches * SG_LANES * key_bytes);
    if (!K0 || !K1) return 1;
    case_keys(R0, K0);
    all_changes(c, 1);
    for (size_t i = 0; i < listed; i++) {
        unsigned long long wrong = 0, switches = 0, blind = 0, taken = 0;
        unsigned differs = 0, keyed = 0;
        x = *c;
        apply(&x, &list[i]);
        const int r = judge(rt, &x);
        if (r < 0) continue;
        t[0]++;
        if (!(r & 3)) continue;
        for (unsigned b = 0; b < batches; b++) {
            const unsigned n = cases - b * SG_LANES < SG_LANES ? cases - b * SG_LANES : SG_LANES;
            uint64_t ans[2], fin[2], exh[2];
            differs |= differ(c, R0 + (size_t)b * P0.rec, R1 + (size_t)b * P0.rec, n, part_of, ans, fin, exh);
            for (unsigned q = 0; q < 2; q++) {
                wrong += (unsigned)__builtin_popcountll(ans[q] & ~exh[q]), switches += (unsigned)__builtin_popcountll(fin[q] & ~ans[q] & ~exh[q]);
                for (uint64_t w = c->starts > 1 ? ans[q] : 0; w; w &= w - 1) { /* a checker who does not know the start */
                    const unsigned at = b * SG_LANES + 64 * q + (unsigned)__builtin_ctzll(w);
                    unsigned as = 0, with = 0;
                    if (!keyed) case_keys(R1, K1), keyed = 1;
                    for (unsigned s = 0; s < c->starts; s++) {
                        const unsigned other = s << c->bits | (at & (values - 1));
                        if (memcmp(K1 + (size_t)at * key_bytes, K0 + (size_t)other * key_bytes, key_bytes)) continue;
                        as = 1, with |= answer_of(R1, at) == answer_of(R0, other);
                    }
                    blind += as, taken += with;
                }
            }
        }
        if (r & 1) t[1]++, t[2] += __builtin_popcount(differs) == 1;
        t[3] += wrong != 0, t[4] += wrong, t[5] += switches != 0, t[6] += switches, t[7] += blind != 0, t[8] += blind, t[9] += taken != 0, t[10] += taken;
        if (wrong) printf("passes %s", label), show(&list[i]), printf(" cases %llu\n", wrong);
    }
    printf("runs %s", label);
    for (unsigned k = 0; k < 11; k++) printf(" %llu", t[k]);
    printf("\n");
    return 0;
}
/* Attack 3: pairs of one-element changes to two different elements, drawn from a fixed generator. */
static void pairs_of(sg_runtime *rt, const cell *c, const char *label, unsigned long long which) {
    uint64_t rng = 20261223u + which;
    all_changes(c, 0);
    memset(pair_tally, 0, sizeof pair_tally);
    for (unsigned k = 0; k < SAMPLED;) {
        const size_t i = (size_t)(step(&rng) >> 8) % listed, j = (size_t)(step(&rng) >> 8) % listed;
        if (!different_elements(&list[i], &list[j])) continue;
        count_pair(rt, c, label, &list[i], &list[j]), k++;
    }
    printf("total %s sampled-pairs %zu", label, listed);
    for (int q = 0; q < 7; q++) printf(" %llu", pair_tally[q]);
    printf("\n");
}
/* Attack 4. For each escape that leaves a switch wrong, each different pair of the state it leaves and the right one, and
 * each input: one more operation from the wrong state beside the correct whole from the right one. First with the correct
 * whole, then with the changed one: runs; that fail; with the exhaust differing; with a wrong answer and the exhaust the
 * same; with a wrong switch, the answer right and the exhaust the same; with nothing differing.
 * With each: for every change, each case that ends with a wrong switch, a right answer and its own exhaust untouched. */
static int once_more(sg_runtime *rt, const cell *c, const char *label, int each) {
    static cell x;
    static sg_plane from[SG_LANES], W[MAXS << MAXBITS], F[MAXS << MAXBITS];
    static uint64_t quiet[(MAXS << MAXBITS) / 64];
    const unsigned cases = c->starts << c->bits, values = 1u << c->bits;
    unsigned long long t[2][6] = {{0}}, escapes = 0, states = 0;
    uint64_t *ref = malloc(P0.rec * 8), *got = malloc(P0.rec * 8);
    sg_program *p0 = build(c);
    if (!ref || !got || !p0 || values > SG_LANES) return 1;
    all_changes(c, 1);
    for (size_t i = 0; i < listed; i++) {
        unsigned n = 0;
        x = *c;
        apply(&x, &list[i]);
        const int r = judge(rt, &x);
        if (each ? r < 0 || !(r & 2) : r != 2) continue;
        for (unsigned b = 0; b < batches; b++) {
            uint64_t ans[2], fin[2], exh[2];
            differ(c, R0 + (size_t)b * P0.rec, R1 + (size_t)b * P0.rec, cases - b * SG_LANES < SG_LANES ? cases - b * SG_LANES : SG_LANES, NULL, ans, fin, exh);
            for (unsigned q = 0; q < 2; q++) quiet[2 * b + q] = fin[q] & ~ans[q] & ~exh[q];
        }
        for (unsigned q = 0; q < cases; q++) {
            sg_plane w = {{0}}, f = {{0}};
            unsigned k = 0;
            if (!(quiet[q / 64] >> q % 64 & 1)) continue;
            memcpy(w.w, R1 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw, P0.finw * 8);
            memcpy(f.w, R0 + (size_t)(q / SG_LANES) * P0.rec + FINAL + (q % SG_LANES) * P0.finw, P0.finw * 8);
            while (k < n && (memcmp(&W[k], &w, sizeof w) || memcmp(&F[k], &f, sizeof f))) k++;
            if (k == n) W[n] = w, F[n++] = f;
        }
        if (!n) continue;
        escapes++, states += n;
        sg_program *px = build(&x);
        if (!px) return 1;
        for (unsigned k = 0; k < n; k++) {
            for (unsigned v = 0; v < values; v++) from[v] = F[k];
            if (observe(rt, c, &P0, p0, from, values, ref)) return 1;
            for (unsigned v = 0; v < values; v++) from[v] = W[k];
            for (unsigned stays = 0; stays < 2; stays++) {
                uint64_t ans[2], fin[2], exh[2], failed[2] = {0, 0};
                if (observe(rt, stays ? &x : c, stays ? &P1 : &P0, stays ? px : p0, from, values, got)) return 1;
                differ(c, ref, got, values, NULL, ans, fin, exh);
                for (unsigned v = 0; v < values; v++) if (((const uint8_t *)(got + STATUS))[v] || ((const uint8_t *)(ref + STATUS))[v]) failed[v / 64] |= bit(v);
                t[stays][0] += values;
                for (unsigned q = 0; q < 2; q++) {
                    const uint64_t all = q * 64 >= values ? 0 : values - q * 64 >= 64 ? ~0ull : (1ull << (values - q * 64)) - 1, ok = all & ~failed[q];
                    t[stays][1] += (unsigned)__builtin_popcountll(failed[q]), t[stays][2] += (unsigned)__builtin_popcountll(ok & exh[q]);
                    t[stays][3] += (unsigned)__builtin_popcountll(ok & ans[q] & ~exh[q]);
                    t[stays][4] += (unsigned)__builtin_popcountll(ok & fin[q] & ~ans[q] & ~exh[q]);
                    t[stays][5] += (unsigned)__builtin_popcountll(ok & ~fin[q] & ~ans[q] & ~exh[q]);
                }
            }
        }
        sg_program_free(px);
    }
    sg_program_free(p0), free(ref), free(got);
    printf("%s %s escapes %llu states %llu", each ? "after" : "next", label, escapes, states);
    for (unsigned stays = 0; stays < 2; stays++) {
        printf(" |");
        for (unsigned k = 0; k < 6; k++) printf(" %llu", t[stays][k]);
    }
    printf("\n");
    return 0;
}
/* Attack 5: the whole as a sealed cell file, and every case of it in words for a recount that shares no code with this. */
static int save_whole(sg_runtime *rt, cell *x, const char *dir, const char *name) {
    static uint8_t buf[MAXFILE];
    static plan pl;
    static sg_plane initial[SG_LANES];
    char path[512];
    sg_program *p;
    qsort(x->tap, x->taps, sizeof *x->tap, by_tick);
    const size_t size = seal(rt, buf, structure(x, buf), NULL);
    snprintf(path, sizeof path, "%s/%s.cell", dir, name);
    save(path, buf, size);
    if (plan_of(x, &pl) || !(p = build(x))) return 1;
    const unsigned cases = x->starts << x->bits;
    int bad = 0;
    for (unsigned first = 0; !bad && first < cases; first += SG_LANES) {
        const unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
        for (unsigned lane = 0; lane < n; lane++) initial[lane] = x->start[(first + lane) >> x->bits];
        bad = watch(rt, x, &pl, p, initial, n, first);
    }
    sg_program_free(p);
    if (bad) return 1;
    for (unsigned q = 0; q < cases; q++) {
        unsigned taps = 0, any = 0;
        for (unsigned i = 0; i < x->taps; i++) {
            unsigned k = x->tap[i][0] * x->sites + x->tap[i][1];
            taps |= (unsigned)(AP[q][k / 64] >> k % 64 & 1) << i;
        }
        printf("%s.cell %u %u %llx ", name, q, taps, (unsigned long long)(x->start[q >> x->bits].w[0] ^ AF[q]));
        for (unsigned b = 0; b < 2 * x->ticks * pl.nedge; b++)
            if (AK[q][b / 64] >> b % 64 & 1) printf("%s%u.%u.%u", any++ ? "," : "", b / 2 / pl.nedge, (unsigned)pl.edge[b / 2 % pl.nedge], b & 1);
        printf("%s\n", any ? "" : "-");
    }
    return 0;
}

static int join(sg_runtime *rt, int argc, char **argv) {
    static cell x;
    static whole w, seen[MAXSEEN];
    int kind = 0, mode = 0;
    if (argc < 7 || load_parts(rt, argv[2])) return 1;
    while (kind < SHAPES && strcmp(argv[3], shape_name[kind])) kind++;
    while (mode < MODES && strcmp(argv[4], mode_name[mode])) mode++;
    const unsigned n = (unsigned)atoi(argv[5]);
    if (kind == SHAPES || mode == MODES || argc != mode_args[mode] || (kind <= NET && (!n || n > MAXCHAIN))) return 1;
    const unsigned long long total = kind == CHAIN ? chains_of(n) : shape_count[kind], count = strtoull(argv[6], NULL, 10);
    const unsigned shard = argc == 9 ? (unsigned)atoi(argv[7]) : 0, shards = argc == 9 ? (unsigned)atoi(argv[8]) : 1;
    if ((kind == NET ? !count : !total) || (mode == DISTINCT && count > MAXSEEN)) return 1;
    uint64_t rng = (kind == CHAIN ? 20261222u : 20261223u) + n;
    unsigned long long tally[CLASSES][6] = {{0}}, distinct = 0;
    unsigned off[MAXPART], tap_of[MAXT];
    char said[96], label[48];
    for (unsigned long long i = 0; i < (count ? count : total); i++) {
        const unsigned long long which = kind == NET ? i : count ? step(&rng) % total : i;
        const unsigned in = shape(kind, n, which, &rng, &w, said, sizeof said);
        if (kind == CHAIN) snprintf(label, sizeof label, "n%u:%llu", n, which);
        else if (kind == NET) snprintf(label, sizeof label, "net%u:%llu", n, which);
        else snprintf(label, sizeof label, "%s:%llu", shape_name[kind], which);
        if (mode == SOUND) {
            unsigned long long one[4] = {0, 0, 0, 0};
            const int r = sound(rt, &w, one);
            if (r == 2) { printf("unfit %s\n", label); return 1; }
            for (unsigned c = 0; c < CLASSES; c++)
                if (in >> c & 1) {
                    tally[c][r ? 1 : 0]++;
                    for (unsigned q = 0; q < 4; q++) tally[c][2 + q] += one[q];
                }
            continue;
        }
        if (mode == DISTINCT) {
            unsigned long long k = 0;
            while (k < distinct && memcmp(&seen[k], &w, sizeof w)) k++;
            if (k == distinct) seen[distinct++] = w;
            continue;
        }
        if (i % shards != shard) continue;
        if (mode == SAVE) {
            snprintf(label, sizeof label, "%s-%u-%llu", shape_name[kind], n, which);
            if (assemble(&w, &x, off, tap_of) || save_whole(rt, &x, argv[7], label)) fprintf(stderr, "refused %s\n", label);
            continue;
        }
        free(R0), free(R1), R0 = R1 = NULL;
        if (assemble(&w, &x, off, tap_of) || ready(rt, &x)) { printf("refused %s\n", label); continue; }
        if (mode == FAULTS) {
            if (kind != CHAIN) printf("whole %s parts%s read-twice %u meeting %u\n", label, said, in >> 1 & 1, in >> 2 & 1);
            sweep(rt, &x, label, 0, 1, 0);
        } else if (mode == PAIRS_OF) pairs_of(rt, &x, label, which);
        else if (mode == RUNS ? runs(rt, &x, label, off, w.parts) : once_more(rt, &x, label, mode == AFTER)) return 1;
    }
    if (mode == DISTINCT) printf("distinct %s gates %u drawn %llu distinct %llu\n", shape_name[kind], n, count ? count : total, distinct);
    if (mode != SOUND) return 0;
    if (kind == CHAIN)
        printf("sound gates %u chains %llu built %llu refused %llu cases %llu answer %llu exhaust %llu switches %llu\n", n, tally[0][0] + tally[0][1],
               tally[0][0], tally[0][1], tally[0][2], tally[0][3], tally[0][4], tally[0][5]);
    else
        for (unsigned c = 0; c < CLASSES; c++)
            if (class_name[kind][c][0])
                printf("sound %s gates %u %s wholes %llu built %llu refused %llu cases %llu answer %llu exhaust %llu switches %llu\n", shape_name[kind], n,
                       class_name[kind][c], tally[c][0] + tally[c][1], tally[c][0], tally[c][1], tally[c][2], tally[c][3], tally[c][4], tally[c][5]);
    return 0;
}

int main(int argc, char **argv) {
    static uint8_t buf[MAXFILE];
    static cell c, tiled;
    if (argc < 3 || (argc < 4 && strcmp(argv[1], "scrub"))) { fprintf(stderr, "usage: open one FILE SHARD SHARDS [beyond] | tile FILE K SHARD SHARDS | two FILE SHARD SHARDS | sample FILE N |\n            closed FILE - | after FILE OP... | composite PATH LABEL SHARD SHARDS | confuse FILE SHARD SHARDS |\n            conceal FILE SHARD SHARDS | wrong FILE - | scrub OP... | concert FILE K SHARD SHARDS [held] |\n            probes FILE - | random FILE N | bare WIDTH HEIGHT | bench FILE REFERENCE LOOPS |\n            join DIR chain|net|into|out|through sound|distinct GATES COUNT | join DIR SHAPE save GATES COUNT OUT |\n            join DIR SHAPE faults|runs|pairs|next|after GATES COUNT SHARD SHARDS\n"); return 2; }
    sg_runtime *rt = open_backend(getenv("OPEN_BACKEND") ? getenv("OPEN_BACKEND") : HOST); /* scalar, as a second witness */
    if (!strcmp(argv[1], "composite") && argc == 6) {
        if (composite(argv[2], &tiled) || ready(rt, &tiled)) { fprintf(stderr, "%s: does not run\n", argv[2]); return 1; }
        printf("size %s sites %u ticks %u links %u pulses %u cases %u\n", argv[3], tiled.sites, tiled.ticks, tiled.links,
               tiled.fixed + tiled.conds, tiled.starts << tiled.bits);
        sweep(rt, &tiled, argv[3], (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]), 0);
        return 0;
    }
    if (!strcmp(argv[1], "bare") && argc == 4) return bare(rt, (unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (!strcmp(argv[1], "join")) return join(rt, argc, argv);
    size_t n = load(argv[2], buf), sect[SECTIONS + 1];
    if (verify(rt, buf, n) || !parse(buf, n - TAIL, &c, sect)) return 1;
    const char *name = strrchr(argv[2], '/');
    name = name ? name + 1 : argv[2];
    if (!strcmp(argv[1], "one") && argc >= 5) {
        if (ready(rt, &c) || (argc == 6 && beyond_start(rt, &c))) return 1;
        sweep(rt, &c, name, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argc == 6);
    } else if (!strcmp(argv[1], "tile") && argc == 6) {
        char label[64];
        snprintf(label, sizeof label, "%s*%s", name, argv[3]);
        if (tile(&c, (unsigned)atoi(argv[3]), &tiled) || ready(rt, &tiled)) { fprintf(stderr, "%s: does not tile\n", label); return 1; }
        printf("size %s sites %u links %u pulses %u cases %u\n", label, tiled.sites, tiled.links, tiled.fixed + tiled.conds, tiled.starts << tiled.bits);
        sweep(rt, &tiled, label, (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]), 0);
    } else if (!strcmp(argv[1], "two") && argc == 5) {
        if (ready(rt, &c)) return 1;
        local_changes(&c);
        unsigned shard = (unsigned)atoi(argv[3]), shards = (unsigned)atoi(argv[4]);
        for (size_t i = shard; i < listed; i += shards)
            for (size_t j = i + 1; j < listed; j++)
                if (different_elements(&list[i], &list[j])) count_pair(rt, &c, name, &list[i], &list[j]);
        printf("total %s local-pairs %zu", name, listed);
        for (int q = 0; q < 7; q++) printf(" %llu", pair_tally[q]);
        printf("\n");
    } else if (!strcmp(argv[1], "sample") && argc == 4) {
        if (ready(rt, &c)) return 1;
        all_changes(&c, 0);
        uint64_t rng = 20261222;
        for (unsigned long long k = 0, want = strtoull(argv[3], NULL, 10); k < want;) {
            rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
            size_t i = (size_t)(rng >> 8) % listed;
            rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
            size_t j = (size_t)(rng >> 8) % listed;
            if (!different_elements(&list[i], &list[j])) continue;
            count_pair(rt, &c, name, &list[i], &list[j]), k++;
        }
        printf("total %s sampled-pairs %zu", name, listed);
        for (int q = 0; q < 7; q++) printf(" %llu", pair_tally[q]);
        printf("\n");
    } else if (!strcmp(argv[1], "concert") && (argc == 6 || (argc == 7 && !strcmp(argv[6], "held")))) {
        unsigned k = (unsigned)atoi(argv[3]);
        char label[64];
        snprintf(label, sizeof label, "%s*%u%s", name, k, argc == 7 ? "+start" : "");
        if (k > 1 && tile(&c, k, &tiled)) return 1;
        if (concert(rt, k > 1 ? &tiled : &c, label, (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]), argc == 7)) return 1;
    } else if (!strcmp(argv[1], "bench") && argc == 5) {
        if (bench(rt, &c, name, argv[3], (unsigned)atoi(argv[4]))) { fprintf(stderr, "%s: no reference named %s\n", name, argv[3]); return 1; }
    } else if (!strcmp(argv[1], "probes") && argc == 4) {
        verdict v[2];
        unsigned taps_fixed;
        if (survey(rt, &c, v, &taps_fixed)) { fprintf(stderr, "%s: does not run\n", name); return 1; }
        printf("probes %s cases %u exhausts %u probes %u fixed %u knowing %u flips %u fixed %u knowing %u taps %u fixed %u\n", name,
               c.starts << c.bits, v[0].groups, v[0].vary, v[0].fixed, v[1].fixed, v[0].flips, v[0].flips_fixed, v[1].flips_fixed, c.taps, taps_fixed);
    } else if (!strcmp(argv[1], "random") && argc == 4) {
        const unsigned want = (unsigned)atoi(argv[3]);
        unsigned got = 0, refused = 0;
        unsigned long long redrawn = 0;
        uint64_t rng = 20261222u + c.sites;
        while (got < want && refused < 1000 * want) {
            tiled = c;
            /* a link the runtime refuses is drawn again: it delivers only to an open port, once a tick */
            for (unsigned i = 0; i < c.links; i++)
                for (sg_program *p = NULL; !p; redrawn += !p) {
                    unsigned tick = (unsigned)(step(&rng) % (c.ticks - 1));
                    tiled.link[i][0] = (uint16_t)tick, tiled.link[i][1] = (uint16_t)(step(&rng) % c.sites);
                    tiled.link[i][2] = (uint16_t)(tick + 1 + step(&rng) % (c.ticks - 1 - tick)), tiled.link[i][3] = (uint16_t)(step(&rng) % c.sites);
                    tiled.links = i + 1;
                    if ((p = build(&tiled))) sg_program_free(p);
                }
            verdict v[2];
            if (survey(rt, &tiled, v, NULL)) { refused++; continue; }
            printf("random %s %u exhausts %u inputs-exhausts %u probes %u fixed %u knowing %u flips %u fixed %u knowing %u\n", name, got++,
                   v[0].groups, v[1].groups, v[0].vary, v[0].fixed, v[1].fixed, v[0].flips, v[0].flips_fixed, v[1].flips_fixed);
        }
        printf("total %s accepted %u refused %u links-redrawn %llu\n", name, got, refused, redrawn);
    } else if (!strcmp(argv[1], "confuse") && argc == 5) {
        if (confuse(rt, &c, name, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]))) return 1;
    } else if (!strcmp(argv[1], "conceal") && argc == 5) {
        if (conceal(rt, &c, name, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]))) return 1;
    } else if (!strcmp(argv[1], "wrong") && argc == 4) {
        if (wrong(rt, &c, name)) return 1;
    } else if (!strcmp(argv[1], "scrub")) {
        for (int k = 2; k < argc && ops < MAXOPS; k++, ops++) {
            size_t m = load(argv[k], buf);
            if (verify(rt, buf, m) || !parse(buf, m - TAIL, &op_cell[ops], sect) || plan_of(&op_cell[ops], &op_plan[ops]) ||
                !(op_program[ops] = build(&op_cell[ops])))
                return 1;
        }
        if (scrub(rt)) return 1;
    } else if (!strcmp(argv[1], "closed") && argc == 4) {
        if (closed(rt, &c, name)) return 1;
    } else if (!strcmp(argv[1], "after")) {
        for (int k = 3; k < argc && ops < MAXOPS; k++, ops++) {
            size_t m = load(argv[k], buf);
            if (verify(rt, buf, m) || !parse(buf, m - TAIL, &op_cell[ops], sect) || plan_of(&op_cell[ops], &op_plan[ops]) ||
                !(op_program[ops] = build(&op_cell[ops])))
                return 1;
        }
        if (after(rt, &c, name)) return 1;
    } else return 2;
    sg_close(rt);
    return 0;
}
