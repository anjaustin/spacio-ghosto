/* For journal/adder.md: a ripple-carry adder compiled from four gate files into one whole in the runtime,
 * checked against a reference assembled from the files' own exhausts. Built on the cell tool's reader:
 * that file is included whole, with its main set aside.
 *
 *   adder DIR limit STRIDE                    the first width that does not build, and the call that refuses it
 *   adder DIR sound W STRIDE all|N            every case, or N drawn and eight named: answer, exhaust, switches
 *   adder DIR time W STRIDE LOOPS             sizes and times a case, medians of nine
 *   adder DIR faults W STRIDE all|N SHARD SHARDS   every one-element change on every case, or N drawn on 128 cases each
 *   adder DIR dump W STRIDE all|N             the whole and what it does, in words, for adder.py
 *   adder DIR save W STRIDE OUT LIST          the whole as bytes for run.c, and its list of gates as bytes
 *   adder DIR footprint W STRIDE BATCHES      what the whole occupies: on disk, in memory, on the stack, in sites and ticks
 *
 * For journal/adder_sparse.md, reading only the places where a gate's file can have a pulse:
 *
 *   adder DIR places W STRIDE BATCHES         the places, and whether drawn cases keep to them
 *   adder DIR sparse W STRIDE all|N           as sound, from a run that reads only the places; ADDER_BREAK=1 swaps the reference's inputs
 *   adder DIR paired W STRIDE all|N SHARD SHARDS   as faults, each change judged by the whole exhaust and by the places
 *   adder DIR time-sparse W STRIDE LOOPS      times a case read each way, medians of nine
 *   adder DIR dump-places W STRIDE all|N      the whole and what a sparse run reads, in words, for adder_sparse.py
 *
 * The backend is NEON on an ARM64 host unless ADDER_BACKEND=scalar. */
#define _DARWIN_C_SOURCE /* mincore and MAP_ANON, for the footprint */
#define _DEFAULT_SOURCE
#define main cell_main
#include "../cellfile/cell.c"
#undef main
#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>

enum { FILES = 4, MAXGATE = 1024, MAXSITE = 2048, MAXPULSE = 8192, MAXLINK = 8192, MAXOUT = 64, WINDOW = 12, FIXED = 0xffff, MAXEXIT = 24,
       KINDS = 6, NAMED = 8, MAXPLACE = 8192 };
enum { ANDNOT, NOTAND, AND, OR };
enum { DELETE, MOVE_PULSE, MOVE_SOURCE, MOVE_DELIVERY, ADD_PULSE, ADD_LINK };
static const char *const file_name[FILES] = {"gate-b1", "gate-b3", "gate-b5", "gate-b8"};
static const char *const kind_name[KINDS] = {"delete", "move-pulse", "move-source", "move-delivery", "add-pulse", "add-link"};
static cell GATE[FILES];

/* What a gate file does alone in some number of ticks, on each of its four cases. */
typedef struct {
    uint8_t done, answers, count[4], flips[4], acts[4];
    struct { uint16_t tick; uint8_t site, east; } exit[4][MAXEXIT];
    struct { uint16_t tick; uint8_t site; } act[4][MAXEXIT]; /* where it has a pulse */
} alone;
static alone ALONE[FILES][SG_TICKS + 1];
/* A gate reads earlier gates, or input bit b written as -1 - b. A pulse is put on the cases where its input bit is 1, or with FIXED on all. */
typedef struct { uint8_t file; uint16_t level; int16_t src[2]; } gate;
typedef struct { uint16_t tick, site, bit; } pulse;
typedef struct {
    unsigned ticks, sites, grids, pulses, links, bits, outs, gates, levels;
    gate g[MAXGATE];
    uint16_t at[MAXGATE], off[MAXGATE], out_gate[MAXOUT], out[MAXOUT][2], out_order[MAXOUT], link[MAXLINK][4];
    uint8_t grid[MAXSITE][2];
    pulse pulse[MAXPULSE];
    const alone *alone[MAXGATE];
    sg_plane start;
    unsigned column; /* for journal/three_adders.md: not gates but one column of this many bits, starting from the complement of a */
} net;
typedef struct { sg_lanes answer[MAXOUT]; sg_plane final[SG_LANES]; sg_error status[SG_LANES]; } seen;

static sg_point IN[MAXPULSE], TAP[SG_TICKS * SG_SITES];
static uint64_t SEEN[SG_TICKS * SG_SITES][4], REF[SG_TICKS * SG_SITES][4]; /* for each tick and site: the runs that leave north, then east */
static uint64_t rng_state;
static uint64_t step(void) { rng_state ^= rng_state << 13, rng_state ^= rng_state >> 7, rng_state ^= rng_state << 17; return rng_state; }

static int by_place(const void *a, const void *b) {
    const pulse *x = a, *y = b;
    return x->tick != y->tick ? (int)x->tick - (int)y->tick : (int)x->site - (int)y->site;
}
static unsigned add_gate(net *n, unsigned file, int a, int b) {
    unsigned level = 1;
    if (a >= 0 && n->g[a].level >= level) level = n->g[a].level + 1u;
    if (b >= 0 && n->g[b].level >= level) level = n->g[b].level + 1u;
    n->g[n->gates] = (gate){(uint8_t)file, (uint16_t)level, {(int16_t)a, (int16_t)b}};
    return n->gates++;
}
/* The gates of a ripple-carry adder: inputs a in bits 0 to w - 1, b in w to 2w - 1, the carry in bit 2w. */
static int adder(net *n, unsigned w) {
    memset(n, 0, sizeof *n);
    if (!w || 9 * w > MAXGATE || w + 1 > MAXOUT || 2 * w + 1 > 63) return 1;
    n->bits = 2 * w + 1;
    int carry = -1 - (int)(2 * w);
    for (unsigned i = 0; i < w; i++) {
        const int a = -1 - (int)i, b = -1 - (int)(w + i);
        const int a_only = (int)add_gate(n, ANDNOT, a, b), b_only = (int)add_gate(n, NOTAND, a, b), both = (int)add_gate(n, AND, a, b);
        const int x = (int)add_gate(n, OR, a_only, b_only);
        const int x_only = (int)add_gate(n, ANDNOT, x, carry), c_only = (int)add_gate(n, NOTAND, x, carry), through = (int)add_gate(n, AND, carry, x);
        n->out_gate[n->outs++] = (uint16_t)add_gate(n, OR, x_only, c_only);
        carry = (int)add_gate(n, OR, both, through);
    }
    n->out_gate[n->outs++] = (uint16_t)carry;
    return 0;
}
/* Places every gate: its own grid, its level's ticks, its pulses and the links that join it. 1 if it does not fit this tool's tables. */
static int lay(net *n, unsigned stride) {
    n->sites = n->grids = n->pulses = n->links = n->levels = 0;
    n->start = (sg_plane){{0}};
    for (unsigned k = 0; k < n->gates; k++) {
        const cell *c = &GATE[n->g[k].file];
        const unsigned at = stride * (n->g[k].level - 1u), off = n->sites;
        if (n->g[k].level > n->levels) n->levels = n->g[k].level;
        if (n->grids + c->grids > MAXSITE || off + c->sites > MAXSITE || n->pulses + c->fixed + c->conds > MAXPULSE || n->links + c->conds + c->links > MAXLINK) return 1;
        n->at[k] = (uint16_t)at, n->off[k] = (uint16_t)off;
        memcpy(n->grid[n->grids], c->grid, c->grids * sizeof *c->grid), n->grids += c->grids;
        for (unsigned s = 0; s < c->sites; s++) if (has(&c->start[0], s) && off + s < SG_SITES) put(&n->start, off + s);
        for (unsigned i = 0; i < c->fixed; i++) n->pulse[n->pulses++] = (pulse){(uint16_t)(at + c->pulse[i][0]), (uint16_t)(off + c->pulse[i][1]), FIXED};
        for (unsigned i = 0; i < c->conds; i++) {
            const cond *x = &c->when[i];
            const int from = n->g[k].src[x->bit];
            if (from < 0) n->pulse[n->pulses++] = (pulse){(uint16_t)(at + x->tick), (uint16_t)(off + x->site), (uint16_t)(-1 - from)};
            else { /* the join: from the tap of the gate read, to where this gate's file puts the pulse */
                const cell *r = &GATE[n->g[from].file];
                uint16_t *l = n->link[n->links++];
                l[0] = (uint16_t)(n->at[from] + r->tap[0][0]), l[1] = (uint16_t)(n->off[from] + r->tap[0][1]);
                l[2] = (uint16_t)(at + x->tick), l[3] = (uint16_t)(off + x->site);
            }
        }
        for (unsigned i = 0; i < c->links; i++) {
            uint16_t *l = n->link[n->links++];
            l[0] = (uint16_t)(at + c->link[i][0]), l[1] = (uint16_t)(off + c->link[i][1]), l[2] = (uint16_t)(at + c->link[i][2]), l[3] = (uint16_t)(off + c->link[i][3]);
        }
        n->sites += c->sites;
    }
    n->ticks = stride * (n->levels - 1) + WINDOW;
    for (unsigned i = 0; i < n->outs; i++) {
        const unsigned k = n->out_gate[i], j = i;
        n->out[i][0] = (uint16_t)(n->at[k] + GATE[n->g[k].file].tap[0][0]), n->out[i][1] = (uint16_t)(n->off[k] + GATE[n->g[k].file].tap[0][1]);
        n->out_order[j] = (uint16_t)i;
    }
    for (unsigned i = 1; i < n->outs; i++) /* the runtime wants taps in rising order of tick */
        for (unsigned j = i; j && n->out[n->out_order[j - 1]][0] > n->out[n->out_order[j]][0]; j--) {
            const uint16_t t = n->out_order[j];
            n->out_order[j] = n->out_order[j - 1], n->out_order[j - 1] = t;
        }
    qsort(n->pulse, n->pulses, sizeof *n->pulse, by_place);
    return 0;
}
/* The whole as a program of the runtime. On refusal, says which call refused and why. */
static sg_program *make(const net *n, const char **call, sg_error *why) {
    sg_program *p = sg_program_new(n->ticks);
    sg_error e = p ? SG_OK : SG_LIMIT;
    *call = "sg_program_new";
    for (unsigned i = 0; !e && i < n->grids; i++) *call = "sg_grid", e = sg_grid(p, n->grid[i][0], n->grid[i][1]);
    for (unsigned i = 0; !e && i < n->pulses; i++) if (n->pulse[i].bit == FIXED) *call = "sg_drive", e = sg_drive(p, n->pulse[i].tick, n->pulse[i].site);
    for (unsigned i = 0; !e && i < n->links; i++) *call = "sg_wire", e = sg_wire(p, n->link[i][0], n->link[i][1], n->link[i][2], n->link[i][3]);
    *why = e;
    if (e) { sg_program_free(p); return NULL; }
    return p;
}
/* Runs the cases v, 128 at most. With all, every site is read on every tick and SEEN is filled with the exhaust. 1 if the call is refused. */
static sg_plane INITIAL[SG_LANES];
/* The starting switches of case v: the net's own, or in a column the complement of a under a top site that is set. */
static sg_plane start_of(const net *n, uint64_t v) {
    sg_plane s = n->start;
    if (n->column) s.w[0] = (~v & ((1ull << n->column) - 1)) | 1ull << n->column;
    return s;
}
/* The inputs of the cases v into IN and their starting switches into INITIAL: how many inputs. */
static unsigned inputs_of(const net *n, const uint64_t *v, unsigned lanes) {
    unsigned inputs = 0;
    for (unsigned i = 0; i < n->pulses; i++) {
        if (n->pulse[i].bit == FIXED) continue;
        IN[inputs] = (sg_point){n->pulse[i].tick, n->pulse[i].site, {{0, 0}}};
        for (unsigned lane = 0; lane < lanes; lane++) if (v[lane] >> n->pulse[i].bit & 1) IN[inputs].lanes.w[lane / 64] |= bit(lane);
        inputs++;
    }
    if (n->column) for (unsigned lane = 0; lane < lanes; lane++) INITIAL[lane] = start_of(n, v[lane]);
    else for (unsigned lane = 0; lane < lanes; lane++) INITIAL[lane] = n->start;
    return inputs;
}
static int run_net(sg_runtime *rt, const net *n, const sg_program *p, const uint64_t *v, unsigned lanes, int all, seen *o) {
    const unsigned inputs = inputs_of(n, v, lanes);
    unsigned taps = 0;
    if (all) for (unsigned t = 0; t < n->ticks; t++) for (unsigned s = 0; s < n->sites; s++) TAP[taps++] = (sg_point){(uint16_t)t, (uint16_t)s, {{0, 0}}};
    else for (unsigned i = 0; i < n->outs; i++) TAP[taps++] = (sg_point){n->out[n->out_order[i]][0], n->out[n->out_order[i]][1], {{0, 0}}};
    if (sg_execute_lanes(rt, p, INITIAL, lanes, IN, inputs, TAP, taps, o->final, o->status)) return 1;
    for (unsigned i = 0; i < n->outs; i++) o->answer[all ? i : n->out_order[i]] = TAP[all ? (size_t)n->out[i][0] * n->sites + n->out[i][1] : i].lanes;
    if (!all) return 0;
    for (unsigned g = 0, at = 0; g < n->grids; at += (unsigned)n->grid[g][0] * n->grid[g][1], g++) {
        const unsigned gw = n->grid[g][0], size = gw * n->grid[g][1];
        for (unsigned k = 0; k < size; k++) {
            const unsigned s = at + k, north = k + gw >= size, east = k % gw == gw - 1;
            uint64_t way[2] = {has(&n->start, s) ? ~0ull : 0, has(&n->start, s) ? ~0ull : 0};
            if (n->column) {
                way[0] = way[1] = 0;
                for (unsigned lane = 0; lane < lanes; lane++) if (has(&INITIAL[lane], s)) way[lane / 64] |= bit(lane);
            }
            for (unsigned t = 0; t < n->ticks; t++) {
                const uint64_t *active = TAP[(size_t)t * n->sites + s].lanes.w;
                uint64_t *x = SEEN[(size_t)t * n->sites + s];
                for (unsigned q = 0; q < 2; q++) x[q] = north ? active[q] & ~way[q] : 0, x[2 + q] = east ? active[q] & way[q] : 0, way[q] ^= active[q];
            }
        }
    }
    return 0;
}
/* One gate file alone for some number of ticks, through the same builder and the same reading. */
static const alone *alone_of(sg_runtime *rt, unsigned file, unsigned ticks) {
    static net one;
    static seen o;
    static const uint64_t v[4] = {0, 1, 2, 3};
    alone *a = &ALONE[file][ticks];
    const char *call;
    sg_error why;
    sg_program *p;
    if (a->done) return a;
    memset(&one, 0, sizeof one);
    one.bits = 2, one.out_gate[one.outs++] = (uint16_t)add_gate(&one, file, -1, -2);
    if (lay(&one, WINDOW)) return NULL;
    one.ticks = ticks;
    if (!(p = make(&one, &call, &why))) return NULL;
    const int bad = run_net(rt, &one, p, v, 4, 1, &o);
    sg_program_free(p);
    if (bad) return NULL;
    for (unsigned q = 0; q < 4; q++) {
        if (o.status[q]) return NULL;
        a->answers |= (uint8_t)((o.answer[0].w[0] >> q & 1) << q), a->flips[q] = (uint8_t)(o.final[q].w[0] ^ one.start.w[0]);
        for (unsigned t = 0; t < ticks; t++)
            for (unsigned s = 0; s < one.sites; s++) {
                if (TAP[(size_t)t * one.sites + s].lanes.w[0] >> q & 1) {
                    if (a->acts[q] == MAXEXIT) return NULL;
                    a->act[q][a->acts[q]].tick = (uint16_t)t, a->act[q][a->acts[q]++].site = (uint8_t)s;
                }
                for (unsigned d = 0; d < 2; d++)
                    if (SEEN[(size_t)t * one.sites + s][2 * d] >> q & 1) {
                        if (a->count[q] == MAXEXIT) return NULL;
                        a->exit[q][a->count[q]].tick = (uint16_t)t, a->exit[q][a->count[q]].site = (uint8_t)s, a->exit[q][a->count[q]++].east = (uint8_t)d;
                    }
            }
    }
    a->done = 1;
    return a;
}
static int prepare(sg_runtime *rt, net *n) {
    for (unsigned k = 0; k < n->gates; k++) if (n->ticks <= n->at[k] || !(n->alone[k] = alone_of(rt, n->g[k].file, n->ticks - n->at[k]))) return 1;
    return 0;
}
/* What the files say the whole does on the cases v: REF, the answers and the final switches. */
static void reference(const net *n, const uint64_t *v, unsigned lanes, sg_lanes *answer, sg_plane *final) {
    static uint8_t value[MAXGATE];
    memset(REF, 0, (size_t)n->ticks * n->sites * sizeof *REF);
    for (unsigned i = 0; i < n->outs; i++) answer[i] = (sg_lanes){{0, 0}};
    for (unsigned lane = 0; lane < lanes; lane++) {
        final[lane] = n->start;
        for (unsigned k = 0; k < n->gates; k++) {
            const alone *a = n->alone[k];
            const int s0 = n->g[k].src[0], s1 = n->g[k].src[1];
            const unsigned on = (unsigned)(s0 < 0 ? v[lane] >> (-1 - s0) & 1 : value[s0]) | (unsigned)(s1 < 0 ? v[lane] >> (-1 - s1) & 1 : value[s1]) << 1;
            value[k] = a->answers >> on & 1;
            for (unsigned i = 0; i < a->count[on]; i++)
                REF[(size_t)(n->at[k] + a->exit[on][i].tick) * n->sites + n->off[k] + a->exit[on][i].site][2 * a->exit[on][i].east + lane / 64] |= bit(lane);
            for (unsigned s = 0; s < 8; s++) if (a->flips[on] >> s & 1) final[lane].w[(n->off[k] + s) / 64] ^= bit(n->off[k] + s);
        }
        for (unsigned i = 0; i < n->outs; i++) if (value[n->out_gate[i]]) answer[i].w[lane / 64] |= bit(lane);
    }
}
/* The runs where what was seen differs from the reference: the answer, the exhaust, the final switches; and the runs that failed. */
static void differ(const net *n, const seen *o, unsigned lanes, const sg_lanes *answer, const sg_plane *final, uint64_t ans[2], uint64_t exh[2],
                   uint64_t fin[2], uint64_t failed[2]) {
    ans[0] = ans[1] = exh[0] = exh[1] = fin[0] = fin[1] = failed[0] = failed[1] = 0;
    for (unsigned i = 0; i < n->outs; i++) for (unsigned q = 0; q < 2; q++) ans[q] |= o->answer[i].w[q] ^ answer[i].w[q];
    for (size_t k = 0, end = (size_t)n->ticks * n->sites; k < end; k++)
        for (unsigned q = 0; q < 2; q++) exh[q] |= (SEEN[k][q] ^ REF[k][q]) | (SEEN[k][2 + q] ^ REF[k][2 + q]);
    for (unsigned lane = 0; lane < lanes; lane++) {
        if (o->status[lane]) failed[lane / 64] |= bit(lane);
        if (memcmp(&o->final[lane], &final[lane], sizeof *final)) fin[lane / 64] |= bit(lane);
    }
}
static uint64_t sum_of(uint64_t v, unsigned w) {
    const uint64_t mask = (1ull << w) - 1;
    return (v & mask) + (v >> w & mask) + (v >> 2 * w & 1);
}
static uint64_t named(unsigned i, unsigned w) {
    const uint64_t m = (1ull << w) - 1, odd = 0x5555555555555555ull & m, even = 0xaaaaaaaaaaaaaaaaull & m, c = 1ull << 2 * w;
    const uint64_t cases[NAMED] = {0, m | m << w | c, m | c, m << w | c, odd | even << w, even | odd << w | c, odd | odd << w, m | 1ull << w};
    return cases[i];
}
static unsigned popcount2(const uint64_t x[2]) { return (unsigned)__builtin_popcountll(x[0]) + (unsigned)__builtin_popcountll(x[1]); }

static net N, X;
static seen O;
static sg_lanes want[MAXOUT];
static sg_plane want_final[SG_LANES];

static int limit(unsigned stride) {
    for (unsigned w = 1;; w++) {
        const char *call = "this tool";
        sg_error why = SG_LIMIT;
        sg_program *p = adder(&N, w) || lay(&N, stride) ? NULL : make(&N, &call, &why);
        if (!p) {
            printf("limit stride %u builds to %u refused at %u by %s: %s (sites %u ticks %u links %u)\n", stride, w - 1, w, call, sg_error_text(why),
                   N.sites, N.ticks, N.links);
            return 0;
        }
        sg_program_free(p);
    }
}
/* cases; with the right sum; where the files' own tables give the right sum; with the assembled exhaust; with the files' final switches; that failed */
static int sound(sg_runtime *rt, unsigned w, unsigned stride, const char *how) {
    const int every = !strcmp(how, "all");
    const unsigned long long drawn = every ? 0 : strtoull(how, NULL, 10), total = every ? 1ull << (2 * w + 1) : drawn + NAMED;
    unsigned long long t[6] = {0};
    const char *call;
    sg_error why;
    sg_program *p;
    if (adder(&N, w) || lay(&N, stride) || !(p = make(&N, &call, &why)) || prepare(rt, &N)) return 1;
    rng_state = 20261224u + w;
    for (unsigned long long first = 0; first < total; first += SG_LANES) {
        const unsigned lanes = total - first < SG_LANES ? (unsigned)(total - first) : SG_LANES;
        uint64_t v[SG_LANES], ans[2], exh[2], fin[2], failed[2];
        for (unsigned lane = 0; lane < lanes; lane++)
            v[lane] = every ? first + lane : first + lane < drawn ? step() & ((1ull << (2 * w + 1)) - 1) : named((unsigned)(first + lane - drawn), w);
        if (run_net(rt, &N, p, v, lanes, 1, &O)) return 1;
        reference(&N, v, lanes, want, want_final);
        differ(&N, &O, lanes, want, want_final, ans, exh, fin, failed);
        for (unsigned lane = 0; lane < lanes; lane++) {
            uint64_t got = 0, said = 0;
            for (unsigned i = 0; i < N.outs; i++) got |= (O.answer[i].w[lane / 64] >> lane % 64 & 1) << i, said |= (want[i].w[lane / 64] >> lane % 64 & 1) << i;
            t[1] += got == sum_of(v[lane], w), t[2] += said == sum_of(v[lane], w);
        }
        t[0] += lanes, t[3] += lanes - popcount2(exh), t[4] += lanes - popcount2(fin), t[5] += popcount2(failed);
    }
    sg_program_free(p);
    printf("sound width %u stride %u %s cases %llu sum %llu files-sum %llu exhaust %llu switches %llu failed %llu\n", w, stride, every ? "every" : "drawn",
           t[0], t[1], t[2], t[3], t[4], t[5]);
    return 0;
}
typedef uint64_t (*add_fn)(uint64_t, unsigned);
static add_fn volatile add_ref = sum_of; /* volatile: the compiler cannot see which function is called */
static uint64_t ref_all(const uint64_t *v, unsigned w, unsigned times) {
    uint64_t sink = 0;
    for (unsigned lane = 0; lane < SG_LANES; lane++) for (unsigned k = 0; k < times; k++) sink += add_ref(v[lane], w);
    return sink;
}
static unsigned compare_all(const net *n, const seen *o) {
    uint64_t ans[2], exh[2], fin[2], failed[2];
    differ(n, o, SG_LANES, want, want_final, ans, exh, fin, failed);
    return popcount2(ans) + popcount2(exh) + popcount2(fin);
}
static sg_program *whole(unsigned w, unsigned stride) {
    const char *call;
    sg_error why;
    return adder(&X, w) || lay(&X, stride) ? NULL : make(&X, &call, &why);
}
static int time_it(sg_runtime *rt, unsigned w, unsigned stride, unsigned loops) {
    const char *call;
    sg_error why;
    sg_program *p;
    uint64_t v[SG_LANES];
    double building, answer, exhaust, checking, c_once, c_twice;
    volatile uint64_t sink = 0;
    if (adder(&N, w) || lay(&N, stride) || !(p = make(&N, &call, &why)) || prepare(rt, &N)) return 1;
    rng_state = 20261224u + w;
    for (unsigned lane = 0; lane < SG_LANES; lane++) v[lane] = step() & ((1ull << (2 * w + 1)) - 1);
    unsigned conditional = 0;
    for (unsigned i = 0; i < N.pulses; i++) conditional += N.pulse[i].bit != FIXED;
    TIME(building, loops, { sg_program *q = whole(w, stride); sink += q != NULL; sg_program_free(q); });
    TIME(answer, loops, sink += (unsigned)run_net(rt, &N, p, v, SG_LANES, 0, &O));
    TIME(exhaust, loops, sink += (unsigned)run_net(rt, &N, p, v, SG_LANES, 1, &O));
    TIME(checking, loops, { reference(&N, v, SG_LANES, want, want_final); sink += compare_all(&N, &O); });
    TIME(c_once, 1000u * loops, sink += ref_all(v, w, 1));
    TIME(c_twice, 1000u * loops, sink += ref_all(v, w, 2));
    if (compare_all(&N, &O)) return 1;
    sg_program_free(p);
    printf("{\"width\": %u, \"stride\": %u, \"backend\": \"%s\", \"input_bits\": %u, \"gates\": %u, \"levels\": %u, \"sites\": %u, \"ticks\": %u, "
           "\"links\": %u, \"conditional_pulses\": %u, \"fixed_pulses\": %u, \"taps\": %u, \"description_bytes\": %u, \"gate_list_bytes\": %u, "
           "\"proof_cases\": %u, \"build_ns\": %.0f, \"ns_per_case\": {\"answer\": %.2f, \"with_exhaust\": %.2f, \"check\": %.2f, \"c\": %.4f, \"c_twice\": %.4f}}\n",
           w, stride, getenv("ADDER_BACKEND") ? getenv("ADDER_BACKEND") : HOST, N.bits, N.gates, N.levels, N.sites, N.ticks, N.links, conditional,
           N.pulses - conditional, N.outs, 16 + 2 * N.grids + 6 * conditional + 4 * (N.pulses - conditional) + 8 * N.links + 4 * N.outs + (N.sites + 7) / 8,
           5 * N.gates, 4 * FILES, building, answer / SG_LANES, exhaust / SG_LANES, checking / SG_LANES, c_once / SG_LANES, c_twice / SG_LANES);
    return 0;
}
/* The places: every tick and site where some gate's file, alone, has a pulse on any of its four cases, in rising order of tick then site.
 * ACT_AT says which place each of a file's pulses is; OUT_AT which place is each output's tap. From the files and the list, and no run of
 * the whole. */
static unsigned PLACES;
static uint16_t PLACE[MAXPLACE][2], ACT_AT[MAXGATE][4][MAXEXIT], OUT_AT[MAXOUT];
static sg_point STAP[MAXPLACE];
static sg_lanes WANTP[MAXPLACE], want2[MAXOUT];
static sg_plane want_final2[SG_LANES];
typedef struct { uint16_t tick, site, gate; uint8_t q, i; } spot;
static int by_spot(const void *a, const void *b) {
    const spot *x = a, *y = b;
    return x->tick != y->tick ? (int)x->tick - (int)y->tick : (int)x->site - (int)y->site;
}
/* 1 if they do not fit, or an output's tap is not a place. */
static int places_of(const net *n) {
    static spot all[MAXGATE * 4 * MAXEXIT];
    unsigned count = 0;
    for (unsigned k = 0; k < n->gates; k++)
        for (unsigned q = 0; q < 4; q++)
            for (unsigned i = 0; i < n->alone[k]->acts[q]; i++)
                all[count++] = (spot){(uint16_t)(n->at[k] + n->alone[k]->act[q][i].tick), (uint16_t)(n->off[k] + n->alone[k]->act[q][i].site), (uint16_t)k, (uint8_t)q, (uint8_t)i};
    qsort(all, count, sizeof *all, by_spot);
    PLACES = 0;
    for (unsigned j = 0; j < count; j++) {
        if (!j || by_spot(&all[j - 1], &all[j])) {
            if (PLACES == MAXPLACE) return 1;
            PLACE[PLACES][0] = all[j].tick, PLACE[PLACES++][1] = all[j].site;
        }
        ACT_AT[all[j].gate][all[j].q][all[j].i] = (uint16_t)(PLACES - 1);
    }
    for (unsigned i = 0; i < n->outs; i++) {
        unsigned at = 0;
        while (at < PLACES && (PLACE[at][0] != n->out[i][0] || PLACE[at][1] != n->out[i][1])) at++;
        if (at == PLACES) { fprintf(stderr, "output %u is read at tick %u site %u, which is not a place\n", i, n->out[i][0], n->out[i][1]); return 1; }
        OUT_AT[i] = (uint16_t)at;
    }
    return 0;
}
/* Runs the cases v reading only the places, into STAP. 1 if the call is refused. */
static int run_sparse(sg_runtime *rt, const net *n, const sg_program *p, const uint64_t *v, unsigned lanes, seen *o) {
    const unsigned inputs = inputs_of(n, v, lanes);
    for (unsigned i = 0; i < PLACES; i++) STAP[i] = (sg_point){PLACE[i][0], PLACE[i][1], {{0, 0}}};
    if (sg_execute_lanes(rt, p, INITIAL, lanes, IN, inputs, STAP, PLACES, o->final, o->status)) return 1;
    for (unsigned i = 0; i < n->outs; i++) o->answer[i] = STAP[OUT_AT[i]].lanes;
    return 0;
}
/* What a run that read everything has at the places, into STAP. */
static void gather(const net *n) {
    for (unsigned i = 0; i < PLACES; i++) STAP[i].lanes = TAP[(size_t)PLACE[i][0] * n->sites + PLACE[i][1]].lanes;
}
/* What the files say is at the places on the cases v: WANTP, the answers and the final switches. */
static int BREAK;
static void reference_sparse(const net *n, const uint64_t *v, unsigned lanes, sg_lanes *answer, sg_plane *final) {
    static uint8_t value[MAXGATE];
    memset(WANTP, 0, PLACES * sizeof *WANTP);
    for (unsigned i = 0; i < n->outs; i++) answer[i] = (sg_lanes){{0, 0}};
    for (unsigned lane = 0; lane < lanes; lane++) {
        final[lane] = n->start;
        for (unsigned k = 0; k < n->gates; k++) {
            const alone *a = n->alone[k];
            const int s0 = n->g[k].src[0], s1 = n->g[k].src[1];
            unsigned on = (unsigned)(s0 < 0 ? v[lane] >> (-1 - s0) & 1 : value[s0]) | (unsigned)(s1 < 0 ? v[lane] >> (-1 - s1) & 1 : value[s1]) << 1;
            if (BREAK) on = on >> 1 | (on & 1) << 1; /* wrong on purpose */
            value[k] = a->answers >> on & 1;
            for (unsigned i = 0; i < a->acts[on]; i++) WANTP[ACT_AT[k][on][i]].w[lane / 64] |= bit(lane);
            for (unsigned s = 0; s < 8; s++) if (a->flips[on] >> s & 1) final[lane].w[(n->off[k] + s) / 64] ^= bit(n->off[k] + s);
        }
        for (unsigned i = 0; i < n->outs; i++) if (value[n->out_gate[i]]) answer[i].w[lane / 64] |= bit(lane);
    }
}
/* The runs where STAP differs from the reference: the answer, the reading at the places, the final switches; and the runs that failed. */
static void differ_sparse(const net *n, const seen *o, unsigned lanes, const sg_lanes *answer, const sg_plane *final, uint64_t ans[2], uint64_t spa[2],
                          uint64_t fin[2], uint64_t failed[2]) {
    ans[0] = ans[1] = spa[0] = spa[1] = fin[0] = fin[1] = failed[0] = failed[1] = 0;
    for (unsigned i = 0; i < n->outs; i++) for (unsigned q = 0; q < 2; q++) ans[q] |= o->answer[i].w[q] ^ answer[i].w[q];
    for (unsigned i = 0; i < PLACES; i++) for (unsigned q = 0; q < 2; q++) spa[q] |= STAP[i].lanes.w[q] ^ WANTP[i].w[q];
    for (unsigned lane = 0; lane < lanes; lane++) {
        if (o->status[lane]) failed[lane / 64] |= bit(lane);
        if (memcmp(&o->final[lane], &final[lane], sizeof *final)) fin[lane / 64] |= bit(lane);
    }
}
static void draw_cases(uint64_t *v, unsigned bits) {
    for (unsigned lane = 0; lane < SG_LANES; lane++) v[lane] = step() & ((1ull << bits) - 1);
}
/* The places; then over drawn cases: site-ticks with a pulse that are not a place, places no case used, and cases where a sparse run reads
 * what a full run has at the places. */
static int places(sg_runtime *rt, unsigned w, unsigned stride, unsigned batches) {
    static uint8_t is_place[SG_TICKS * SG_SITES], used[MAXPLACE];
    static sg_lanes full[MAXPLACE];
    const char *call;
    sg_error why;
    sg_program *p;
    uint64_t v[SG_LANES];
    unsigned long long cases = 0, outside = 0, agree = 0;
    unsigned unused = 0;
    if (adder(&N, w) || lay(&N, stride) || !(p = make(&N, &call, &why)) || prepare(rt, &N) || places_of(&N)) return 1;
    memset(is_place, 0, sizeof is_place), memset(used, 0, sizeof used);
    for (unsigned i = 0; i < PLACES; i++) is_place[(size_t)PLACE[i][0] * N.sites + PLACE[i][1]] = 1;
    rng_state = 20261224u + w;
    for (unsigned b = 0; b < batches; b++) {
        uint64_t differs[2] = {0, 0};
        draw_cases(v, N.bits);
        if (run_net(rt, &N, p, v, SG_LANES, 1, &O)) return 1;
        for (size_t k = 0; k < (size_t)N.ticks * N.sites; k++) if (!is_place[k]) outside += popcount2(TAP[k].lanes.w);
        gather(&N);
        for (unsigned i = 0; i < PLACES; i++) full[i] = STAP[i].lanes, used[i] |= (full[i].w[0] | full[i].w[1]) != 0;
        if (run_sparse(rt, &N, p, v, SG_LANES, &O)) return 1;
        for (unsigned i = 0; i < PLACES; i++) for (unsigned q = 0; q < 2; q++) differs[q] |= STAP[i].lanes.w[q] ^ full[i].w[q];
        for (unsigned lane = 0; lane < SG_LANES; lane++) differs[lane / 64] |= O.status[lane] ? bit(lane) : 0;
        cases += SG_LANES, agree += SG_LANES - popcount2(differs);
    }
    for (unsigned i = 0; i < PLACES; i++) unused += !used[i];
    sg_program_free(p);
    printf("places width %u stride %u places %u site-ticks %u outputs-at-places %u cases %llu pulses-outside %llu places-unused %u sparse-as-full %llu\n", w, stride,
           PLACES, N.ticks * N.sites, N.outs, cases, outside, unused, agree);
    return 0;
}
/* cases; with the right sum; where the files' own tables give the right sum; with the assembled reading; with the files' final switches; that failed */
static int sound_sparse(sg_runtime *rt, unsigned w, unsigned stride, const char *how) {
    const int every = !strcmp(how, "all");
    const unsigned long long drawn = every ? 0 : strtoull(how, NULL, 10), total = every ? 1ull << (2 * w + 1) : drawn + NAMED;
    unsigned long long t[6] = {0};
    const char *call;
    sg_error why;
    sg_program *p;
    if (adder(&N, w) || lay(&N, stride) || !(p = make(&N, &call, &why)) || prepare(rt, &N) || places_of(&N)) return 1;
    BREAK = getenv("ADDER_BREAK") != NULL;
    rng_state = 20261224u + w;
    for (unsigned long long first = 0; first < total; first += SG_LANES) {
        const unsigned lanes = total - first < SG_LANES ? (unsigned)(total - first) : SG_LANES;
        uint64_t v[SG_LANES], ans[2], spa[2], fin[2], failed[2];
        for (unsigned lane = 0; lane < lanes; lane++)
            v[lane] = every ? first + lane : first + lane < drawn ? step() & ((1ull << (2 * w + 1)) - 1) : named((unsigned)(first + lane - drawn), w);
        if (run_sparse(rt, &N, p, v, lanes, &O)) return 1;
        reference_sparse(&N, v, lanes, want2, want_final2);
        differ_sparse(&N, &O, lanes, want2, want_final2, ans, spa, fin, failed);
        for (unsigned lane = 0; lane < lanes; lane++) {
            uint64_t got = 0, said = 0;
            for (unsigned i = 0; i < N.outs; i++) got |= (O.answer[i].w[lane / 64] >> lane % 64 & 1) << i, said |= (want2[i].w[lane / 64] >> lane % 64 & 1) << i;
            t[1] += got == sum_of(v[lane], w), t[2] += said == sum_of(v[lane], w);
        }
        t[0] += lanes, t[3] += lanes - popcount2(spa), t[4] += lanes - popcount2(fin), t[5] += popcount2(failed);
    }
    sg_program_free(p);
    printf("sparse width %u stride %u %s%s places %u cases %llu sum %llu files-sum %llu reading %llu switches %llu failed %llu\n", w, stride, every ? "every" : "drawn",
           BREAK ? " broken-reference" : "", PLACES, t[0], t[1], t[2], t[3], t[4], t[5]);
    return 0;
}
static unsigned check_full(const uint64_t *v) {
    reference(&N, v, SG_LANES, want, want_final);
    return compare_all(&N, &O);
}
static unsigned check_sparse(const uint64_t *v) {
    uint64_t ans[2], spa[2], fin[2], failed[2];
    reference_sparse(&N, v, SG_LANES, want2, want_final2);
    differ_sparse(&N, &O, SG_LANES, want2, want_final2, ans, spa, fin, failed);
    return popcount2(ans) + popcount2(spa) + popcount2(fin);
}
static int time_sparse(sg_runtime *rt, unsigned w, unsigned stride, unsigned loops) {
    const char *call;
    sg_error why;
    sg_program *p;
    uint64_t v[SG_LANES];
    double answer, sparse, sparse_check, exhaust, checking;
    volatile uint64_t sink = 0;
    if (adder(&N, w) || lay(&N, stride) || !(p = make(&N, &call, &why)) || prepare(rt, &N) || places_of(&N)) return 1;
    rng_state = 20261224u + w;
    draw_cases(v, N.bits);
    TIME(answer, loops, sink += (unsigned)run_net(rt, &N, p, v, SG_LANES, 0, &O));
    TIME(sparse, loops, sink += (unsigned)run_sparse(rt, &N, p, v, SG_LANES, &O));
    TIME(sparse_check, loops, sink += check_sparse(v));
    if (check_sparse(v)) return 1;
    TIME(exhaust, loops, sink += (unsigned)run_net(rt, &N, p, v, SG_LANES, 1, &O));
    TIME(checking, loops, sink += check_full(v));
    if (check_full(v)) return 1;
    sg_program_free(p);
    printf("{\"width\": %u, \"stride\": %u, \"backend\": \"%s\", \"sites\": %u, \"ticks\": %u, \"places\": %u, \"site_ticks\": %u, \"sparse_tap_bytes\": %zu, "
           "\"exhaust_tap_bytes\": %zu, \"ns_per_case\": {\"answer\": %.2f, \"sparse\": %.2f, \"sparse_check\": %.2f, \"with_exhaust\": %.2f, \"check\": %.2f}}\n",
           w, stride, getenv("ADDER_BACKEND") ? getenv("ADDER_BACKEND") : HOST, N.sites, N.ticks, PLACES, N.ticks * N.sites, PLACES * sizeof(sg_point),
           (size_t)N.ticks * N.sites * sizeof(sg_point), answer / SG_LANES, sparse / SG_LANES, sparse_check / SG_LANES, exhaust / SG_LANES, checking / SG_LANES);
    return 0;
}
typedef struct { uint8_t kind, link; uint32_t index; uint16_t a, b, c, d; } change;
/* 0 if the change can be made in X, a copy of N. */
static int apply(const change *g) {
    memcpy(X.pulse, N.pulse, N.pulses * sizeof *N.pulse), memcpy(X.link, N.link, N.links * sizeof *N.link);
    X.pulses = N.pulses, X.links = N.links;
    switch (g->kind) {
    case DELETE:
        if (g->link) memmove(X.link[g->index], X.link[g->index + 1], (--X.links - g->index) * sizeof *X.link);
        else memmove(&X.pulse[g->index], &X.pulse[g->index + 1], (--X.pulses - g->index) * sizeof *X.pulse);
        break;
    case MOVE_PULSE: X.pulse[g->index].tick = g->a, X.pulse[g->index].site = g->b; break;
    case MOVE_SOURCE: X.link[g->index][0] = g->a, X.link[g->index][1] = g->b; break;
    case MOVE_DELIVERY: X.link[g->index][2] = g->a, X.link[g->index][3] = g->b; break;
    case ADD_PULSE: X.pulse[X.pulses++] = (pulse){g->a, g->b, FIXED}; break;
    default: X.link[X.links][0] = g->a, X.link[X.links][1] = g->b, X.link[X.links][2] = g->c, X.link[X.links++][3] = g->d;
    }
    qsort(X.pulse, X.pulses, sizeof *X.pulse, by_place);
    return 0;
}
/* For each kind: tried; refused; that run; with a wrong sum on some case; with a wrong sum on a case whose exhaust is untouched, and such
 * cases; with a wrong switch, the sum right and the exhaust untouched, and such cases; with the exhaust differing on some case; with a
 * failed run; with nothing differing on any case. */
static unsigned long long tally[KINDS][24];
static void judge(sg_runtime *rt, const change *g, const uint64_t *v, unsigned lanes, unsigned w, unsigned stride) {
    unsigned long long *t = tally[g->kind];
    uint64_t ans[2], exh[2], fin[2], failed[2], ok[2], quiet[2], still[2];
    const char *call;
    sg_error why;
    sg_program *p;
    t[0]++;
    apply(g);
    if (!(p = make(&X, &call, &why))) { t[1]++; return; }
    const int bad = run_net(rt, &X, p, v, lanes, 1, &O);
    sg_program_free(p);
    if (bad) { t[1]++; return; }
    differ(&X, &O, lanes, want, want_final, ans, exh, fin, failed);
    for (unsigned q = 0; q < 2; q++) ok[q] = ~failed[q], quiet[q] = ok[q] & ans[q] & ~exh[q], still[q] = ok[q] & fin[q] & ~ans[q] & ~exh[q], ans[q] &= ok[q];
    t[2]++, t[3] += (ans[0] | ans[1]) != 0, t[4] += (quiet[0] | quiet[1]) != 0, t[5] += popcount2(quiet), t[6] += (still[0] | still[1]) != 0, t[7] += popcount2(still);
    t[8] += ((exh[0] & ok[0]) | (exh[1] & ok[1])) != 0, t[9] += (failed[0] | failed[1]) != 0;
    t[10] += !(ans[0] | ans[1] | exh[0] | exh[1] | fin[0] | fin[1] | failed[0] | failed[1]);
    if (quiet[0] | quiet[1])
        printf("passes width %u stride %u %s %s %u %u %u %u %u cases %u\n", w, stride, kind_name[g->kind], g->link ? "link" : "pulse", g->index, g->a, g->b, g->c,
               g->d, popcount2(quiet));
}
/* As judge, from one run that reads everything, with the same eleven counts; then by the places alone: with a wrong sum on a case whose
 * reading is untouched, and such cases; with a wrong switch, the sum right and the reading untouched, and such cases; with the reading
 * differing on some case. Then the changes with no failed run whose exhaust differs on some case and whose reading differs on none: all of
 * them; those with a wrong sum or switch on some case; those with a wrong sum; those with sum and switches right on every case. Then two
 * counts added after the run. */
static void judge2(sg_runtime *rt, const change *g, const uint64_t *v, unsigned lanes, unsigned w, unsigned stride) {
    unsigned long long *t = tally[g->kind];
    uint64_t ans[2], exh[2], fin[2], failed[2], ok[2], quiet[2], still[2], a2[2], spa[2], f2[2], x2[2], quiet_s[2], still_s[2];
    const char *call;
    sg_error why;
    sg_program *p;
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
        ok[q] = ~failed[q], quiet[q] = ok[q] & ans[q] & ~exh[q], still[q] = ok[q] & fin[q] & ~ans[q] & ~exh[q];
        quiet_s[q] = ok[q] & ans[q] & ~spa[q], still_s[q] = ok[q] & fin[q] & ~ans[q] & ~spa[q], ans[q] &= ok[q];
    }
    t[2]++, t[3] += (ans[0] | ans[1]) != 0, t[4] += (quiet[0] | quiet[1]) != 0, t[5] += popcount2(quiet), t[6] += (still[0] | still[1]) != 0, t[7] += popcount2(still);
    t[8] += ((exh[0] & ok[0]) | (exh[1] & ok[1])) != 0, t[9] += (failed[0] | failed[1]) != 0;
    t[10] += !(ans[0] | ans[1] | exh[0] | exh[1] | fin[0] | fin[1] | failed[0] | failed[1]);
    t[11] += (quiet_s[0] | quiet_s[1]) != 0, t[12] += popcount2(quiet_s), t[13] += (still_s[0] | still_s[1]) != 0, t[14] += popcount2(still_s);
    t[15] += ((spa[0] & ok[0]) | (spa[1] & ok[1])) != 0;
    const int missed = !(failed[0] | failed[1]) && (exh[0] | exh[1]) && !(spa[0] | spa[1]), wrong = (ans[0] | ans[1] | fin[0] | fin[1]) != 0;
    t[16] += missed, t[17] += missed && wrong, t[18] += missed && (ans[0] | ans[1]), t[19] += missed && !wrong;
    /* added after the run: the cases where only the whole exhaust differs, with the sum, the switches and the reading at the places all as
     * the reference; the changes with such a case, and such cases */
    const uint64_t only[2] = {ok[0] & exh[0] & ~ans[0] & ~fin[0] & ~spa[0], ok[1] & exh[1] & ~ans[1] & ~fin[1] & ~spa[1]};
    t[20] += (only[0] | only[1]) != 0, t[21] += popcount2(only);
    if (a2[0] != (ans[0] | (a2[0] & failed[0])) || a2[1] != (ans[1] | (a2[1] & failed[1])) || f2[0] != fin[0] || f2[1] != fin[1] || x2[0] != failed[0] || x2[1] != failed[1])
        printf("disagree width %u stride %u %s %u\n", w, stride, kind_name[g->kind], g->index); /* the two references must say the same of sum and switches */
    if (quiet_s[0] | quiet_s[1])
        printf("passes-sparse width %u stride %u %s %s %u %u %u %u %u cases %u\n", w, stride, kind_name[g->kind], g->link ? "link" : "pulse", g->index, g->a, g->b,
               g->c, g->d, popcount2(quiet_s));
}
/* A sweep is a whole to build, a reference for the cases, a judge of each change, and how its counts are printed. */
typedef struct {
    int (*build)(sg_runtime *, unsigned, unsigned);
    void (*refer)(const uint64_t *, unsigned);
    void (*judge)(sg_runtime *, const change *, const uint64_t *, unsigned, unsigned, unsigned);
    const char *label;
    unsigned counts;
} sweeper;
static int build_gates(sg_runtime *rt, unsigned w, unsigned stride) { return adder(&N, w) || lay(&N, stride) || prepare(rt, &N); }
static int build_gates_places(sg_runtime *rt, unsigned w, unsigned stride) { return build_gates(rt, w, stride) || places_of(&N); }
static void refer_whole(const uint64_t *v, unsigned lanes) { reference(&N, v, lanes, want, want_final); }
static void refer_both(const uint64_t *v, unsigned lanes) {
    reference(&N, v, lanes, want, want_final);
    reference_sparse(&N, v, lanes, want2, want_final2);
}
static const sweeper FAULTS = {build_gates, refer_whole, judge, "total", 11}, PAIRED = {build_gates_places, refer_both, judge2, "paired", 22};
/* how: "all", every change on every case; a number, that many drawn changes on 128 drawn cases each; "changes", every change on 128 drawn cases. */
static int sweep(sg_runtime *rt, unsigned w, unsigned stride, const char *how, unsigned shard, unsigned shards, const sweeper *by) {
    const int changes = !strcmp(how, "changes"), every = !strcmp(how, "all") || changes;
    const unsigned long long drawn = every ? 0 : strtoull(how, NULL, 10);
    uint64_t v[SG_LANES];
    if (by->build(rt, w, stride) || !shards || (every && !changes && N.bits > 7) || (!every && !N.links)) return 1;
    X = N;
    const unsigned T = N.ticks, S = N.sites, lanes = every && !changes ? 1u << N.bits : SG_LANES;
    if (every) {
        unsigned long long i = 0;
        rng_state = 20261224u + 1000u * w + 100000u * stride;
        for (unsigned lane = 0; lane < lanes; lane++) v[lane] = changes ? step() & ((1ull << N.bits) - 1) : lane;
        by->refer(v, lanes);
#define EACH(...) do { if (i++ % shards == shard) { const change g = {__VA_ARGS__}; by->judge(rt, &g, v, lanes, w, stride); } } while (0)
        for (unsigned k = 0; k < N.pulses; k++) {
            EACH(DELETE, 0, k, 0, 0, 0, 0);
            for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++) if (t != N.pulse[k].tick || s != N.pulse[k].site) EACH(MOVE_PULSE, 0, k, (uint16_t)t, (uint16_t)s, 0, 0);
        }
        for (unsigned k = 0; k < N.links; k++) {
            EACH(DELETE, 1, k, 0, 0, 0, 0);
            for (unsigned end = 0; end < 2; end++)
                for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++)
                    if (t != N.link[k][2 * end] || s != N.link[k][2 * end + 1]) EACH((uint8_t)(end ? MOVE_DELIVERY : MOVE_SOURCE), 1, k, (uint16_t)t, (uint16_t)s, 0, 0);
        }
        for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++) EACH(ADD_PULSE, 0, 0, (uint16_t)t, (uint16_t)s, 0, 0);
        for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++)
            for (unsigned t2 = 0; t2 < T; t2++) for (unsigned s2 = 0; s2 < S; s2++) EACH(ADD_LINK, 1, 0, (uint16_t)t, (uint16_t)s, (uint16_t)t2, (uint16_t)s2);
#undef EACH
    } else {
        rng_state = 20261224u + 1000u * w + 100000u * stride + shard;
        for (unsigned long long i = shard; i < drawn; i += shards) {
            change g = {(uint8_t)(step() % KINDS), 0, 0, (uint16_t)(step() % T), (uint16_t)(step() % S), (uint16_t)(step() % T), (uint16_t)(step() % S)};
            if (g.kind == DELETE) g.index = (uint32_t)(step() % (N.pulses + N.links)), g.link = g.index >= N.pulses, g.index -= g.link ? N.pulses : 0;
            else if (g.kind == MOVE_PULSE) g.index = (uint32_t)(step() % N.pulses);
            else if (g.kind == MOVE_SOURCE || g.kind == MOVE_DELIVERY) g.index = (uint32_t)(step() % N.links), g.link = 1;
            else g.link = g.kind == ADD_LINK;
            for (unsigned lane = 0; lane < lanes; lane++) v[lane] = step() & ((1ull << N.bits) - 1);
            by->refer(v, lanes);
            by->judge(rt, &g, v, lanes, w, stride);
        }
    }
    for (unsigned kind = 0; kind < KINDS; kind++) {
        printf("%s width %u stride %u %s %s", by->label, w, stride, changes ? "changes" : every ? "every" : "drawn", kind_name[kind]);
        for (unsigned q = 0; q < by->counts; q++) printf(" %llu", tally[kind][q]);
        printf("\n");
    }
    return 0;
}
static int dump(sg_runtime *rt, unsigned w, unsigned stride, const char *how, int sparse) {
    const int every = !strcmp(how, "all");
    const unsigned long long total = every ? 1ull << (2 * w + 1) : strtoull(how, NULL, 10);
    const char *call;
    sg_error why;
    sg_program *p;
    if (adder(&N, w) || lay(&N, stride) || !(p = make(&N, &call, &why)) || (sparse && (prepare(rt, &N) || places_of(&N)))) return 1;
    printf("whole %u %u %u %u\n", w, stride, N.ticks, N.sites);
    for (unsigned i = 0; sparse && i < PLACES; i++) printf("place %u %u\n", PLACE[i][0], PLACE[i][1]);
    for (unsigned i = 0; i < N.grids; i++) printf("grid %u %u\n", N.grid[i][0], N.grid[i][1]);
    for (unsigned i = 0; i < N.pulses; i++) printf("pulse %u %u %u\n", N.pulse[i].tick, N.pulse[i].site, N.pulse[i].bit);
    for (unsigned i = 0; i < N.links; i++) printf("link %u %u %u %u\n", N.link[i][0], N.link[i][1], N.link[i][2], N.link[i][3]);
    for (unsigned i = 0; i < N.outs; i++) printf("out %u %u\n", N.out[i][0], N.out[i][1]);
    printf("start");
    for (int k = SG_WORDS - 1; k >= 0; k--) printf("%s%016llx", k == SG_WORDS - 1 ? " " : "", (unsigned long long)N.start.w[k]);
    printf("\n");
    rng_state = 20261224u + w;
    for (unsigned long long first = 0; first < total; first += SG_LANES) {
        const unsigned lanes = total - first < SG_LANES ? (unsigned)(total - first) : SG_LANES;
        uint64_t v[SG_LANES];
        for (unsigned lane = 0; lane < lanes; lane++) v[lane] = every ? first + lane : step() & ((1ull << N.bits) - 1);
        if (sparse ? run_sparse(rt, &N, p, v, lanes, &O) : run_net(rt, &N, p, v, lanes, 1, &O)) return 1;
        for (unsigned lane = 0; lane < lanes; lane++) {
            uint64_t got = 0;
            unsigned any = 0;
            for (unsigned i = 0; i < N.outs; i++) got |= (O.answer[i].w[lane / 64] >> lane % 64 & 1) << i;
            printf("case %llu %llu ", (unsigned long long)v[lane], (unsigned long long)got);
            for (int k = SG_WORDS - 1; k >= 0; k--) printf("%016llx", (unsigned long long)O.final[lane].w[k]);
            printf(" ");
            for (unsigned i = 0; sparse && i < PLACES; i++)
                if (STAP[i].lanes.w[lane / 64] >> lane % 64 & 1) printf("%s%u.%u", any++ ? "," : "", PLACE[i][0], PLACE[i][1]);
            for (unsigned t = 0; !sparse && t < N.ticks; t++)
                for (unsigned s = 0; s < N.sites; s++)
                    for (unsigned d = 0; d < 2; d++)
                        if (SEEN[(size_t)t * N.sites + s][2 * d + lane / 64] >> lane % 64 & 1) printf("%s%u.%u.%u", any++ ? "," : "", t, s, d);
            printf("%s\n", any ? "" : "-");
        }
    }
    sg_program_free(p);
    return 0;
}

/* The whole as bytes, little-endian: "SGA1", then ticks, sites, grids, conditional pulses, fixed pulses, links, outputs and input bits as
 * 16-bit counts; a width and a height for each grid; tick, site and input bit for each conditional pulse; tick and site for each fixed
 * one; four numbers a link; tick and site for each output, lowest bit of the sum first; a bit a site for the starting switches. */
static void w16(uint8_t **b, unsigned x) { *(*b)++ = (uint8_t)x, *(*b)++ = (uint8_t)(x >> 8); }
static size_t describe(const net *n, uint8_t *out) {
    uint8_t *b = out;
    unsigned conditional = 0;
    for (unsigned i = 0; i < n->pulses; i++) conditional += n->pulse[i].bit != FIXED;
    memcpy(b, "SGA1", 4), b += 4;
    w16(&b, n->ticks), w16(&b, n->sites), w16(&b, n->grids), w16(&b, conditional), w16(&b, n->pulses - conditional), w16(&b, n->links), w16(&b, n->outs), w16(&b, n->bits);
    for (unsigned i = 0; i < n->grids; i++) *b++ = n->grid[i][0], *b++ = n->grid[i][1];
    for (unsigned i = 0; i < n->pulses; i++) if (n->pulse[i].bit != FIXED) w16(&b, n->pulse[i].tick), w16(&b, n->pulse[i].site), w16(&b, n->pulse[i].bit);
    for (unsigned i = 0; i < n->pulses; i++) if (n->pulse[i].bit == FIXED) w16(&b, n->pulse[i].tick), w16(&b, n->pulse[i].site);
    for (unsigned i = 0; i < n->links; i++) for (unsigned q = 0; q < 4; q++) w16(&b, n->link[i][q]);
    for (unsigned i = 0; i < n->outs; i++) w16(&b, n->out[i][0]), w16(&b, n->out[i][1]);
    for (unsigned i = 0; i < (n->sites + 7) / 8; i++) *b++ = (uint8_t)(n->start.w[i / 8] >> 8 * (i % 8));
    return (size_t)(b - out);
}
/* The list of gates as bytes: "SGG1", then gates, outputs, input bits and stride; a file and two sources for each gate; a gate for each output. */
static size_t enlist(const net *n, unsigned stride, uint8_t *out) {
    uint8_t *b = out;
    memcpy(b, "SGG1", 4), b += 4;
    w16(&b, n->gates), w16(&b, n->outs), w16(&b, n->bits), w16(&b, stride);
    for (unsigned k = 0; k < n->gates; k++) *b++ = n->g[k].file, w16(&b, (uint16_t)n->g[k].src[0]), w16(&b, (uint16_t)n->g[k].src[1]);
    for (unsigned i = 0; i < n->outs; i++) w16(&b, n->out_gate[i]);
    return (size_t)(b - out);
}
static unsigned r16(const uint8_t *b) { return (unsigned)b[0] | (unsigned)b[1] << 8; }
/* A net from the bytes of a list alone. 1 if they are not a list. */
static int unlist(net *n, const uint8_t *b, size_t len, unsigned *stride) {
    memset(n, 0, sizeof *n);
    if (len < 12 || memcmp(b, "SGG1", 4)) return 1;
    const unsigned gates = r16(b + 4), outs = r16(b + 6);
    if (gates > MAXGATE || outs > MAXOUT || len != 12 + 5u * gates + 2u * outs) return 1;
    n->bits = r16(b + 8), *stride = r16(b + 10);
    for (unsigned k = 0; k < gates; k++) {
        const uint8_t *x = b + 12 + 5 * k;
        const int s0 = (int16_t)r16(x + 1), s1 = (int16_t)r16(x + 3);
        if (x[0] >= FILES || s0 >= (int)k || s1 >= (int)k) return 1;
        add_gate(n, x[0], s0, s1);
    }
    for (unsigned i = 0; i < outs; i++) if ((n->out_gate[n->outs++] = (uint16_t)r16(b + 12 + 5 * gates + 2 * i)) >= gates) return 1;
    return 0;
}
enum { MAXBYTES = 1 << 17 };
static uint8_t DESC[MAXBYTES], AGAIN[MAXBYTES], LIST[MAXBYTES];
static int put_file(const char *path, const uint8_t *b, size_t n) {
    FILE *f = fopen(path, "wb");
    return !f || fwrite(b, 1, n, f) != n || fclose(f);
}
static int save_whole(unsigned w, unsigned stride, const char *out, const char *list) {
    if (adder(&N, w) || lay(&N, stride)) return 1;
    return put_file(out, DESC, describe(&N, DESC)) || put_file(list, LIST, enlist(&N, stride, LIST));
}
/* The pages of a span that are in memory. */
static size_t resident(const void *p, size_t size) {
    static char vec[4096];
    const uintptr_t page = (uintptr_t)sysconf(_SC_PAGESIZE), lo = (uintptr_t)p & ~(page - 1), hi = ((uintptr_t)p + size + page - 1) & ~(page - 1);
    size_t in = 0;
    if ((hi - lo) / page > sizeof vec || mincore((void *)lo, hi - lo, vec)) return (size_t)-1;
    for (size_t i = 0; i < (hi - lo) / page; i++) in += vec[i] & 1;
    return in;
}
static size_t nonzero(const void *p, size_t size) {
    size_t k = 0;
    for (size_t i = 0; i < size; i++) k += ((const uint8_t *)p)[i] != 0;
    return k;
}
/* A run on a stack painted beforehand: the bytes of stack it wrote to. */
typedef struct { sg_runtime *rt; const sg_program *p; const uint64_t *v; int all, nothing, bad; } job;
static void *on_stack(void *x) {
    job *j = x;
    if (!j->nothing) j->bad = run_net(j->rt, &N, j->p, j->v, SG_LANES, j->all, &O);
    return NULL;
}
static size_t high_water(job *j) {
    enum { STACK = 8 << 20, PAINT = 0xA5 };
    uint8_t *s = mmap(NULL, STACK, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    pthread_attr_t a;
    pthread_t t;
    size_t k = 0;
    if (s == MAP_FAILED) return (size_t)-1;
    memset(s, PAINT, STACK);
    if (pthread_attr_init(&a) || pthread_attr_setstack(&a, s, STACK) || pthread_create(&t, &a, on_stack, j) || pthread_join(t, NULL)) return (size_t)-1;
    pthread_attr_destroy(&a);
    while (k < STACK && s[k] == PAINT) k++;
    munmap(s, STACK);
    return STACK - k;
}
static int footprint(sg_runtime *rt, unsigned w, unsigned stride, unsigned batches) {
    const char *call;
    sg_error why;
    sg_program *p;
    uint64_t v[SG_LANES];
    unsigned other = 0, conditional = 0;
    if (adder(&N, w) || lay(&N, stride)) return 1;
    const size_t desc = describe(&N, DESC), list = enlist(&N, stride, LIST);
    /* the list alone gives the same bytes back */
    const int rebuilt = !unlist(&X, LIST, list, &other) && other == stride && !lay(&X, other) && describe(&X, AGAIN) == desc && !memcmp(DESC, AGAIN, desc);
    if (!(p = make(&N, &call, &why)) || prepare(rt, &N)) return 1;
    for (unsigned i = 0; i < N.pulses; i++) conditional += N.pulse[i].bit != FIXED;
    const size_t page = (size_t)sysconf(_SC_PAGESIZE), unit = 65536;
    const size_t program_live = offsetof(sg_program, rect) + N.grids * sizeof(sg_rect) + N.sites * sizeof p->neighbor[0] + sizeof p->east + sizeof p->north + sizeof p->ports
                                + sizeof p->records + 3u * N.ticks * sizeof(sg_plane) + 2u * N.ticks * sizeof(uint16_t) + (N.links + 1u) * sizeof(sg_link);
    const size_t program_nonzero = nonzero(p, sizeof *p), program_pages = resident(p, sizeof *p);
    const size_t runtime_before = resident(rt, sizeof *rt);
    rng_state = 20261224u + w;
    for (unsigned lane = 0; lane < SG_LANES; lane++) v[lane] = step() & ((1ull << N.bits) - 1);
    job idle = {rt, p, v, 0, 1, 0}, ans = {rt, p, v, 0, 0, 0}, exh = {rt, p, v, 1, 0, 0};
    const size_t stack_idle = high_water(&idle), stack_answer = high_water(&ans), stack_exhaust = high_water(&exh);
    if (ans.bad || exh.bad) return 1;
    const size_t runtime_after = resident(rt, sizeof *rt), runtime_nonzero = nonzero(rt, sizeof *rt);
    /* what a case does: the site-ticks with a pulse, the exits, the most sites with a pulse on one tick, and the places some case used */
    static uint8_t ever[SG_TICKS * SG_SITES];
    static unsigned active[SG_LANES], exits[SG_LANES], peak[SG_LANES], now[SG_LANES];
    unsigned long long cases = 0, sum_active = 0, sum_exits = 0, sum_peak = 0, right = 0;
    unsigned min_active = ~0u, max_active = 0, min_exits = ~0u, max_exits = 0, max_peak = 0, used = 0;
    memset(ever, 0, sizeof ever);
    for (unsigned b = 0; b < batches; b++) {
        for (unsigned lane = 0; lane < SG_LANES; lane++) v[lane] = step() & ((1ull << N.bits) - 1);
        if (run_net(rt, &N, p, v, SG_LANES, 1, &O)) return 1;
        memset(active, 0, sizeof active), memset(exits, 0, sizeof exits), memset(peak, 0, sizeof peak);
        for (unsigned t = 0; t < N.ticks; t++) {
            memset(now, 0, sizeof now);
            for (unsigned s = 0; s < N.sites; s++) {
                const size_t k = (size_t)t * N.sites + s;
                for (unsigned q = 0; q < 2; q++) {
                    for (uint64_t u = TAP[k].lanes.w[q]; u; u &= u - 1) now[64 * q + (unsigned)__builtin_ctzll(u)]++, ever[k] = 1;
                    for (uint64_t u = SEEN[k][q] | SEEN[k][2 + q]; u; u &= u - 1) exits[64 * q + (unsigned)__builtin_ctzll(u)]++;
                }
            }
            for (unsigned lane = 0; lane < SG_LANES; lane++) active[lane] += now[lane], peak[lane] = now[lane] > peak[lane] ? now[lane] : peak[lane];
        }
        for (unsigned lane = 0; lane < SG_LANES; lane++) {
            uint64_t got = 0;
            for (unsigned i = 0; i < N.outs; i++) got |= (O.answer[i].w[lane / 64] >> lane % 64 & 1) << i;
            right += !O.status[lane] && got == sum_of(v[lane], w);
            cases++, sum_active += active[lane], sum_exits += exits[lane], sum_peak += peak[lane];
            if (active[lane] < min_active) min_active = active[lane];
            if (active[lane] > max_active) max_active = active[lane];
            if (exits[lane] < min_exits) min_exits = exits[lane];
            if (exits[lane] > max_exits) max_exits = exits[lane];
            if (peak[lane] > max_peak) max_peak = peak[lane];
        }
    }
    for (size_t k = 0; k < (size_t)N.ticks * N.sites; k++) used += ever[k];
    sg_program_free(p);
    printf("{\"width\": %u, \"stride\": %u, \"backend\": \"%s\", \"gates\": %u, \"sites\": %u, \"ticks\": %u, \"links\": %u, \"conditional_pulses\": %u, "
           "\"fixed_pulses\": %u, \"outputs\": %u, \"description_bytes\": %zu, \"gate_list_bytes\": %zu, \"list_rebuilds_description\": %s, "
           "\"switch_bits\": %u, \"page_bytes\": %zu, \"program_struct_bytes\": %zu, \"program_mapped_bytes\": %zu, \"program_read_bytes\": %zu, "
           "\"program_nonzero_bytes\": %zu, \"program_resident_pages\": %zu, \"runtime_struct_bytes\": %zu, \"runtime_mapped_bytes\": %zu, "
           "\"runtime_resident_pages_before\": %zu, \"runtime_resident_pages_after\": %zu, \"runtime_nonzero_bytes\": %zu, "
           "\"stack_idle_bytes\": %zu, \"stack_answer_bytes\": %zu, \"stack_exhaust_bytes\": %zu, \"point_bytes\": %zu, \"input_bytes\": %zu, "
           "\"answer_tap_bytes\": %zu, \"exhaust_tap_bytes\": %zu, \"start_bytes\": %zu, \"final_bytes\": %zu, \"status_bytes\": %zu, "
           "\"checker_table_bytes\": %zu, \"site_ticks\": %u, \"cases\": %llu, \"right\": %llu, \"active_site_ticks\": {\"mean\": %.3f, \"min\": %u, "
           "\"max\": %u}, \"exits\": {\"mean\": %.3f, \"min\": %u, \"max\": %u}, \"peak_sites_one_tick\": {\"mean\": %.3f, \"max\": %u}, "
           "\"site_ticks_used_by_some_case\": %u}\n",
           w, stride, getenv("ADDER_BACKEND") ? getenv("ADDER_BACKEND") : HOST, N.gates, N.sites, N.ticks, N.links, conditional, N.pulses - conditional, N.outs,
           desc, list, rebuilt ? "true" : "false", N.sites, page, sizeof *p, (sizeof *p + unit - 1) / unit * unit + unit, program_live, program_nonzero,
           program_pages, sizeof *rt, (sizeof *rt + unit - 1) / unit * unit + unit, runtime_before, runtime_after, runtime_nonzero, stack_idle, stack_answer,
           stack_exhaust, sizeof(sg_point), conditional * sizeof(sg_point), N.outs * sizeof(sg_point), (size_t)N.ticks * N.sites * sizeof(sg_point),
           SG_LANES * sizeof(sg_plane), SG_LANES * sizeof(sg_plane), SG_LANES * sizeof(sg_error), (size_t)N.ticks * N.sites * sizeof *SEEN, N.ticks * N.sites,
           cases, right, cases ? (double)sum_active / (double)cases : 0, min_active, max_active, cases ? (double)sum_exits / (double)cases : 0, min_exits,
           max_exits, cases ? (double)sum_peak / (double)cases : 0, max_peak, used);
    return 0;
}

#ifndef ADDER_NO_MAIN
int main(int argc, char **argv) {
    static uint8_t buf[MAXFILE];
    size_t sect[SECTIONS + 1];
    char path[512];
    if (argc < 4) { fprintf(stderr, "usage: adder DIR limit STRIDE | sound W STRIDE all|N | time W STRIDE LOOPS |\n             faults W STRIDE all|N SHARD SHARDS | dump W STRIDE all|N |\n             save W STRIDE OUT LIST | footprint W STRIDE BATCHES | places W STRIDE BATCHES | sparse W STRIDE all|N |\n             paired W STRIDE all|N SHARD SHARDS | time-sparse W STRIDE LOOPS | dump-places W STRIDE all|N\n"); return 2; }
    sg_runtime *rt = open_backend(getenv("ADDER_BACKEND") ? getenv("ADDER_BACKEND") : HOST);
    for (unsigned f = 0; f < FILES; f++) {
        snprintf(path, sizeof path, "%s/%s.cell", argv[1], file_name[f]);
        const size_t n = load(path, buf);
        if (verify(rt, buf, n) || !parse(buf, n - TAIL, &GATE[f], sect) || GATE[f].taps != 1 || GATE[f].starts != 1 || GATE[f].bits != 2 || GATE[f].sites > 8) return 1;
        for (unsigned i = 0; i < GATE[f].conds; i++) if (GATE[f].when[i].value != 1) return 1;
    }
    int r = 2;
    if (!strcmp(argv[2], "limit") && argc == 4) r = limit((unsigned)atoi(argv[3]));
    else if (!strcmp(argv[2], "sound") && argc == 6) r = sound(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5]);
    else if (!strcmp(argv[2], "time") && argc == 6) r = time_it(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]));
    else if (!strcmp(argv[2], "faults") && argc == 8) r = sweep(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5], (unsigned)atoi(argv[6]), (unsigned)atoi(argv[7]), &FAULTS);
    else if (!strcmp(argv[2], "paired") && argc == 8) r = sweep(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5], (unsigned)atoi(argv[6]), (unsigned)atoi(argv[7]), &PAIRED);
    else if (!strcmp(argv[2], "places") && argc == 6) r = places(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]));
    else if (!strcmp(argv[2], "sparse") && argc == 6) r = sound_sparse(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5]);
    else if (!strcmp(argv[2], "time-sparse") && argc == 6) r = time_sparse(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]));
    else if (!strcmp(argv[2], "dump-places") && argc == 6) r = dump(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5], 1);
    else if (!strcmp(argv[2], "dump") && argc == 6) r = dump(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5], 0);
    else if (!strcmp(argv[2], "save") && argc == 7) r = save_whole((unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5], argv[6]);
    else if (!strcmp(argv[2], "footprint") && argc == 6) r = footprint(rt, (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]));
    sg_close(rt);
    return r;
}
#endif
