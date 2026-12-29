#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Only the public header and libsg.a: every argument that the interface
 * refuses, then one complete use of it. */
#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); \
} } while (0)
#define IS(rc, x) CHECK((x) == (rc))

static unsigned refused;
#define NO(rc, x) do { IS(rc, x); ++refused; } while (0)

static sg_error never(void *user, const uint8_t packet[SG_PACKET], uint8_t tensor[SG_TENSOR]) {
    (void)user; (void)packet; (void)tensor;
    return SG_DEVICE_ERROR;
}
static uint64_t no_clock(void *user) { (void)user; return 0; }

static uint32_t below(uint32_t n) {
    static uint32_t x = 2463534242u;
    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
    return x % n;
}

/* One program used again and again, longer and shorter, against a new one for each circuit. */
static void reuse(sg_runtime *rt) {
    static sg_step a[SG_TICKS], b[SG_TICKS];
    static const unsigned widths[] = {1, 2, 3, 6};
    unsigned ran = 0;
    sg_program *kept = sg_program_new(1);
    CHECK(kept);
    for (unsigned c = 0; c < 2000; ++c) {
        unsigned ticks = 1+below(c % 8 ? 40 : SG_TICKS), w = widths[below(4)], h = 1+below(20);
        sg_program *p[2] = {kept, sg_program_new(ticks)};
        CHECK(p[1]);
        IS(SG_OK, sg_program_reset(kept, ticks));
        for (unsigned g = 1+below(2); g; --g) for (unsigned k = 0; k < 2; ++k) IS(SG_OK, sg_grid(p[k], w, h));
        for (unsigned n = below(12); n; --n) {
            unsigned kind = below(8), t = below(ticks), i = below(w*h), later = below(ticks), d = below(w*h);
            sg_error rc[2];
            for (unsigned k = 0; k < 2; ++k)
                rc[k] = kind < 4 ? sg_drive(p[k], t, i) : kind < 6 ? sg_wire(p[k], t, i, later, d) :
                        kind < 7 ? sg_record(p[k], i) : sg_freeze(p[k], t, i, 1);
            CHECK(rc[0] == rc[1]);
        }
        sg_plane start = {{0}};
        sg_stats s[2];
        sg_error x = sg_execute(rt, p[0], &start, a, SG_TICKS, &s[0]);
        IS(x, sg_execute(rt, p[1], &start, b, SG_TICKS, &s[1]));
        if (!x) {
            CHECK(!memcmp(a, b, ticks * sizeof *a) && !memcmp(&s[0], &s[1], sizeof *s));
            ++ran;
        }
        sg_program_free(p[1]);
    }
    CHECK(ran > 200 && ran < 2000);
    sg_program_free(kept);
}

int main(int argc, char **argv) {
    CHECK(argc == 1);
    char dir[1024], path[1100], log[1100], longest[5000];
    CHECK(snprintf(dir, sizeof dir, "%s.api.XXXXXX", argv[0]) < (int)sizeof dir && mkdtemp(dir));
    snprintf(path, sizeof path, "%s/state", dir);
    snprintf(log, sizeof log, "%s/log", dir);
    memset(longest, 'a', sizeof longest-1);
    longest[sizeof longest-1] = 0;

    CHECK(!strcmp(sg_error_text(SG_WITNESS), "history does not match its witness"));
    CHECK(!strcmp(sg_error_text(SG_STALE), "not at the expected position"));
    CHECK(!strcmp(sg_error_text((sg_error)(SG_STALE+1)), "unknown error"));
    CHECK(!strcmp(sg_error_text((sg_error)-1), "unknown error"));
    CHECK(!strcmp(sg_backend_name(SG_AIE_DEVICE), "aie-device"));
    CHECK(!strcmp(sg_backend_name((sg_backend)(SG_AIE_DEVICE+1)), "unknown"));
    CHECK(!strcmp(sg_device_name(NULL), "none"));

    sg_runtime *rt = (sg_runtime *)1, *device;
    NO(SG_INVALID, sg_open(NULL, SG_SCALAR));
    NO(SG_INVALID, sg_open(&rt, (sg_backend)(SG_AIE_DEVICE+1)));
    CHECK(!rt);
    sg_close(NULL);
    IS(SG_OK, sg_open(&rt, SG_SCALAR));
    CHECK(!strcmp(sg_device_name(rt), "scalar"));
    IS(SG_OK, sg_open(&device, SG_AIE_DEVICE));
    uint64_t n, ns;
    NO(SG_INVALID, sg_cl_profile(NULL, &n, &ns));
    NO(SG_INVALID, sg_cl_profile(rt, &n, &ns));

    NO(SG_INVALID, sg_attach_aie(NULL, never, NULL));
    NO(SG_INVALID, sg_attach_aie(rt, never, NULL));
    NO(SG_INVALID, sg_attach_aie(device, NULL, NULL));
    uint8_t packet[SG_PACKET] = {0}, *tensor = malloc(SG_TENSOR);
    CHECK(tensor);
    sg_devonn d = {"client", 1};
    NO(SG_INVALID, sg_devonn_submit(NULL, packet, tensor));
    NO(SG_INVALID, sg_devonn_submit(&(sg_devonn){NULL, 1}, packet, tensor));
    NO(SG_INVALID, sg_devonn_submit(&(sg_devonn){"", 1}, packet, tensor));
    NO(SG_INVALID, sg_devonn_submit(&d, NULL, tensor));
    NO(SG_INVALID, sg_devonn_submit(&d, packet, NULL));
    NO(SG_LIMIT, sg_devonn_submit(&(sg_devonn){"client", 0}, packet, tensor));
    free(tensor);

    CHECK(!sg_program_new(0) && !sg_program_new(SG_TICKS+1));
    sg_program_free(NULL);
    reuse(rt);
    sg_program *p = sg_program_new(4);
    CHECK(p);
    NO(SG_INVALID, sg_program_reset(NULL, 1));
    NO(SG_INVALID, sg_program_reset(p, 0));
    NO(SG_INVALID, sg_program_reset(p, SG_TICKS+1));
    NO(SG_INVALID, sg_grid(NULL, 1, 1));
    NO(SG_INVALID, sg_grid(p, 1, 0));
    NO(SG_INVALID, sg_grid(p, 0, 1));
    NO(SG_INVALID, sg_grid(p, 4, 1));
    NO(SG_INVALID, sg_grid(p, 5, 1));
    NO(SG_INVALID, sg_grid(p, 7, 1));
    NO(SG_LIMIT, sg_grid(p, 6, SG_SITES/6+1));
    sg_plane none = {{0}}, outside = {{0}};
    sg_step trace[4];
    NO(SG_INVALID, sg_execute(rt, p, &none, trace, 4, NULL)); /* no sites yet */
    IS(SG_OK, sg_grid(p, 6, 1));
    IS(SG_OK, sg_grid(p, 2, 2));
    NO(SG_INVALID, sg_drive(NULL, 0, 0));
    NO(SG_INVALID, sg_drive(p, 4, 0));
    NO(SG_INVALID, sg_drive(p, 0, 10));
    NO(SG_INVALID, sg_drive(p, 0, 9)); /* the far corner of the 2 x 2 grid */
    IS(SG_OK, sg_drive(p, 0, 0));
    NO(SG_COLLISION, sg_drive(p, 0, 0));
    NO(SG_INVALID, sg_wire(NULL, 0, 0, 1, 1));
    NO(SG_INVALID, sg_wire(p, 0, 10, 1, 1));
    NO(SG_INVALID, sg_wire(p, 1, 0, 1, 1));
    NO(SG_INVALID, sg_wire(p, 0, 0, 4, 1));
    NO(SG_INVALID, sg_record(NULL, 0));
    NO(SG_INVALID, sg_record(p, 10));
    NO(SG_INVALID, sg_freeze(NULL, 0, 0, 1));
    NO(SG_INVALID, sg_freeze(p, 5, 0, 1));
    NO(SG_INVALID, sg_freeze(p, 0, 10, 0));
    NO(SG_INVALID, sg_freeze(p, 0, 10, 1));
    NO(SG_INVALID, sg_freeze(p, 0, 9, 2));
    NO(SG_INVALID, sg_execute(NULL, p, &none, trace, 4, NULL));
    NO(SG_INVALID, sg_execute(rt, NULL, &none, trace, 4, NULL));
    NO(SG_INVALID, sg_execute(rt, p, NULL, trace, 4, NULL));
    NO(SG_INVALID, sg_execute(rt, p, &none, NULL, 4, NULL));
    NO(SG_INVALID, sg_execute(rt, p, &none, trace, 3, NULL));
    outside.w[0] = UINT64_C(1) << 10;
    NO(SG_INVALID, sg_execute(rt, p, &outside, trace, 4, NULL));
    NO(SG_UNAVAILABLE, sg_execute(device, p, &none, trace, 4, NULL));
    IS(SG_OK, sg_execute(rt, p, &none, trace, 4, NULL));
    CHECK(trace[0].active.w[0] == 1 && trace[0].bits.w[0] == 1);
    /* Three runs at once: the one above, a start outside the program, and
     * one whose first pulse turns east into an input. */
    sg_plane starts[3] = {none, outside, {{1}}}, ends[3];
    sg_point input = {1, 1, {{4, 0}}}, tap = {0, 0, {{0}}};
    sg_error status[3];
    NO(SG_INVALID, sg_execute_lanes(NULL, p, starts, 3, &input, 1, &tap, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, NULL, starts, 3, &input, 1, &tap, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, p, NULL, 3, &input, 1, &tap, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, p, starts, 0, &input, 1, &tap, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, p, starts, SG_LANES+1, &input, 1, &tap, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, p, starts, 3, NULL, 1, &tap, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, p, starts, 3, &input, 1, NULL, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, p, starts, 3, &input, 1, &tap, 1, ends, NULL));
    NO(SG_INVALID, sg_execute_lanes(rt, p, starts, 3, &input, 1, &input, 1, ends, status));
    NO(SG_INVALID, sg_execute_lanes(rt, p, starts, 2, &input, 1, &tap, 1, starts+1, status));
    NO(SG_COLLISION, sg_execute_lanes(rt, p, starts, 3, &(sg_point){0, 0, {{1, 0}}}, 1, &tap, 1, ends, status));
    NO(SG_UNAVAILABLE, sg_execute_lanes(device, p, starts, 3, &input, 1, &tap, 1, ends, status));
    IS(SG_OK, sg_execute_lanes(rt, p, starts, 3, &input, 1, &tap, 1, ends, status));

    CHECK(status[0] == SG_OK && status[1] == SG_INVALID && status[2] == SG_COLLISION);
    CHECK(tap.lanes.w[0] == 1 && !tap.lanes.w[1] && !memcmp(ends, &trace[3].bits, sizeof *ends));
    CHECK(!memcmp(ends+1, &none, sizeof none) && !memcmp(ends+2, &none, sizeof none));
    /* The drive of `p` is not used. Site 8 is on the west edge of the 2 x 2 grid, 9 is its far corner. */
    uint64_t pulses[10] = {3}, inner[10] = {0}, seen[10];
    sg_standing on = {0, 8}, from = {10, 0}, to = {0, 10}, closed = {0, 9};
    inner[9] = 1;
    NO(SG_INVALID, sg_count(NULL, &on, 1, &none, pulses, seen, ends));
    NO(SG_INVALID, sg_count(p, NULL, 1, &none, pulses, seen, ends));
    NO(SG_INVALID, sg_count(p, &from, 1, &none, pulses, seen, ends));
    NO(SG_INVALID, sg_count(p, &to, 1, &none, pulses, seen, ends));
    NO(SG_INVALID, sg_count(p, &closed, 1, &none, pulses, seen, ends));
    NO(SG_INVALID, sg_count(p, &on, 1, NULL, pulses, seen, ends));
    NO(SG_INVALID, sg_count(p, &on, 1, &outside, pulses, seen, ends));
    NO(SG_INVALID, sg_count(p, &on, 1, &none, NULL, seen, ends));
    NO(SG_INVALID, sg_count(p, &on, 1, &none, inner, seen, ends));
    NO(SG_LIMIT, sg_count(p, &on, SG_WIRES+1, &none, pulses, seen, ends));
    IS(SG_OK, sg_count(p, &on, 1, &none, pulses, seen, ends));
    CHECK(seen[0] == 3 && seen[1] == 1 && seen[8] == 3 && seen[9] == 1);
    sg_program_free(p);
    p = sg_program_new(SG_TICKS);
    IS(SG_OK, sg_grid(p, 6, 1));
    for (unsigned i = 0; i < SG_WIRES; ++i) IS(SG_OK, sg_wire(p, 0, 0, 1+i/6, i%6));
    NO(SG_LIMIT, sg_wire(p, 0, 0, 500, 0));
    sg_program_free(p);

    sg_learner l, bad;
    NO(SG_INVALID, sg_clean_start(NULL, SG_LOW_FIRST, SG_KEEP_RECORDS));
    NO(SG_INVALID, sg_clean_start(&l, (sg_order)2, SG_KEEP_RECORDS));
    NO(SG_INVALID, sg_clean_start(&l, SG_LOW_FIRST, (sg_retention)2));
    IS(SG_OK, sg_clean_start(&l, SG_LOW_FIRST, SG_KEEP_RECORDS));
    uint8_t x[256], y[256];
    for (unsigned i = 0; i < 256; ++i) x[i] = (uint8_t)i;
    NO(SG_INVALID, sg_teach(NULL, &l, 7, NULL));
    NO(SG_INVALID, sg_teach(rt, &l, 8, NULL));
    NO(SG_INVALID, sg_teach(rt, NULL, 7, NULL));
    NO(SG_INVALID, sg_predict(NULL, &l, x, y, 1));
    NO(SG_INVALID, sg_predict(rt, &l, NULL, y, 1));
    NO(SG_INVALID, sg_predict(rt, &l, x, NULL, 1));
    NO(SG_INVALID, sg_predict(rt, &l, x, y, 0));
    NO(SG_INVALID, sg_predict(rt, NULL, x, y, 1));
    bad = l, bad.order = 2;
    NO(SG_INVALID, sg_predict(rt, &bad, x, y, 1));
    bad = l, bad.lessons = 5;
    NO(SG_INVALID, sg_predict(rt, &bad, x, y, 1));
    bad = l, bad.retention = 2;
    NO(SG_INVALID, sg_predict(rt, &bad, x, y, 1));
    bad = l, bad.field.w[0] = 1; /* a record without its working switch */
    NO(SG_MISMATCH, sg_predict(rt, &bad, x, y, 1));
    static const uint8_t lessons[] = {0, 0, 0, 7}; /* the demo's: the answer is bit 0 */
    for (unsigned h = 0; h < 4; ++h) IS(SG_OK, sg_teach(rt, &l, lessons[h], NULL));
    NO(SG_SEALED, sg_teach(rt, &l, 7, NULL));
    IS(SG_OK, sg_predict(rt, &l, x, y, 256));
    for (unsigned i = 0; i < 256; ++i) CHECK(y[i] == SG_NO+(i & 1));

    sg_session s, t;
    sg_round r[3] = {{{7,7,0,7}}, {{0,0,0,7}}, {{0,0,0,7}}}, wrong = {{8,0,0,0}};
    sg_start(NULL, SG_LOW_FIRST);
    sg_start(&s, (sg_order)2);
    CHECK(s.order == 255);
    NO(SG_INVALID, sg_validate(NULL));
    NO(SG_CORRUPT, sg_validate(&s));
    sg_start(&s, SG_LOW_FIRST);
    NO(SG_INVALID, sg_observe(NULL, &s, r, 1, NULL));
    NO(SG_INVALID, sg_observe(rt, &s, NULL, 1, NULL));
    NO(SG_INVALID, sg_observe(rt, &s, r, 0, NULL));
    NO(SG_INVALID, sg_observe(rt, &s, r, 4, NULL));
    NO(SG_INVALID, sg_observe(rt, NULL, r, 1, NULL));
    NO(SG_INVALID, sg_observe(rt, &s, &wrong, 1, NULL));
    NO(SG_INVALID, sg_query(NULL, &s, x, y, 1));
    NO(SG_INVALID, sg_query(rt, &s, NULL, y, 1));
    NO(SG_INVALID, sg_query(rt, &s, x, NULL, 1));
    NO(SG_INVALID, sg_query(rt, &s, x, y, 0));
    sg_answer a;
    sg_step probe[SG_PROBE_TICKS];
    NO(SG_INVALID, sg_probe(NULL, &s, 0, &a, probe, NULL));
    NO(SG_INVALID, sg_probe(rt, &s, 0, NULL, probe, NULL));
    NO(SG_INVALID, sg_probe(rt, &s, 0, &a, NULL, NULL));
    NO(SG_INVALID, sg_probe(rt, &s, 0, &a, probe, NULL)); /* not ready */
    sg_session damaged = s;
    damaged.order = SG_HIGH_FIRST+1;
    NO(SG_CORRUPT, sg_probe(rt, &damaged, 0, &a, probe, NULL));
    IS(SG_OK, sg_query(rt, &s, x, y, 2));
    CHECK(y[0] == SG_DEFER && y[1] == SG_DEFER);
    IS(SG_OK, sg_observe(rt, &s, r, 1, NULL));
    NO(SG_INVALID, sg_observe(rt, &s, r, 3, NULL));
    IS(SG_OK, sg_observe(rt, &s, r+1, 2, NULL));
    IS(SG_OK, sg_query(rt, &s, x, y, 256));
    CHECK(s.status == SG_READY);
    for (unsigned i = 0; i < 256; ++i) CHECK(y[i] == SG_NO+(i & 1));
    NO(SG_SEALED, sg_observe(rt, &s, r, 1, NULL));
    t = s, t.candidates = 0;
    NO(SG_CORRUPT, sg_query(rt, &t, x, y, 1));

    char lock[1200];
    snprintf(lock, sizeof lock, "%s.lock", path);
    NO(SG_INVALID, sg_load(NULL, &t));
    NO(SG_INVALID, sg_load("", &t));
    NO(SG_INVALID, sg_load(path, NULL));
    NO(SG_IO, sg_load(path, &t));
    NO(SG_INVALID, sg_update(NULL, path, SG_LOG_HEAD, SG_LOW_FIRST, r, 1, &t, NULL));
    NO(SG_INVALID, sg_update(rt, NULL, SG_LOG_HEAD, SG_LOW_FIRST, r, 1, &t, NULL));
    NO(SG_INVALID, sg_update(rt, "", SG_LOG_HEAD, SG_LOW_FIRST, r, 1, &t, NULL));
    NO(SG_INVALID, sg_update(rt, path, SG_LOG_HEAD, (sg_order)2, r, 1, &t, NULL));
    NO(SG_INVALID, sg_update(rt, path, SG_LOG_HEAD, SG_LOW_FIRST, NULL, 1, &t, NULL));
    NO(SG_INVALID, sg_update(rt, path, SG_LOG_HEAD, SG_LOW_FIRST, r, 0, &t, NULL));
    NO(SG_INVALID, sg_update(rt, path, SG_LOG_HEAD, SG_LOW_FIRST, r, 4, &t, NULL));
    NO(SG_INVALID, sg_update(rt, path, SG_LOG_HEAD, SG_LOW_FIRST, r, 1, NULL, NULL));
    CHECK(access(lock, F_OK)); /* nor was a file made */
    NO(SG_IO, sg_update(rt, longest, SG_LOG_HEAD, SG_LOW_FIRST, r, 1, &t, NULL));
    NO(SG_STALE, sg_update(rt, path, 1, SG_LOW_FIRST, r, 1, &t, NULL)); /* none there yet */
    IS(SG_OK, sg_update(rt, path, 0, SG_LOW_FIRST, r, 1, &t, NULL));
    NO(SG_STALE, sg_update(rt, path, 0, SG_LOW_FIRST, r, 1, &t, NULL)); /* a repeat */
    IS(SG_OK, sg_update(rt, path, 1, SG_LOW_FIRST, r+1, 2, &t, NULL));
    IS(SG_OK, sg_load(path, &t));
    CHECK(t.status == SG_READY && t.candidates == s.candidates);

    sg_log lg = {log, NULL};
    sg_entry e;
    sg_log_info info;
    unsigned ticks;
    NO(SG_INVALID, sg_log_append(NULL, &lg, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &lg, SG_LOG_HEAD, (sg_order)2, false, r, 1, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &lg, SG_LOG_HEAD, SG_LOW_FIRST, false, NULL, 1, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &lg, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 0, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &lg, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 4, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &lg, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, NULL, NULL));
    NO(SG_INVALID, sg_log_append(rt, &lg, SG_LOG_HEAD, SG_LOW_FIRST, false, &wrong, 1, NULL, NULL, &e, NULL));
    for (unsigned h = 0; h < 4; ++h) { /* before the path is even looked at */
        sg_round eight = r[0];
        eight.samples[h] = 8;
        NO(SG_INVALID, sg_log_append(rt, &(sg_log){longest, NULL}, 0, SG_LOW_FIRST, false, &eight, 1, NULL, NULL, &e, NULL));
    }
    NO(SG_INVALID, sg_log_append(rt, NULL, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &(sg_log){NULL, NULL}, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &(sg_log){"", NULL}, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_append(rt, &(sg_log){log, ""}, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    NO(SG_IO, sg_log_append(rt, &(sg_log){longest, NULL}, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    IS(SG_IO, sg_log_load(&(sg_log){longest, NULL}, SG_LOG_HEAD, &e));
    IS(SG_IO, sg_log_adopt(&(sg_log){log, longest}, &info));
    NO(SG_INVALID, sg_log_load(&lg, SG_LOG_HEAD, NULL));
    NO(SG_INVALID, sg_log_replay(NULL, &lg, 0, trace, 4, &ticks));
    NO(SG_INVALID, sg_log_replay(rt, &lg, 0, NULL, 4, &ticks));
    NO(SG_INVALID, sg_log_replay(rt, &lg, 0, trace, 4, NULL));
    NO(SG_INVALID, sg_log_verify(NULL, &lg, NULL, NULL, NULL, NULL));
    NO(SG_INVALID, sg_log_adopt(&lg, NULL));
    NO(SG_STALE, sg_log_append(rt, &lg, 1, SG_LOW_FIRST, false, r, 3, no_clock, NULL, &e, NULL));
    IS(SG_OK, sg_log_append(rt, &lg, 0, SG_LOW_FIRST, false, r, 3, no_clock, NULL, &e, NULL));
    NO(SG_STALE, sg_log_append(rt, &lg, 0, SG_LOW_FIRST, false, r, 3, no_clock, NULL, &e, NULL));
    NO(SG_INVALID, sg_log_load(&lg, 1, &e));
    IS(SG_OK, sg_log_load(&lg, 0, &e));
    CHECK(e.state.candidates == s.candidates && e.time_ns == 0);
    IS(SG_OK, sg_log_verify(rt, &lg, NULL, NULL, NULL, &info));
    CHECK(info.entries == 1 && info.witnessed);
    NO(SG_LIMIT, sg_log_replay(rt, &lg, 0, trace, 4, &ticks));

    sg_close(device);
    sg_close(rt);
    char head[1200];
    snprintf(head, sizeof head, "%s.head", log);
    CHECK(!unlink(path) && !unlink(lock) && !unlink(log) && !unlink(head) && !rmdir(dir));
    printf("interface: %u refused arguments, then one use of each part, from sg.h and libsg.a alone\n",
           refused);
    return 0;
}
