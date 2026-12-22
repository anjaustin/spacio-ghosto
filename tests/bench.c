#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include <time.h>

enum { N = 1048576, ROUNDS = SG_LANES, CALLS = 64, BLOCKS = 12 };
static uint8_t input[N], output[N], expected[N];

static uint64_t now(void) {
    struct timespec ts;
#ifdef CLOCK_MONOTONIC_RAW
    CHECK(!clock_gettime(CLOCK_MONOTONIC_RAW, &ts));
#else
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &ts));
#endif
    return (uint64_t)ts.tv_sec*1000000000u+ts.tv_nsec;
}

static void measure(sg_runtime *rt, const sg_session *ready, unsigned block, unsigned slot) {
    sg_plane zero = {{0}};
    sg_session s;
    sg_round r[] = {code(11), code(8), code(8)};
    sg_stats stats;
    uint64_t start = now();
    for (unsigned j = 0; j < ROUNDS; ++j) {
        sg_start(&s, SG_LOW_FIRST);
        OK(sg_observe(rt, &s, r, 3, &stats));
    }
    uint64_t observe = now()-start;
    CHECK(same(&s, ready));
    /* Same compiled program, with full trace and audit but no compiler. */
    start = now();
    for (unsigned j = 0; j < ROUNDS; ++j)
        OK(sg_execute(rt, &rt->program, &zero, rt->trace, SG_TICKS, &stats));
    uint64_t execute = now()-start;
    CHECK(!memcmp(&rt->trace[615].bits, &s.field, sizeof s.field));
    /* The same program and start again, ROUNDS runs in one call: every
     * verdict and the final switches, no trace and no counters. The mean of
     * CALLS calls, as one is short for a clock that counts microseconds. */
    static sg_plane starts[ROUNDS], ends[ROUNDS];
    sg_error status[ROUNDS];
    start = now();
    for (unsigned j = 0; j < CALLS; ++j)
        OK(sg_execute_lanes(rt, &rt->program, starts, ROUNDS, NULL, 0, NULL, 0, ends, status));
    uint64_t lanes = (now()-start)/CALLS;
    for (unsigned j = 0; j < ROUNDS; ++j)
        CHECK(!status[j] && !memcmp(ends+j, &s.field, sizeof s.field));
    memset(output, 255, N);
    start = now();
    OK(sg_query(rt, &s, input, output, N));
    uint64_t queries = now()-start;
    CHECK(!memcmp(output, expected, N));
    printf("%u,%u,%s,%u,%u,%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64 "\n", block, slot,
           sg_device_name(rt), ROUNDS, N, observe, execute, lanes, queries);
}

int main(void) {
    sg_runtime *rt[2];
    OK(sg_open(&rt[0], SG_SCALAR));
    OK(sg_open(&rt[1], SG_NEON));
    sg_session s;
    sg_round r[] = {code(11),code(8),code(8)};
    sg_start(&s, SG_LOW_FIRST);
    OK(sg_observe(rt[0], &s, r, 3, NULL));
    CHECK(s.status == SG_READY && s.candidates == 1);
    for (unsigned i = 0; i < N; ++i) {
        input[i] = (i*197+113) & 255;
        expected[i] = oracle(1, input[i]);
    }
    puts("block,slot,backend,recoveries,questions,observe_ns,execute_ns,lanes_ns,query_ns");
    for (unsigned j = 0; j < BLOCKS; ++j)
        for (unsigned k = 0; k < 2; ++k) measure(rt[(j+k)&1], &s, j, k);
    sg_close(rt[0]); sg_close(rt[1]);
    return 0;
}
