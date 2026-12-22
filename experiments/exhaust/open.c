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
 *   open composite PATH LABEL SHARD SHARDS   the sweep on a composite of journal/closed_loop.md */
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

int main(int argc, char **argv) {
    static uint8_t buf[MAXFILE];
    static cell c, tiled;
    if (argc < 4) { fprintf(stderr, "usage: open one FILE SHARD SHARDS [beyond] | tile FILE K SHARD SHARDS | two FILE SHARD SHARDS | sample FILE N |\n            closed FILE - | after FILE OP... | composite PATH LABEL SHARD SHARDS\n"); return 2; }
    sg_runtime *rt = open_backend(getenv("OPEN_BACKEND") ? getenv("OPEN_BACKEND") : HOST); /* scalar, as a second witness */
    if (!strcmp(argv[1], "composite") && argc == 6) {
        if (composite(argv[2], &tiled) || ready(rt, &tiled)) { fprintf(stderr, "%s: does not run\n", argv[2]); return 1; }
        printf("size %s sites %u ticks %u links %u pulses %u cases %u\n", argv[3], tiled.sites, tiled.ticks, tiled.links,
               tiled.fixed + tiled.conds, tiled.starts << tiled.bits);
        sweep(rt, &tiled, argv[3], (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]), 0);
        return 0;
    }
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
