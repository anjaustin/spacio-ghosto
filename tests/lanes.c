#include "check.h"

/* sg_execute_lanes against sg_execute: every run of every batch, on another
 * runtime, from a copy of the program that drives that run's inputs through
 * sg_drive. Status, final switches and every tap must agree, on the scalar
 * backend and on the host's. */

static uint64_t seed = UINT64_C(0x9e3779b97f4a7c15);
static uint64_t next64(void) {
    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
    return seed;
}
static unsigned below(unsigned n) { return (unsigned)(next64() % n); }

enum { POINTS = 12 };
static sg_runtime *one, *scalar, *host;
static sg_program *copy;
static sg_step trace[SG_TICKS];
static unsigned long long runs, by_status[SG_PENDING+1];

static unsigned lane_bit(const sg_lanes *x, unsigned lane) {
    return (unsigned)(x->w[lane / 64] >> lane % 64) & 1;
}

/* What one run alone gives. */
static void alone(const sg_program *p, const sg_plane *initial, unsigned lane,
                  const sg_point *in, size_t nin, const sg_point *taps, size_t ntaps,
                  sg_error *status, sg_plane *final, unsigned *seen) {
    memcpy(copy, p, sizeof *copy);
    for (size_t i = 0; i < nin; ++i)
        if (lane_bit(&in[i].lanes, lane)) OK(sg_drive(copy, in[i].tick, in[i].site));
    *status = sg_execute(one, copy, initial, trace, SG_TICKS, NULL);
    *final = *status ? (sg_plane){{0}} : trace[p->ticks-1].bits;
    for (size_t i = 0; i < ntaps; ++i)
        seen[i] = !*status && has(&trace[taps[i].tick].active, taps[i].site);
}

static void compare(const sg_program *p, const sg_plane *initial, unsigned lanes,
                    const sg_point *in, size_t nin, const sg_point *taps, size_t ntaps) {
    sg_error want[SG_LANES], got[SG_LANES];
    sg_plane want_final[SG_LANES], got_final[SG_LANES+1];
    sg_point want_taps[POINTS], got_taps[POINTS];
    memcpy(want_taps, taps, ntaps * sizeof *taps);
    for (size_t i = 0; i < ntaps; ++i) want_taps[i].lanes = (sg_lanes){{0}};
    for (unsigned lane = 0; lane < lanes; ++lane) {
        unsigned seen[POINTS];
        alone(p, initial+lane, lane, in, nin, taps, ntaps, want+lane, want_final+lane, seen);
        for (size_t i = 0; i < ntaps; ++i) want_taps[i].lanes.w[lane / 64] |= (uint64_t)seen[i] << lane % 64;
        CHECK(want[lane] <= SG_PENDING);
        ++by_status[want[lane]];
        ++runs;
    }
    sg_runtime *both[] = {scalar, host};
    for (unsigned b = 0; b < 2; ++b) {
        /* Whatever the outputs held before, and nothing past the last run. */
        memset(got, 255, sizeof got);
        memset(got_final, 255, sizeof got_final);
        memcpy(got_taps, taps, ntaps * sizeof *taps);
        for (size_t i = 0; i < ntaps; ++i) got_taps[i].lanes = (sg_lanes){{~UINT64_C(0), ~UINT64_C(0)}};
        OK(sg_execute_lanes(both[b], p, initial, lanes, in, nin, got_taps, ntaps, got_final, got));
        CHECK(!memcmp(got, want, lanes * sizeof *got));
        CHECK(!memcmp(got_final, want_final, lanes * sizeof *got_final));
        for (unsigned k = 0; k < SG_WORDS; ++k) CHECK(got_final[lanes].w[k] == ~UINT64_C(0));
        for (unsigned lane = lanes; lane < SG_LANES; ++lane) CHECK((int)got[lane] == -1);
        CHECK(!memcmp(got_taps, want_taps, ntaps * sizeof *got_taps));
        /* The final switches are optional. */
        sg_error again[SG_LANES];
        OK(sg_execute_lanes(both[b], p, initial, lanes, in, nin, got_taps, ntaps, NULL, again));
        CHECK(!memcmp(again, want, lanes * sizeof *again));
        CHECK(!memcmp(got_taps, want_taps, ntaps * sizeof *got_taps));
    }
}

static int by_slot(const void *a, const void *b) {
    const sg_point *x = a, *y = b;
    return x->tick != y->tick ? (int)x->tick - (int)y->tick : (int)x->site - (int)y->site;
}

/* Grids of every width, drives, links, records, protection, inputs and taps
 * at random, with starts that are empty, sparse, dense or outside the program. */
static void random_batch(sg_program *p, unsigned round) {
    static const unsigned widths[] = {1, 2, 3, 6};
    unsigned ticks = round % 16 == 15 ? 1 + below(SG_TICKS) : 1 + below(40);
    unsigned limit = round % 8 == 7 ? SG_SITES : round % 8 == 6 ? 64 * (1 + below(5)) : 1 + below(120);
    sg_reset(p, ticks);
    while (p->sites < limit) {
        unsigned w = widths[below(4)], h = 1 + below(5);
        if (sg_grid(p, w, h) && sg_grid(p, 1, 1)) break;
    }
    CHECK(p->sites && p->sites <= SG_SITES);
    unsigned quiet = round % 4 ? 12 : 0; /* time for the last pulses to leave */
    unsigned span = ticks > quiet ? ticks - quiet : 1;
    for (unsigned n = below(2 + p->sites / 4); n; --n) (void)sg_drive(p, below(span), below(p->sites));
    for (unsigned n = below(2 + 2 * p->sites); n && ticks > 1; --n) {
        unsigned tick = below(ticks - 1), later = tick + 1 + below(ticks - 1 - tick);
        (void)sg_wire(p, tick, below(p->sites), later > span && span > tick + 1 ? span - 1 : later, below(p->sites));
    }
    if (round % 3 == 0) for (unsigned n = 1 + below(3); n; --n) OK(sg_record(p, below(p->sites)));
    if (round % 5 == 0) {
        unsigned first = below(p->sites);
        OK(sg_freeze(p, below(ticks + 1), first, 1 + below(p->sites - first)));
    }
    sg_point in[POINTS], taps[POINTS];
    size_t nin = 0, ntaps = below(POINTS + 1);
    for (unsigned n = below(POINTS + 1); n; --n) {
        sg_point x = {(uint16_t)below(span), (uint16_t)below(p->sites), {{next64() & next64(), next64() & next64()}}};
        unsigned fresh = has(&p->ports, x.site) && !has(&p->claimed[x.tick], x.site);
        for (size_t i = 0; i < nin; ++i) fresh &= in[i].tick != x.tick || in[i].site != x.site;
        if (fresh) in[nin++] = x;
    }
    qsort(in, nin, sizeof *in, by_slot);
    for (size_t i = 0; i < ntaps; ++i)
        taps[i] = (sg_point){(uint16_t)below(ticks), (uint16_t)below(p->sites), {{0}}};
    qsort(taps, ntaps, sizeof *taps, by_slot);
    static const unsigned counts[] = {1, 15, 16, 17, 63, 64, 65, 127, 128, 128, 128};
    unsigned lanes = round % 12 < 11 ? counts[round % 12] : 1 + below(SG_LANES);
    sg_plane initial[SG_LANES];
    memset(initial, 0, sizeof initial);
    for (unsigned lane = 0; lane < lanes; ++lane) {
        unsigned kind = below(8);
        for (unsigned k = 0; k < SG_WORDS && kind; ++k)
            initial[lane].w[k] = kind < 5 ? next64() & next64() & next64() : next64();
        /* Outside the program in one run of eight, else inside it. */
        for (unsigned s = p->sites; s < SG_SITES; ++s)
            if (kind != 7 || below(SG_SITES - p->sites)) clear_bit(&initial[lane], s);
    }
    compare(p, initial, lanes, in, nin, taps, ntaps);
}

/* The last tick: the audit reads a word's protection, then what is left in
 * it, then the next word. A pulse at the west of a row of two moves east
 * and stays in the grid; a protected site is visited. One of each, in word
 * 0 and in word 1, either way round, chosen by the inputs of each run. */
static void last_tick(sg_program *p) {
    sg_reset(p, 3);
    OK(sg_grid(p, 2, 1));  /* sites 0, 1 */
    OK(sg_grid(p, 1, 62)); /* to the end of word 0 */
    OK(sg_grid(p, 2, 1));  /* sites 64, 65 */
    OK(sg_grid(p, 1, 1));  /* site 66, protected */
    OK(sg_grid(p, 1, 1));  /* site 67, a record */
    OK(sg_freeze(p, 2, 2, 1));
    OK(sg_freeze(p, 2, 66, 1));
    OK(sg_record(p, 67));
    sg_point in[] = {{1, 67, {{0x40, 0}}}, {2, 0, {{0x05, 0}}}, {2, 2, {{0x0a, 0}}},
                     {2, 64, {{0x0a, 0}}}, {2, 66, {{0x05, 0}}}, {2, 67, {{0x60, 0}}}};
    sg_point taps[] = {{2, 0, {{0}}}, {2, 66, {{0}}}};
    sg_plane initial[8];
    memset(initial, 0, sizeof initial);
    for (unsigned lane = 0; lane < 8; ++lane) initial[lane].w[0] = 1; /* site 0 sends east */
    initial[1].w[1] = initial[3].w[1] = 1;                            /* and so does site 64 */
    initial[5].w[1] = 8;                                              /* the record, written at the start */
    sg_error got[8];
    static const sg_error want[] = {SG_PENDING, SG_FROZEN, SG_PENDING, SG_FROZEN, SG_OK, SG_FROZEN,
                                    SG_FROZEN, SG_OK};
    sg_runtime *both[] = {scalar, host};
    for (unsigned b = 0; b < 2; ++b) {
        OK(sg_execute_lanes(both[b], p, initial, 8, in, 6, taps, 2, NULL, got));
        CHECK(!memcmp(got, want, sizeof got));
    }
    compare(p, initial, 8, in, 6, taps, 2);
}

/* The largest program the library compiles: 616 ticks, 356 sites, 1,960 links. */
static void recovery(sg_program *p) {
    sg_session s;
    sg_round r[] = {code(11), code(8), code(8)};
    sg_start(&s, SG_LOW_FIRST);
    OK(sg_observe(one, &s, r, 3, NULL));
    memcpy(p, &one->program, sizeof *p);
    CHECK(s.status == SG_READY && p->ticks == 616 && p->sites == SG_TOTAL && p->wires == 1960);
    sg_plane initial[SG_LANES];
    memset(initial, 0, sizeof initial);
    for (unsigned lane = 1; lane < SG_LANES; ++lane)
        for (unsigned n = lane % 4; n; --n) put(&initial[lane], below(SG_TOTAL));
    sg_point taps[POINTS];
    for (unsigned i = 0; i < POINTS; ++i) taps[i] = (sg_point){(uint16_t)(50 * i + below(50)), (uint16_t)below(SG_TOTAL), {{0}}};
    compare(p, initial, SG_LANES, NULL, 0, taps, POINTS);
    /* Lane 0 is the recovery itself, and ends in the field of the session. */
    sg_error status[SG_LANES];
    sg_plane final[SG_LANES];
    OK(sg_execute_lanes(host, p, initial, SG_LANES, NULL, 0, NULL, 0, final, status));
    CHECK(!status[0] && !memcmp(final, &s.field, sizeof s.field));
}

static void overlap(sg_program *p) {
    sg_reset(p, 3);
    OK(sg_grid(p, 1, 1));
    sg_runtime *both[] = {scalar, host};
    for (unsigned b = 0; b < 2; ++b) {
        sg_runtime *rt = both[b];
        sg_point a[] = {{0, 0, {{1, 0}}}, {1, 0, {{2, 0}}}, {2, 0, {{3, 0}}}};
        sg_plane fields[3] = {{{0}}, {{0}}, {{0}}};
        sg_error result[2] = {SG_LIMIT, SG_LIMIT};
        CHECK(sg_execute_lanes(rt, p, fields, 1, a, 1, a, 1, fields, result) == SG_INVALID);
        for (int i = 0; i < 2; ++i) {
            CHECK(sg_execute_lanes(rt, p, fields, 2, a+i, 2, a+1-i, 2, NULL, result) == SG_INVALID);
            CHECK(sg_execute_lanes(rt, p, fields+i, 2, a, 1, a+1, 2, fields+1-i, result) == SG_INVALID);
        }
        CHECK(result[0] == SG_LIMIT && result[1] == SG_LIMIT);
        CHECK(a[0].lanes.w[0] == 1 && a[1].lanes.w[0] == 2 && a[2].lanes.w[0] == 3);
        OK(sg_execute_lanes(rt, p, fields, 2, a, 2, a+2, 1, fields, result));
        CHECK(!result[0] && !result[1] && !a[2].lanes.w[0]);
        CHECK(fields[0].w[0] == 1 && fields[1].w[0] == 1);
        OK(sg_execute_lanes(rt, p, fields, 2, a, 1, a, 0, NULL, result));
        OK(sg_execute_lanes(rt, p, fields, 2, a, 0, a, 1, NULL, result));
        CHECK(!a[0].lanes.w[0]);
    }
}

static void refusals(sg_program *p) {
    sg_reset(p, 4);
    OK(sg_grid(p, 3, 3));
    OK(sg_drive(p, 1, 0));
    OK(sg_wire(p, 0, 4, 2, 3));
    sg_plane initial[2] = {{{0}}, {{0}}};
    sg_error status[2];
    sg_point in[2] = {{0, 0, {{1, 0}}}, {0, 1, {{2, 0}}}}, taps[2] = {{0, 4, {{0}}}, {3, 8, {{0}}}};
#define CALL(rt, prog, start, n, i, ni, t, nt, st) \
    sg_execute_lanes(rt, prog, start, n, i, ni, t, nt, NULL, st)
    unsigned refused = 0;
#define NO(rc, call) do { CHECK((call) == (rc)); ++refused; } while (0)
    OK(CALL(scalar, p, initial, 2, in, 2, taps, 2, status));
    NO(SG_INVALID, CALL(NULL, p, initial, 2, in, 2, taps, 2, status));
    NO(SG_INVALID, CALL(scalar, NULL, initial, 2, in, 2, taps, 2, status));
    NO(SG_INVALID, CALL(scalar, p, NULL, 2, in, 2, taps, 2, status));
    NO(SG_INVALID, CALL(scalar, p, initial, 0, in, 2, taps, 2, status));
    NO(SG_INVALID, CALL(scalar, p, initial, SG_LANES+1, in, 2, taps, 2, status));
    NO(SG_INVALID, CALL(scalar, p, initial, 2, NULL, 2, taps, 2, status));
    NO(SG_INVALID, CALL(scalar, p, initial, 2, in, 2, NULL, 2, status));
    NO(SG_INVALID, CALL(scalar, p, initial, 2, in, 2, taps, 2, NULL));
    OK(CALL(scalar, p, initial, 2, NULL, 0, NULL, 0, status));
    sg_point bad[2];
#define INPUT(rc, t0, s0, t1, s1) do { \
    bad[0] = (sg_point){t0, s0, {{1, 0}}}; bad[1] = (sg_point){t1, s1, {{1, 0}}}; \
    NO(rc, CALL(scalar, p, initial, 2, bad, 2, taps, 2, status)); } while (0)
    INPUT(SG_INVALID, 0, 0, 4, 0);    /* past the last tick */
    INPUT(SG_INVALID, 0, 0, 0, 9);    /* past the last site */
    INPUT(SG_INVALID, 0, 0, 0, 4);    /* not a port */
    INPUT(SG_INVALID, 1, 1, 0, 2);    /* an earlier tick */
    INPUT(SG_INVALID, 0, 2, 0, 1);    /* an earlier site */
    INPUT(SG_INVALID, 0, 2, 0, 2);    /* the same slot twice */
    INPUT(SG_COLLISION, 0, 0, 1, 0);  /* the program drives it */
    INPUT(SG_COLLISION, 0, 0, 2, 3);  /* a link arrives there */
#define TAP(t0, s0, t1, s1) do { \
    bad[0] = (sg_point){t0, s0, {{0}}}; bad[1] = (sg_point){t1, s1, {{0}}}; \
    NO(SG_INVALID, CALL(scalar, p, initial, 2, in, 2, bad, 2, status)); } while (0)
    TAP(0, 0, 4, 0);
    TAP(0, 0, 0, 9);
    TAP(1, 0, 0, 0);
    bad[0] = bad[1] = (sg_point){2, 5, {{0}}}; /* a tap may repeat, and its sites come in any order */
    OK(CALL(scalar, p, initial, 2, in, 2, bad, 2, status));
    p->sites = 0;
    NO(SG_INVALID, CALL(scalar, p, initial, 2, NULL, 0, NULL, 0, status));
    p->sites = 9;
    sg_runtime *model;
    OK(sg_open(&model, SG_AIE_MODEL));
    NO(SG_UNAVAILABLE, CALL(model, p, initial, 2, in, 2, taps, 2, status));
    sg_close(model);
    printf("lanes: %u calls refused\n", refused);
}

int main(void) {
    OK(sg_open(&one, SG_SCALAR));
    OK(sg_open(&scalar, SG_SCALAR));
    OK(sg_open(&host, HOST));
    copy = sg_program_new(SG_TICKS);
    sg_program *p = sg_program_new(SG_TICKS);
    CHECK(copy && p);
    refusals(p);
    overlap(p);
    last_tick(p);
    recovery(p);
    enum { ROUNDS = 480 };
    for (unsigned round = 0; round < ROUNDS; ++round) random_batch(p, round);
    for (unsigned e = 0; e <= SG_PENDING; ++e) CHECK(!by_status[e] == (e == SG_LIMIT));
    printf("lanes: %llu runs in %u batches agree with sg_execute one at a time, on %s and %s: "
           "%llu ok, %llu invalid, %llu collided, %llu protected, %llu undrained\n",
           runs, ROUNDS + 2, sg_device_name(scalar), sg_device_name(host), by_status[SG_OK],
           by_status[SG_INVALID], by_status[SG_COLLISION], by_status[SG_FROZEN], by_status[SG_PENDING]);
    sg_program_free(p);
    sg_program_free(copy);
    sg_close(one); sg_close(scalar); sg_close(host);
    return 0;
}
