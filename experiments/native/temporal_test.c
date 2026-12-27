/* Differential checks against the independent tick-by-tick scatterer. */
#include "temporal.h"
#include "check.h"

static time_plan plan;
static time_trace packed;
static sg_program *p;
static sg_runtime *scalar;
static sg_step want[SG_TICKS], got[SG_TICKS];
static uint64_t totals[SG_PENDING+1], ticks, mergers;
static uint64_t seed = UINT64_C(0xc34e98a6fda031b5);

static uint64_t draw(void) {
    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
    return seed;
}

static void compare(sg_plane start, const time_input *in, unsigned n) {
    const sg_program *q = p;
    if (n) {
        sg_program *copy = &scalar->program;
        *copy = *p;
        for (unsigned i = 0; i < n; ++i)
            for (unsigned t = 0; t < p->ticks; ++t)
                if (in[i].ticks[t/64] & bit(t)) OK(sg_drive(copy, t, in[i].site));
        q = copy;
    }
    sg_stats stats, check = {0};
    sg_error e = sg_execute(scalar, q, &start, want, SG_TICKS, &stats);
    CHECK(e <= SG_PENDING);
    ++totals[e];
    sg_plane end = start;
    CHECK(time_run(&plan, &start, in, n, &end, &packed) == e);
    sg_plane inplace = start;
    CHECK(time_run(&plan, &inplace, in, n, &inplace, NULL) == e);
    const sg_plane *last = e ? &start : &want[p->ticks-1].bits;
    CHECK(!memcmp(&end, last, sizeof end) && !memcmp(&inplace, last, sizeof end));
    if (e) return;
    ticks += p->ticks;
    time_unpack(&plan, &packed, got);
    CHECK(!memcmp(got, want, p->ticks * sizeof *got));
    OK(sg_audit(q, &start, got, &check));
    CHECK(!memcmp(&check, &stats, sizeof stats));
    if (p->grids == 1 && p->sites == 4 && p->rect[0].width == 2) {
        for (unsigned t = 0; t < p->ticks; ++t) {
            const sg_plane *old = t ? &want[t-1].bits : &start;
            mergers += (want[t].active.w[0] & 6) == 6 && (old->w[0] & 6) == 4;
        }
    }
}

static void prefix(void) {
    for (unsigned i = 0; i < 65536; ++i) {
        uint64_t x = (draw() << 16) | i, y = 0;
        unsigned b = 0;
        for (unsigned j = 0; j < 64; ++j) {
            b ^= !!(x & bit(j));
            if (b) y |= bit(j);
        }
        CHECK(time_prefix(x) == y);
    }
}

/* All subsets of the first four ticks on each of three ports. Two more
 * ticks suffice to drain a 2 x 2. Count legal simultaneous arrivals too. */
static void small(void) {
    OK(sg_program_reset(p, 6));
    OK(sg_grid(p, 2, 2));
    OK(time_compile(&plan, p));
    for (unsigned code = 0; code < 4096; ++code) {
        time_input in[3] = {{0, {code & 15}}, {1, {code >> 4 & 15}}, {2, {code >> 8}}};
        for (unsigned b = 0; b < 16; ++b) compare((sg_plane){{b}}, in, 3);
    }
    CHECK(mergers && totals[SG_OK]+totals[SG_COLLISION] == 65536);
    printf("2x2: %" PRIu64 " accepted, %" PRIu64 " collisions, %" PRIu64 " internal mergers\n",
           totals[SG_OK], totals[SG_COLLISION], mergers);
}

static void boundaries(void) {
    sg_plane zero = {{0}};
    OK(sg_program_reset(p, SG_TICKS));
    OK(sg_grid(p, 6, 64));
    for (unsigned t = 0; t < 570; ++t) OK(sg_drive(p, t, 0));
    OK(time_compile(&plan, p));
    CHECK(plan.windows == 10);
    compare(zero, NULL, 0);
    /* Every copy goes back to the site just sampled. This chain uses all
     * 640 ticks, making even a two-tick window impossible in site order. */
    OK(sg_program_reset(p, SG_TICKS));
    OK(sg_grid(p, 1, 1));
    OK(sg_drive(p, 0, 0));
    for (unsigned t = 1; t < SG_TICKS; ++t) OK(sg_wire(p, t-1, 0, t, 0));
    OK(time_compile(&plan, p));
    CHECK(plan.windows == SG_TICKS);
    compare(zero, NULL, 0);
    CHECK(has(&got[639].active, 0) && !has(&got[639].bits, 0));

    /* Rotation by zero, by 63, and across a word. The last arrival is
     * local, after deliveries to earlier and later sites in other grids. */
    OK(sg_program_reset(p, 131));
    OK(sg_grid(p, 1, 2));
    OK(sg_grid(p, 1, 1));
    OK(sg_drive(p, 0, 0));
    OK(sg_wire(p, 0, 0, 63, 2));
    OK(sg_wire(p, 63, 2, 64, 0));
    OK(sg_wire(p, 64, 0, 128, 0));
    OK(time_compile(&plan, p));
    compare(zero, NULL, 0);
    CHECK(has(&got[129].active, 1));

    /* Last tick: pending in word zero precedes protection in word one.
     * Move protection one tick earlier, then cause a still later collision. */
    for (unsigned i = 0; i < 3; ++i) {
        OK(sg_program_reset(p, 65));
        OK(sg_grid(p, 1, 64));
        OK(sg_grid(p, 1, 1));
        OK(sg_drive(p, 64, 0));
        OK(sg_drive(p, 64-!!i, 64));
        OK(sg_freeze(p, 63, 64, 1));
        if (i == 2) {
            OK(sg_drive(p, 63, 3));
            OK(sg_drive(p, 64, 4));
        }
        OK(time_compile(&plan, p));
        compare(zero, NULL, 0);
        CHECK(time_run(&plan, &zero, NULL, 0, NULL, NULL) ==
              (i == 0 ? SG_PENDING : i == 1 ? SG_FROZEN : SG_COLLISION));
    }
    OK(sg_program_reset(p, 65));
    OK(sg_grid(p, 1, 1));
    OK(sg_record(p, 0));
    OK(sg_drive(p, 63, 0));
    OK(time_compile(&plan, p));
    compare(zero, NULL, 0);
    compare((sg_plane){{1}}, NULL, 0);
    time_input extra = {0, {0, 1}};
    compare(zero, &extra, 1);
    CHECK(time_run(&plan, &zero, &extra, 1, NULL, NULL) == SG_FROZEN);
}

static void arguments(void) {
    sg_plane zero = {{0}};
    OK(sg_program_reset(p, 65));
    CHECK(time_compile(&plan, p) == SG_INVALID);
    OK(sg_grid(p, 2, 2));
    OK(sg_drive(p, 0, 1));
    OK(sg_wire(p, 0, 2, 64, 1));
    OK(time_compile(&plan, p));
    compare((sg_plane){{16}}, NULL, 0);
    time_input in[2] = {{1, {1}}, {1, {0}}};
    CHECK(time_run(NULL, &zero, NULL, 0, NULL, NULL) == SG_INVALID);
    CHECK(time_run(&plan, NULL, NULL, 0, NULL, NULL) == SG_INVALID);
    CHECK(time_run(&plan, &zero, NULL, 1, NULL, NULL) == SG_INVALID);
    CHECK(time_run(&plan, &zero, in, 1, NULL, NULL) == SG_COLLISION);
    in[0] = (time_input){1, {0, 1}};
    CHECK(time_run(&plan, &zero, in, 1, NULL, NULL) == SG_COLLISION);
    in[0] = (time_input){1, {0, 2}};
    CHECK(time_run(&plan, &zero, in, 1, NULL, NULL) == SG_INVALID);
    in[0] = (time_input){0, {0, 0, 1}};
    CHECK(time_run(&plan, &zero, in, 1, NULL, NULL) == SG_INVALID);
    in[0] = (time_input){3, {1}};
    CHECK(time_run(&plan, &zero, in, 1, NULL, NULL) == SG_INVALID);
    in[0] = (time_input){1, {0}};
    CHECK(time_run(&plan, &zero, in, 2, NULL, NULL) == SG_INVALID);
}

static void random_programs(void) {
    static const unsigned widths[] = {1, 2, 3, 6};
    static const unsigned lengths[] = {1, 2, 63, 64, 65, 127, 128, 129, 639, 640};
    for (unsigned r = 0; r < 4096; ++r) {
        unsigned length = r%16 < 10 ? lengths[r%16] : 1+draw()%SG_TICKS;
        OK(sg_program_reset(p, length));
        unsigned limit = 1+draw()%SG_SITES;
        while (p->sites < limit) {
            unsigned w = widths[draw()%4], h = 1+draw()%12;
            if (sg_grid(p, w, h)) OK(sg_grid(p, 1, 1));
        }
        unsigned ports[SG_SITES], n = 0;
        sg_plane start = {{0}};
        for (unsigned s = 0; s < p->sites; ++s) {
            if (has(&p->ports, s)) ports[n++] = s;
            if (draw() & 1) put(&start, s);
        }
        unsigned span = r%3 && length > 17 ? length-17 : length;
        for (unsigned j = 0; j < 1+r%111; ++j) {
            unsigned t = draw()%span, s = ports[draw()%n];
            (void)sg_drive(p, t, s);
        }
        for (unsigned j = 0; span > 1 && j < r%227; ++j) {
            unsigned t = draw()%(span-1), u = t+1+draw()%(span-1-t);
            unsigned src = draw()%p->sites, dest = ports[draw()%n];
            (void)sg_wire(p, t, src, u, dest);
        }
        if (r%3 == 1) OK(sg_record(p, ports[draw()%n]));
        if (r%5 == 1) {
            unsigned from = draw()%length, count = 1+draw()%p->sites;
            OK(sg_freeze(p, from, 0, count));
        }
        OK(time_compile(&plan, p));
        compare(start, NULL, 0);
        /* Reuse the plan with variable drive trains, including across cuts. */
        if (r%4 == 0) {
            time_input extra[3] = {0};
            unsigned count = n < 3 ? n : 3;
            for (unsigned i = 0; i < count; ++i) {
                unsigned s = ports[i*n/count];
                extra[i].site = s;
                for (unsigned j = 0; j < 12; ++j) {
                    unsigned t = draw()%span;
                    if (!has(&p->claimed[t], s)) extra[i].ticks[t/64] |= bit(t);
                }
            }
            compare(start, extra, count);
        }
    }
}

static void recovery(void) {
    sg_session s;
    sg_start(&s, SG_LOW_FIRST);
    s.rounds = 3;
    for (unsigned i = 0; i < 4096; ++i) {
        for (unsigned j = 0; j < 3; ++j) s.raw[j] = code(i >> (4*j));
        OK(sg_compile_recovery(p, &s, 0));
        OK(time_compile(&plan, p));
        compare((sg_plane){{0}}, NULL, 0);
    }
    printf("recovery: %u sites, %u ticks, %u links, %u windows, %u copy masks\n",
           p->sites, p->ticks, p->wires, plan.windows, plan.copies);
}

int main(void) {
    OK(sg_open(&scalar, SG_SCALAR));
    p = sg_program_new(1);
    CHECK(p);
    printf("prefix: %s\n", TIME_PMULL ? "PMULL" : "portable shifts");
    prefix();
    small();
    arguments();
    boundaries();
    random_programs();
    uint64_t before = totals[SG_OK];
    recovery();
    CHECK(totals[SG_OK] == before+4096);
    printf("scalar agreement: %" PRIu64 " ok (%" PRIu64 " ticks, all planes and stats), "
           "%" PRIu64 " invalid, %" PRIu64 " collided, %" PRIu64 " protected, "
           "%" PRIu64 " undrained\n", totals[SG_OK], ticks, totals[SG_INVALID],
           totals[SG_COLLISION], totals[SG_FROZEN], totals[SG_PENDING]);
    sg_program_free(p);
    sg_close(scalar);
    return 0;
}
