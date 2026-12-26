#include "check.h"

/* sg_count against pulses sent one at a time: through the runtime, where every
 * wire is a link a program long, and through a few lines of its own that know
 * nothing of batches. Then what must hold of numbers too large to send. */

static uint64_t seed = UINT64_C(0x2545f4914f6cdd1d);
static uint64_t next64(void) {
    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
    return seed;
}
static unsigned below(unsigned n) { return (unsigned)(next64() % n); }

enum { WIRES = 3 };
static sg_step trace[SG_TICKS];
static sg_plane drawn(const sg_program *p) {
    sg_plane x = {{0}};
    for (unsigned i = 0; i < p->sites; ++i) if (next64() >> 63) put(&x, i);
    return x;
}
static unsigned port(const sg_program *p) {
    unsigned i;
    do i = below(p->sites); while (!has(&p->ports, i));
    return i;
}
static void grids(sg_program *p) {
    static const unsigned width[] = {1, 2, 3, 6};
    for (unsigned k = 1+below(3); k; --k) OK(sg_grid(p, width[below(4)], 1+below(8)));
}

/* One pulse and all it leads to. False if that is more than a million visits. */
static bool walk(const sg_program *p, const sg_standing *w, unsigned nw, sg_plane *bits, uint64_t *seen, unsigned at) {
    static unsigned stack[1 << 22];
    unsigned top = 0, visits = 0;
    stack[top++] = at;
    while (top) for (unsigned i = stack[--top]; i < SG_SITES;) {
        if (++visits > 1000000) return false;
        ++seen[i];
        for (unsigned k = 0; k < nw; ++k) if (w[k].site == i) stack[top++] = w[k].dest;
        unsigned east = has(bits, i);
        bits->w[i / 64] ^= UINT64_C(1) << i % 64;
        i = p->neighbor[i][east];
    }
    return true;
}

static void against_walk(void) {
    unsigned done = 0, endless = 0;
    uint64_t sent = 0;
    while (done < 4000) {
        sg_program *p = sg_program_new(1);
        grids(p);
        sg_standing w[WIRES];
        unsigned nw = below(WIRES+1);
        for (unsigned k = 0; k < nw; ++k) w[k] = (sg_standing){(uint16_t)below(p->sites), (uint16_t)port(p)};
        sg_plane start = drawn(p), bits = start, end;
        uint64_t pulses[SG_SITES] = {0}, want[SG_SITES] = {0}, got[SG_SITES];
        bool rests = true;
        for (unsigned k = below(200); k && rests; --k) {
            unsigned i = port(p);
            ++pulses[i], ++sent;
            rests = walk(p, w, nw, &bits, want, i);
        }
        if (rests) {
            OK(sg_count(p, w, nw, &start, pulses, got, &end));
            CHECK(!memcmp(got, want, p->sites * sizeof *got) && !memcmp(&end, &bits, sizeof end));
            /* Either output alone, and the end written over the start. */
            OK(sg_count(p, w, nw, &start, pulses, NULL, NULL));
            OK(sg_count(p, w, nw, &start, pulses, NULL, &start));
            CHECK(!memcmp(&start, &bits, sizeof end));
            ++done;
        } else ++endless;
        sg_program_free(p);
    }
    printf("sg_count: %u drawn circuits, %" PRIu64 " pulses, as one at a time; %u that do not rest left out\n", done, sent, endless);
}

/* One wire no pulse can follow into the grid it is still in. */
static void against_runtime(void) {
    sg_runtime *rt;
    OK(sg_open(&rt, HOST));
    unsigned rested = 0, not = 0;
    for (unsigned c = 0; c < 400; ++c) {
        static const unsigned width[] = {1, 2, 3, 6};
        unsigned w = width[below(4)], h = 1+below(6), delay = w+h;
        sg_program *p = sg_program_new(SG_TICKS);
        OK(sg_grid(p, w, h));
        sg_standing wire = {(uint16_t)below(p->sites), (uint16_t)port(p)};
        unsigned in = port(p);
        uint64_t pulses[SG_SITES] = {0}, want[SG_SITES] = {0}, got[SG_SITES];
        OK(sg_drive(p, 0, in));
        for (unsigned t = 0; t+delay < SG_TICKS; ++t) OK(sg_wire(p, t, wire.site, t+delay, wire.dest));
        sg_plane start = drawn(p), bits = start, end;
        unsigned sent = 0;
        for (bool going = false; sent < 20; ++sent) {
            sg_error rc = sg_execute(rt, p, &bits, trace, SG_TICKS, NULL);
            CHECK(!rc || rc == SG_PENDING);
            /* A pulse the wire takes too late to deliver is still on its way when the program ends. */
            for (unsigned t = SG_TICKS-delay; t < SG_TICKS; ++t) going |= has(&trace[t].active, wire.site);
            if (rc || going) break;
            bits = trace[SG_TICKS-1].bits;
            for (unsigned t = 0; t < SG_TICKS; ++t)
                for (unsigned i = 0; i < p->sites; ++i) want[i] += has(&trace[t].active, i);
        }
        pulses[in] = sent;
        if (sent) {
            OK(sg_count(p, &wire, 1, &start, pulses, got, &end));
            CHECK(!memcmp(got, want, p->sites * sizeof *got) && !memcmp(&end, &bits, sizeof end));
            ++rested;
        } else ++not;
        sg_program_free(p);
    }
    CHECK(rested > 300);
    printf("sg_count: %u circuits with a wire as the runtime runs them; %u still going at the end of a program\n", rested, not);
    sg_close(rt);
}

static void large(void) {
    sg_program *p = sg_program_new(1);
    OK(sg_grid(p, 6, 64));
    uint64_t a[SG_SITES] = {0}, b[SG_SITES] = {0}, both[SG_SITES] = {0}, x[SG_SITES], y[SG_SITES], z[SG_SITES];
    sg_standing back = {383, 6};
    for (unsigned c = 0; c < 1000; ++c) {
        sg_plane start = drawn(p), mid, end, once;
        a[0] = next64() >> 3, b[0] = next64() >> 3, both[0] = a[0]+b[0];
        OK(sg_count(p, &back, 1, &start, a, x, &mid));
        OK(sg_count(p, &back, 1, &mid, b, y, &end));
        OK(sg_count(p, &back, 1, &start, both, z, &once));
        for (unsigned i = 0; i < SG_SITES; ++i) CHECK(x[i]+y[i] == z[i]);
        CHECK(!memcmp(&end, &once, sizeof end));
    }
    /* No pulse is lost: in a bare column what enters a site and does not go on has left. 2^63 halves 63 times. */
    sg_program *column = sg_program_new(1);
    OK(sg_grid(column, 1, 70));
    memset(a, 0, sizeof a);
    a[0] = UINT64_C(1) << 63;
    OK(sg_count(column, NULL, 0, &(sg_plane){{0}}, a, x, NULL));
    for (unsigned i = 0; i < 70; ++i) CHECK(x[i] == (i < 64 ? a[0] >> i : 1));
    sg_program_free(column);
    sg_program_free(p);
    puts("sg_count: 1000 pairs of numbers up to 2^61 add up; 2^63 pulses up a column");
}

/* What cannot be counted says so and writes nothing. */
static void refused(void) {
    sg_program *p = sg_program_new(1);
    OK(sg_grid(p, 1, 1));
    const sg_standing twice[2] = {{0, 0}, {0, 0}};
    const sg_plane start = {{0}};
    sg_plane end = {{7}};
    uint64_t one = 1, seen = 7;
    CHECK(sg_count(p, twice, 1, &start, &one, &seen, &end) == SG_LIMIT); /* goes round for ever */
    CHECK(sg_count(p, twice, 2, &start, &one, &seen, &end) == SG_LIMIT); /* and doubles */
    static sg_standing many[SG_WIRES+1];
    CHECK(sg_count(p, many, SG_WIRES+1, &start, &one, &seen, &end) == SG_LIMIT);
    CHECK(seen == 7 && end.w[0] == 7);
    one = UINT64_MAX;
    OK(sg_count(p, NULL, 0, &start, &one, &seen, &end));
    CHECK(seen == UINT64_MAX && end.w[0] == 1);
    sg_program_free(p);
    /* Two ports whose streams pass 64 bits where they come together, from the east and from the north. */
    for (unsigned way = 0; way < 2; ++way) {
        p = sg_program_new(1);
        OK(sg_grid(p, 2, 2));
        uint64_t in[4] = {0, UINT64_MAX, UINT64_MAX, 0};
        sg_standing more = {(uint16_t)(1+way), (uint16_t)(2-way)};
        CHECK(sg_count(p, &more, 1, &start, in, NULL, NULL) == SG_LIMIT);
        sg_program_free(p);
    }
}

int main(void) {
    against_walk();
    against_runtime();
    large();
    refused();
    return 0;
}
