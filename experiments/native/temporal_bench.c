/* Fixed programs are built before timing. Rotate method order, check the
 * outputs outside the timers, and report individual rounds in ns/run. */
#define _POSIX_C_SOURCE 200809L
#include "temporal.h"
#include "check.h"
#include <time.h>

static sg_program *p;
static sg_runtime *host, *scalar;
static time_plan plan;
static time_trace packed;
static sg_step trace[SG_TICKS], reference[SG_TICKS];
static uint64_t seed = UINT64_C(0x9136ac58ef0247bd);
static uint64_t draw(void) {
    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
    return seed;
}

typedef struct { uint64_t wall, cpu; } stamp;

static uint64_t ns(clockid_t id) {
    struct timespec t;
    CHECK(!clock_gettime(id, &t));
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static stamp now(void) {
    uint64_t wall = ns(CLOCK_MONOTONIC);
    return (stamp){wall, ns(CLOCK_THREAD_CPUTIME_ID)};
}

static stamp elapsed(stamp start) {
    uint64_t cpu = ns(CLOCK_THREAD_CPUTIME_ID);
    return (stamp){ns(CLOCK_MONOTONIC)-start.wall, cpu-start.cpu};
}

static void report(const stamp *compile, const stamp *dt, unsigned methods, unsigned n) {
    for (unsigned i = 0; i < 2; ++i) {
        printf("%s", i ? "wall" : "cpu");
        if (compile) printf(" %.2f", (double)(i ? compile->wall : compile->cpu)/32);
        for (unsigned m = 0; m < methods; ++m)
            printf(" %.2f", (double)(i ? dt[m].wall : dt[m].cpu)/n);
        puts("");
    }
}

static void batch(const sg_plane *start, const sg_point *input, unsigned n, sg_plane *out) {
    sg_error status[SG_LANES];
    OK(sg_execute_lanes(host, p, start, SG_LANES, input, n, NULL, 0, out, status));
    for (unsigned i = 0; i < SG_LANES; ++i) CHECK(!status[i]);
}

static void fixture(const char *name, bool vary, bool bench) {
    enum { N = 4*SG_LANES, METHODS = 6 };
    static sg_plane start[N], result[METHODS][N];
    OK(time_compile(&plan, p));
    printf("%s: %u sites %u ticks %u links %u windows %u copy masks\n",
           name, p->sites, p->ticks, p->wires, plan.windows, plan.copies);
    if (bench) puts("plan tick_trace time_trace_audited time_packed time_final lane1_final lanes128_final");
    for (unsigned r = 0; r <= (bench ? 9u : 0u); ++r) {
        memset(start, 0, sizeof start);
        if (vary) for (unsigned i = 0; i < N; ++i) {
            for (unsigned s = 0; s < p->sites; ++s) if (draw() & 1) put(start+i, s);
        }
        stamp dt[METHODS], begin = now();
        for (unsigned i = 0; i < 32; ++i) OK(time_compile(&plan, p));
        stamp compile = elapsed(begin);
        for (unsigned k = 0; k < METHODS; ++k) {
            unsigned m = (k+r)%METHODS;
            begin = now();
            if (m == 5) {
                for (unsigned i = 0; i < N; i += SG_LANES)
                    batch(start+i, NULL, 0, result[m]+i);
            } else for (unsigned i = 0; i < N; ++i) {
                if (m == 0) {
                    OK(sg_execute(host, p, start+i, trace, SG_TICKS, NULL));
                    result[m][i] = trace[p->ticks-1].bits;
                } else if (m == 1) {
                    OK(time_run(&plan, start+i, NULL, 0, NULL, &packed));
                    time_unpack(&plan, &packed, trace);
                    OK(sg_audit(p, start+i, trace, NULL));
                    result[m][i] = trace[p->ticks-1].bits;
                } else if (m == 4) {
                    sg_error status;
                    OK(sg_execute_lanes(host, p, start+i, 1, NULL, 0, NULL, 0, result[m]+i, &status));
                    OK(status);
                } else OK(time_run(&plan, start+i, NULL, 0, result[m]+i, m == 2 ? &packed : NULL));
            }
            dt[m] = elapsed(begin);
        }
        for (unsigned m = 1; m < METHODS; ++m) CHECK(!memcmp(result[0], result[m], sizeof result[0]));
        if (!r) {
            OK(sg_execute(scalar, p, start, reference, SG_TICKS, NULL));
            OK(time_run(&plan, start, NULL, 0, NULL, &packed));
            time_unpack(&plan, &packed, trace);
            CHECK(!memcmp(reference, trace, p->ticks * sizeof *trace));
            continue;
        }
        report(&compile, dt, METHODS, N);
    }
}

static void fixtures(bool bench) {
    OK(sg_program_reset(p, 640));
    OK(sg_grid(p, 2, 8));
    for (unsigned t = 0; t < 630; ++t) {
        if (draw() & 1) OK(sg_drive(p, t, 1));
        if (draw() & 1) OK(sg_drive(p, t, 2));
    }
    fixture("stream", true, bench);
    for (unsigned n = 1; n <= 570; n += 569) {
        OK(sg_program_reset(p, 640));
        OK(sg_grid(p, 6, 64));
        for (unsigned t = 0; t < n; ++t) OK(sg_drive(p, t, 0));
        fixture(n == 1 ? "sparse" : "corner", true, bench);
    }
    OK(sg_program_reset(p, 640));
    OK(sg_grid(p, 1, 1));
    OK(sg_drive(p, 0, 0));
    for (unsigned t = 1; t < 640; ++t) OK(sg_wire(p, t-1, 0, t, 0));
    fixture("feedback", true, bench);
    sg_session s;
    sg_start(&s, SG_LOW_FIRST);
    s.rounds = 3;
    s.raw[0] = code(11);
    s.raw[1] = s.raw[2] = code(8);
    OK(sg_compile_recovery(p, &s, 0));
    fixture("recovery", false, bench);
}

/* The alignment program of possibility.c. Use a common time coordinate
 * t - (x+y-1) - (j!=0). All internal edges and the delayed fan-out then
 * preserve the coordinate. One bit per symbol in each of three slots. */
enum { SHIFTS = 17, BIAS = 13, TICKS = 200 };
static uint64_t templates[SHIFTS];
static uint64_t side[8]; /* symbols with a slot-2 delivery into each right site */
static sg_plane initial;
static uint64_t rotate(uint64_t x, unsigned n) {
    return (x << (n%64)) | (x >> ((64-n)%64));
}

static void alignment(void) {
    OK(sg_program_reset(p, TICKS));
    initial = (sg_plane){{0}};
    for (unsigned j = 0; j < SHIFTS; ++j) {
        templates[j] = rotate(UINT64_C(0xd6e8feb86659fd93), 64+j-8);
        OK(sg_grid(p, 2, 8));
        unsigned base = 16*j;
        put(&initial, base+2);
        for (unsigned y = 1; y < 8; ++y) if (BIAS & bit(y-1)) put(&initial, base+2*y+1);
        for (unsigned i = 0; i < 64; ++i) {
            unsigned t = 3*i + (j != 0);
            OK(sg_drive(p, t+((templates[j]>>i)&1), base+2));
            OK(sg_drive(p, t+2, base+1));
            OK(sg_drive(p, t+2, base+2));
            if (j) for (unsigned k = 0; k < 2; ++k)
                OK(sg_wire(p, 3*i+k, 1, t+k, base+1));
        }
    }
    OK(time_compile(&plan, p));
    CHECK(p->wires == SG_WIRES && plan.windows == 4);
    /* B always sends the last slot north. Every site above B starts
     * at zero. A symbol turns east at most once on the way up. */
    uint64_t left = UINT64_MAX, used = 0;
    for (unsigned y = 2; y < 8; ++y) {
        side[y] = left & ~time_prefix(left);
        CHECK(!(used & side[y]));
        used |= side[y];
        left ^= side[y];
    }
}

typedef struct { uint64_t x, y, z; } slots;
typedef struct { slots active, bits; } site_trace;

static inline slots post(slots a, unsigned old, site_trace *save, unsigned s) {
    /* The final state of each symbol comes from a prefix of its parity.
     * Undo the last visit, then the middle one, to get the other states. */
    uint64_t z = time_prefix(a.x ^ a.y ^ a.z) ^ -(uint64_t)old;
    slots b = {z ^ a.z ^ a.y, z ^ a.z, z};
    if (save) save[s] = (site_trace){a, b};
    return b;
}

static inline slots north(slots a, slots b) {
    return (slots){a.x & b.x, a.y & b.y, a.z & b.z};
}

static inline unsigned strip(uint64_t q, uint64_t b, unsigned bias, site_trace *save) {
    slots first = {~q, q, UINT64_MAX};
    slots state = post(first, 0, save, 1);
    slots right = north(first, state);
    slots left = {~b, b, UINT64_MAX};
    for (unsigned y = 1; y < 8; ++y) {
        slots up = north(left, post(left, y == 1, save, 2*y));
        slots a = {right.x | (left.x ^ up.x), right.y | (left.y ^ up.y),
                   right.z | (left.z ^ up.z)};
        left = up;
        state = post(a, (bias >> (y-1)) & 1, save, 2*y+1);
        right = north(a, state);
    }
    return state.z >> 63;
}

/* A second specialization. Only the first meeting can merge visits.
 * Thereafter a right site receives at most one pulse from below and
 * one later pulse from the side. If both come, exactly one goes north,
 * whatever the switch. Otherwise the post-symbol bit selects north. */
static inline unsigned symbols(uint64_t q, uint64_t b, unsigned bias, site_trace *save) {
    uint64_t two = q ^ b;
    uint64_t end = time_prefix(~two) ^ -(uint64_t)(bias & 1);
    uint64_t up = two | end;
    slots arrival = {~(q & b), q | b, 0};
    slots left = {~b, b, UINT64_MAX};
    if (save) post((slots){~q, q, UINT64_MAX}, 0, save, 1);
    for (unsigned y = 1; y < 8; ++y) {
        if (y > 1) {
            uint64_t c = side[y];
            uint64_t one = up ^ c;
            end = time_prefix(one) ^ -(uint64_t)((bias >> (y-1)) & 1);
            up = (up & c) | (one & end);
        }
        if (save) {
            /* Recover the exact slots from the end bits. No second scan
             * of the right column. Check the conditions for grouping. */
            left = north(left, post(left, y == 1, save, 2*y));
            CHECK(!(arrival.z & side[y]));
            arrival.z |= side[y];
            slots state = {end ^ arrival.z ^ arrival.y, end ^ arrival.z, end};
            save[2*y+1] = (site_trace){arrival, state};
            arrival = north(arrival, state);
            CHECK(!(arrival.x & arrival.y) && !((arrival.x | arrival.y) & arrival.z));
            CHECK((arrival.x | arrival.y | arrival.z) == up);
        }
    }
    return end >> 63;
}

static time_input encode(uint64_t q) {
    time_input in = {1, {0}};
    for (unsigned i = 0; i < 64; ++i) {
        unsigned t = 3*i + ((q>>i)&1);
        in.ticks[t/64] |= bit(t);
    }
    return in;
}

static unsigned sample(slots v, unsigned t) {
    return ((t%3 == 0 ? v.x : t%3 == 1 ? v.y : v.z) >> (t/3)) & 1;
}

static void check_query(uint64_t q) {
    time_input in = encode(q);
    sg_program *copy = &scalar->program;
    *copy = *p;
    for (unsigned i = 0; i < 64; ++i) OK(sg_drive(copy, 3*i+((q>>i)&1), 1));
    OK(sg_execute(scalar, copy, &initial, reference, SG_TICKS, NULL));
    OK(time_run(&plan, &initial, &in, 1, NULL, &packed));
    time_unpack(&plan, &packed, trace);
    CHECK(!memcmp(reference, trace, TICKS * sizeof *trace));
    for (unsigned j = 0; j < SHIFTS; ++j) {
        site_trace data[16] = {0}, grouped[16] = {0};
        unsigned flag = strip(q, templates[j], BIAS, data);
        CHECK(flag == strip(q, templates[j], BIAS, NULL));
        CHECK(flag == symbols(q, templates[j], BIAS, grouped));
        CHECK(flag == symbols(q, templates[j], BIAS, NULL));
        CHECK(!memcmp(grouped, data, sizeof data));
        CHECK(flag == (__builtin_popcountll(q ^ templates[j]) <= BIAS));
        for (int s = 0; s < 16; ++s) {
            unsigned site = 16*j+s;
            for (int t = 0; t < TICKS; ++t) {
                int u = t-(j != 0)-(s/2+s%2-1);
                unsigned a = u >= 0 && u < 192 ? sample(data[s].active, u) : 0;
                unsigned b = u < 0 ? has(&initial, site) : sample(data[s].bits, u < 192 ? u : 191);
                /* Only sites 1 and 2 have injections. Both have an idle
                 * predecessor. Every other arrival was pending a tick ago. */
                unsigned d = s >= 3 && u >= -1 && u < 191 ? sample(data[s].active, u+1) : 0;
                CHECK(has(&reference[t].active, site) == a);
                CHECK(has(&reference[t].bits, site) == b);
                CHECK(has(&reference[t].pending, site) == d);
            }
        }
    }
}

static unsigned flags(const sg_plane *final) {
    unsigned mask = 0;
    for (unsigned j = 0; j < SHIFTS; ++j) mask |= has(final, 16*j+15) << j;
    return mask;
}

static void align_batch(const uint64_t *q, unsigned *out) {
    sg_point input[128] = {0};
    sg_plane start[SG_LANES], end[SG_LANES];
    for (unsigned i = 0; i < 128; ++i) {
        input[i].tick = 3*(i/2) + i%2;
        input[i].site = 1;
    }
    for (unsigned l = 0; l < SG_LANES; ++l) {
        start[l] = initial;
        for (unsigned i = 0; i < 64; ++i)
            input[2*i+((q[l]>>i)&1)].lanes.w[l/64] |= bit(l);
    }
    batch(start, input, 128, end);
    for (unsigned l = 0; l < SG_LANES; ++l) out[l] = flags(&end[l]);
}

static void align_bench(bool bench) {
    enum { N = 128*SG_LANES, METHODS = 5 };
    static uint64_t query[N];
    static unsigned masks[METHODS][N];
    alignment();
    printf("alignment: %u sites %u ticks %u links %u windows %u copy masks\n",
           p->sites, p->ticks, p->wires, plan.windows, plan.copies);
    for (unsigned i = 0; i < 4096; ++i) {
        uint64_t q = draw();
        uint64_t b = i/128%4 == 0 ? q : i/128%4 == 1 ? ~q : draw();
        site_trace a[16] = {0}, v[16] = {0};
        unsigned flag = strip(q, b, i%128, a);
        CHECK(flag == symbols(q, b, i%128, v));
        CHECK(!memcmp(a, v, sizeof a));
    }
    puts("4096 strip histories agree across 128 starting values");
    seed = UINT64_C(0x9136ac58ef0247bd);
    for (unsigned r = 0; r <= (bench ? 9u : 0u); ++r) {
        for (unsigned i = 0; i < N; ++i) {
            uint64_t x = draw();
            query[i] = i%2 ? x : templates[i%SHIFTS] ^ rotate(bit(i/2%14)-1, x%64);
        }
        if (!r) {
            for (unsigned i = 0; i < 512; ++i) check_query(query[i]);
            puts("512 scalar traces match all three packed methods, all sites and ticks");
        }
        stamp dt[METHODS];
        for (unsigned pass = 0; pass < METHODS; ++pass) {
            unsigned m = (pass+r)%METHODS;
            stamp begin = now();
            if (m == 0) {
                for (unsigned i = 0; i < N; ++i) {
                    unsigned mask = 0;
                    for (unsigned j = 0; j < SHIFTS; ++j)
                        mask |= (unsigned)(__builtin_popcountll(query[i]^templates[j]) <= BIAS) << j;
                    masks[m][i] = mask;
                }
            } else if (m == 1) {
                for (unsigned i = 0; i < N; i += SG_LANES) align_batch(query+i, masks[m]+i);
            } else if (m == 2) {
                for (unsigned i = 0; i < N; ++i) {
                    time_input in = encode(query[i]);
                    sg_plane end;
                    OK(time_run(&plan, &initial, &in, 1, &end, NULL));
                    masks[m][i] = flags(&end);
                }
            } else if (m == 3) {
                for (unsigned i = 0; i < N; ++i) {
                    unsigned mask = 0;
                    for (unsigned j = 0; j < SHIFTS; ++j)
                        mask |= strip(query[i], templates[j], BIAS, NULL) << j;
                    masks[m][i] = mask;
                }
            } else {
                for (unsigned i = 0; i < N; ++i) {
                    unsigned mask = 0;
                    for (unsigned j = 0; j < SHIFTS; ++j)
                        mask |= symbols(query[i], templates[j], BIAS, NULL) << j;
                    masks[m][i] = mask;
                }
            }
            dt[m] = elapsed(begin);
        }
        for (unsigned m = 1; m < METHODS; ++m) CHECK(!memcmp(masks[0], masks[m], sizeof masks[0]));
        if (!r) {
            printf("%u masks agree across all five methods\n", N);
            if (bench) puts("direct lanes time_general time_three_slots time_symbols");
            continue;
        }
        report(NULL, dt, METHODS, N);
    }
}

int main(int argc, char **argv) {
    CHECK(argc == 2 && (!strcmp(argv[1], "check") || !strcmp(argv[1], "bench")));
    bool bench = !strcmp(argv[1], "bench");
    OK(sg_open(&scalar, SG_SCALAR));
    OK(sg_open(&host, HOST));
    p = sg_program_new(1);
    CHECK(p);
    printf("host: %s, prefix: %s\n", sg_device_name(host), TIME_PMULL ? "PMULL" : "portable shifts");
    fixtures(bench);
    align_bench(bench);
    sg_program_free(p);
    sg_close(host);
    sg_close(scalar);
    return 0;
}
