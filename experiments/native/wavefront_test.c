#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#include "wavefront.h"
#include "temporal.h"
#include "check.h"
#include <time.h>
#ifdef __aarch64__
#include <arm_neon.h>
#endif

enum { BIAS = 13 };
static wf_plan plan;
static time_plan temporal;
static time_trace history;
static sg_program *p;
static sg_runtime *host, *scalar;
static sg_step trace[WF_TICKS];
static sg_plane initial;
static wf_clock sequential;
static uint64_t ref[WF_STRIPS], side[8];
static uint64_t seed = UINT64_C(0x9136ac58ef0247bd);

static uint64_t draw(void) {
    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
    return seed;
}

static uint64_t rotate(uint64_t x, unsigned n) {
    return (x << (n%64)) | (x >> ((64-n)%64));
}

/* A general cut using just the public API. All old launches have distinct
 * labels u=t-x-y; some occur after the new launches begin. Count them as
 * if settled, then run only the new labels, which are free to merge. */
static void rectangles(void) {
    static sg_step whole[SG_TICKS], tail[SG_TICKS];
    const unsigned widths[] = {1,2,3,6};
    unsigned grids = 0, overlap = 0, meetings = 0;
    sg_program *shorter = sg_program_new(1);
    CHECK(shorter);
    for (unsigned i = 0; i < 4; ++i) for (unsigned h = 1; h <= SG_SITES/widths[i]; ++h) {
        unsigned w = widths[i], depth = w+h-2, cut = SG_TICKS-depth-64;
        uint64_t old[SG_SITES] = {0};
        sg_plane start = {{0}}, past;
        OK(sg_program_reset(p,SG_TICKS));
        OK(sg_grid(p,w,h));
        OK(sg_program_reset(shorter,SG_TICKS-cut));
        OK(sg_grid(shorter,w,h));
        for (unsigned s = 0; s < w*h; ++s) if (draw() & 1) put(&start,s);
        for (unsigned u = 0; u < cut; ++u) {
            unsigned port = draw()%(w+h-1);
            unsigned s = port < w ? port : w*(port-w+1);
            unsigned t = u+s%w+s/w;
            OK(sg_drive(p,t,s));
            ++old[s];
            overlap += t > cut;
        }
        bool two = w > 1 && h > 1;
        for (unsigned u = cut; u < cut+64; ++u) {
            unsigned t = u+two;
            OK(sg_drive(p,t,two ? 1 : 0));
            OK(sg_drive(shorter,t-cut,two ? 1 : 0));
            if (two) {
                OK(sg_drive(p,t,w));
                OK(sg_drive(shorter,t-cut,w));
            }
        }
        OK(sg_execute(scalar,p,&start,whole,SG_TICKS,NULL));
        OK(sg_count(p,NULL,0,&start,old,NULL,&past));
        OK(sg_execute(scalar,shorter,&past,tail,SG_TICKS,NULL));
        CHECK(!memcmp(whole+cut+depth,tail+depth,64*sizeof *tail));
        if (two) for (unsigned t = 1; t <= 64; ++t)
            meetings += has(&tail[t].bits,1) && !has(&tail[t].bits,w);
        ++grids;
    }
    CHECK(overlap && meetings);
    printf("%u rectangle sizes x 64 exact suffix ticks, %u late old launches, %u new mergers at (1,1)\n",
           grids, overlap, meetings);

    /* An unaccounted old merger invalidates plain counting. */
    OK(sg_program_reset(p,2));
    OK(sg_grid(p,2,2));
    OK(sg_drive(p,0,1));
    OK(sg_drive(p,0,2));
    sg_plane start = {{4}}, past;
    uint64_t old[4] = {0,1,1,0};
    OK(sg_execute(scalar,p,&start,whole,SG_TICKS,NULL));
    OK(sg_count(p,NULL,0,&start,old,NULL,&past));
    CHECK(has(&whole[1].bits,3) && !has(&past,3));
    sg_program_free(shorter);
}

static void standard(void) {
    for (unsigned j = 0; j < WF_STRIPS; ++j)
        ref[j] = rotate(UINT64_C(0xd6e8feb86659fd93), 64+j-8);
}

/* Independently build the original alignment program, including both
 * possible launch slots for each of the 16 delayed copies. */
static void build(unsigned bias) {
    OK(sg_program_reset(p, WF_TICKS));
    initial = (sg_plane){{0}};
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        unsigned s = j*16;
        OK(sg_grid(p, 2, 8));
        put(&initial, s+2);
        for (unsigned y = 1; y < 8; ++y) if (bias & bit(y-1)) put(&initial, s+2*y+1);
        for (unsigned i = 0; i < 64; ++i) {
            unsigned t = 3*i+(j != 0);
            OK(sg_drive(p, t+((ref[j]>>i)&1), s+2));
            OK(sg_drive(p, t+2, s+1));
            OK(sg_drive(p, t+2, s+2));
            if (j) for (unsigned k = 0; k < 2; ++k) OK(sg_wire(p, 3*i+k, 1, t+k, s+1));
        }
    }
    OK(wf_clock_init(&sequential, ref, bias));
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        CHECK(sequential.initial == (uint16_t)(initial.w[j/4] >> (16*(j%4))));
        for (unsigned t = 0; t < WF_TICKS; ++t)
            CHECK(sequential.drive[t][j] == (uint16_t)(p->drive[t].w[j/4] >> (16*(j%4))));
    }
    OK(wf_compile(&plan, ref, bias));
}

static void run(uint64_t q) {
    sg_program *copy = &scalar->program;
    *copy = *p;
    for (unsigned i = 0; i < 64; ++i) OK(sg_drive(copy, 3*i+((q>>i)&1), 1));
    OK(sg_execute(scalar, copy, &initial, trace, WF_TICKS, NULL));
}

/* Read every byte contribution back from the physical clock. The seven
 * right bits on a common local-time boundary occur at seven distinct ticks.
 * Count the actual east departures on the left to undo their subtractions. */
static void check_table(unsigned x) {
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        unsigned s = j*16, delay = j != 0, before = plan.bias;
        for (unsigned k = 0; k < 8; ++k) {
            unsigned meetings = 0, cost = 16, after = 0;
            for (unsigned i = k*8; i < k*8+8; ++i) {
                unsigned t = 3*i+delay;
                meetings += 2-has(&trace[t+1].active,s+3)-has(&trace[t+2].active,s+3);
                for (unsigned y = 2; y < 8; ++y) {
                    unsigned at = t+2+y-1;
                    if (has(&trace[at].active,s+2*y) && has(&trace[at-1].bits,s+2*y))
                        cost += 1u << (y-1);
                }
            }
            unsigned end = 24*(k+1)-1+delay;
            for (unsigned y = 1; y < 8; ++y)
                after |= has(&trace[end+y].bits,s+2*y+1) << (y-1);
            CHECK(((after-before+cost)&127) == meetings);
            unsigned score = j == 16 ? plan.last[k][x] : plan.score[k][x][2*(j%8)+j/8];
            CHECK(score == meetings);
            before = after;
        }
    }
}

static unsigned top(const sg_plane *end) {
    unsigned mask = 0;
    for (unsigned j = 0; j < WF_STRIPS; ++j) mask |= has(end,16*j+15) << j;
    return mask;
}

static void check_query(uint64_t q) {
    run(q);
    static sg_step replay[WF_TICKS];
    OK(wf_clock_trace(&sequential,q,replay));
    CHECK(!memcmp(trace,replay,sizeof trace));
    for (unsigned i = 0; i < WF_TICKS; ++i) {
        unsigned t = (i*137+99)%WF_TICKS; /* visit all ticks out of order */
        sg_step step;
        OK(wf_step(&plan, q, t, &step));
        if (memcmp(&step, &trace[t], sizeof step)) {
            fprintf(stderr, "query %016" PRIx64 " bias %u tick %u\n", q, plan.bias, t);
            for (unsigned s = 0; s < p->sites; ++s) {
                if (has(&step.active,s) != has(&trace[t].active,s) ||
                    has(&step.bits,s) != has(&trace[t].bits,s) ||
                    has(&step.pending,s) != has(&trace[t].pending,s)) {
                    fprintf(stderr, "site %u: got %u%u%u expected %u%u%u\n", s, has(&step.active,s),
                            has(&step.bits,s), has(&step.pending,s), has(&trace[t].active,s),
                            has(&trace[t].bits,s), has(&trace[t].pending,s));
                    break;
                }
            }
            exit(1);
        }
        OK(wf_step_words(&plan, q, t, &step));
        CHECK(!memcmp(&step, &trace[t], sizeof step));
    }
    unsigned mask = top(&trace[WF_TICKS-1].bits);
    CHECK(wf_flags(&plan,q) == mask && wf_table_flags(&plan,q) == mask);
}

static void checks(void) {
    standard();
    build(BIAS);
    CHECK(wf_step(&plan, 0, WF_TICKS, trace) == SG_INVALID);
    CHECK(wf_compile(&plan, ref, 128) == SG_INVALID);
    for (unsigned i = 0; i < 256; ++i) {
        check_query(i*UINT64_C(0x0101010101010101));
        check_table(i);
        check_query(draw());
    }
    puts("34816 byte scores verified from both physical mergers and changes of field");
    unsigned cases = 0;
    for (unsigned j = 0; j < WF_STRIPS; ++j) for (unsigned n = 0; n <= BIAS; ++n)
        for (unsigned k = 0; k < (n ? 64u : 1u); ++k) {
            uint64_t q = ref[j] ^ rotate(bit(n)-1,k);
            CHECK(wf_flags(&plan,q) == bit(j) && wf_table_flags(&plan,q) == bit(j));
            ++cases;
        }
    uint64_t diff = ref[0] ^ ref[10];
    CHECK(__builtin_popcountll(diff) == 28);
    for (unsigned i = 0; i < 14; ++i) diff &= diff-1;
    CHECK(!wf_flags(&plan,ref[0]^diff) && !wf_table_flags(&plan,ref[0]^diff));
    printf("%u clean or burst-corrupted queries and the ambiguous midpoint passed\n", cases);
    for (unsigned bias = 0; bias < 128; ++bias) {
        for (unsigned j = 0; j < WF_STRIPS; ++j) ref[j] = draw();
        ref[0] = ref[1] = ref[16]; /* force ties, including across the delayed input */
        ref[2] = 0;
        ref[3] = UINT64_MAX;
        build(bias);
        check_query(ref[0]);
        check_query(~ref[0]);
        check_query(draw());
        check_query(draw());
    }
    puts("1024 queries x 200 out-of-order ticks: every active, switch and pending bit matches scalar");
    puts("all 128 biases, including wrap, repeated templates and simultaneous flags");
    standard();
    build(BIAS);
}

/* Previous one-bit-per-symbol recurrence, fixed to the benchmark bias. */
static inline unsigned symbols(uint64_t q) {
    unsigned mask = 0;
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        uint64_t two = q ^ ref[j], end = ~time_prefix(~two);
        uint64_t up = two | end;
        for (unsigned y = 2; y < 8; ++y) {
            uint64_t one = up ^ side[y];
            end = time_prefix(one) ^ -(uint64_t)((BIAS >> (y-1)) & 1);
            up = (up & side[y]) | (one & end);
        }
        mask |= (unsigned)(end >> 63) << j;
    }
    return mask;
}

static inline unsigned direct(uint64_t q, const uint64_t *templates) {
    unsigned mask = 0;
    for (unsigned j = 0; j < WF_STRIPS; ++j)
        mask |= (unsigned)(__builtin_popcountll(q ^ templates[j]) <= BIAS) << j;
    return mask;
}

/* Give the arithmetic control the same prearranged order as the lookup,
 * so adjacent bytes are bits of the two halves of the output mask. */
static void arrange(uint64_t *dst, const uint64_t *src) {
    for (unsigned j = 0; j < 16; ++j) dst[j] = src[j/2+8*(j%2)];
    dst[16] = src[16];
}

static inline unsigned pairwise(uint64_t q, const uint64_t *templates) {
#ifdef __aarch64__
    uint8x16_t a[8], x = vreinterpretq_u8_u64(vdupq_n_u64(q));
    for (unsigned i = 0; i < 8; ++i)
        a[i] = vcntq_u8(veorq_u8(x,vreinterpretq_u8_u64(vld1q_u64(templates+2*i))));
    for (unsigned n = 4; n; n >>= 1) for (unsigned i = 0; i < n; ++i)
        a[i] = vpaddq_u8(a[2*i],a[2*i+1]);
    uint8x16_t hits = vcleq_u8(a[0],vdupq_n_u8(BIAS));
    uint8x16_t weights = {1,1,2,2,4,4,8,8,16,16,32,32,64,64,128,128};
    unsigned mask = vaddvq_u16(vreinterpretq_u16_u8(vandq_u8(hits, weights)));
#else
    unsigned mask = 0;
    for (unsigned j = 0; j < 16; ++j)
        mask |= (unsigned)(__builtin_popcountll(q ^ templates[j]) <= BIAS) << (j/2+8*(j%2));
#endif
    return mask | ((unsigned)(__builtin_popcountll(q ^ templates[16]) <= BIAS) << 16);
}

static uint64_t ns(clockid_t id) {
    struct timespec t;
    CHECK(!clock_gettime(id, &t));
    return t.tv_sec*UINT64_C(1000000000) + t.tv_nsec;
}

#ifdef CLOCK_MONOTONIC_RAW
#define WALL_CLOCK CLOCK_MONOTONIC_RAW
#else
#define WALL_CLOCK CLOCK_MONOTONIC
#endif
typedef struct { uint64_t wall, cpu; } stamp;
static stamp now(void) {
    uint64_t wall = ns(WALL_CLOCK);
    return (stamp){wall,ns(CLOCK_THREAD_CPUTIME_ID)};
}
static stamp elapsed(stamp start) {
    uint64_t cpu = ns(CLOCK_THREAD_CPUTIME_ID);
    return (stamp){ns(WALL_CLOCK)-start.wall,cpu-start.cpu};
}
static void report(const stamp *times, unsigned methods, unsigned n) {
    for (unsigned k = 0; k < 2; ++k) {
        printf("%s", k ? "cpu" : "wall");
        for (unsigned m = 0; m < methods; ++m)
            printf(" %.3f", (double)(k ? times[m].cpu : times[m].wall)/n);
        puts("");
    }
}

static uint64_t query(unsigned i) {
    uint64_t x = draw();
    return i%2 ? x : ref[i%WF_STRIPS] ^ rotate(bit(i/2%14)-1,x%64);
}

static void flags(bool bench) {
    enum { N = 65536 };
    enum { PLAIN, ROWS, TABLE, HYBRID, PAIRS, METHODS };
    static uint64_t q[N];
    static unsigned out[METHODS][N];
    uint64_t ordered[WF_STRIPS];
    arrange(ordered,ref);
    uint64_t left = UINT64_MAX;
    for (unsigned y = 2; y < 8; ++y) {
        side[y] = left & ~time_prefix(left);
        left ^= side[y];
    }
    seed = UINT64_C(0x9136ac58ef0247bd);
    for (unsigned r = 0; r <= (bench ? 15u : 0u); ++r) {
        for (unsigned i = 0; i < N; ++i) q[i] = query(i);
        stamp dt[METHODS];
        for (unsigned k = 0; k < METHODS; ++k) {
            unsigned m = (r+k)%METHODS;
            stamp t = now();
            switch (m) {
            case PLAIN: for (unsigned i = 0; i < N; ++i) out[m][i] = direct(q[i],ref); break;
            case ROWS: for (unsigned i = 0; i < N; ++i) out[m][i] = symbols(q[i]); break;
            case TABLE: wf_table_batch(&plan,q,N,out[m]); break;
            case HYBRID: wf_batch(&plan,q,N,out[m]); break;
            case PAIRS: for (unsigned i = 0; i < N; ++i) out[m][i] = pairwise(q[i],ordered); break;
            }
            dt[m] = elapsed(t);
        }
        for (unsigned m = 1; m < METHODS; ++m) CHECK(!memcmp(out[m],out[0],sizeof out[0]));
        if (r) report(dt,METHODS,N);
        else {
            printf("%u masks agree across %u methods\n", N,METHODS);
            if (bench) puts("flags ns/query: direct symbols table hybrid pairwise");
        }
    }
}

/* Control for the cost of changing templates. Work on the same packed
 * templates and query stream; vary how often the next bank is selected. */
static void reuse(bool bench) {
    enum { BANKS = 64, N = 65536 };
    static wf_plan banks[BANKS];
    static uint64_t patterns[BANKS][WF_STRIPS], ordered[BANKS][WF_STRIPS], q[N];
    static unsigned expected[N], got[N];
    for (unsigned j = 0; j < BANKS; ++j) {
        for (unsigned i = 0; i < WF_STRIPS; ++i) patterns[j][i] = draw();
        OK(wf_compile(&banks[j], patterns[j], BIAS));
        arrange(ordered[j],patterns[j]);
    }
    if (bench) {
        wf_clock control;
        puts("setup ns/bank: compile retarget fixed");
        for (unsigned r = 0; r < 15; ++r) {
            stamp dt[3];
            for (unsigned k = 0; k < 3; ++k) {
                unsigned m = (k+r)%3;
                stamp t = now();
                for (unsigned j = 0; j < BANKS; ++j) {
                    if (m == 0) OK(wf_compile(&plan,patterns[j],BIAS));
                    if (m == 1) OK(wf_retarget(&plan,patterns[j]));
                    if (m == 2) OK(wf_clock_init(&control,patterns[j],BIAS));
                }
                dt[m] = elapsed(t);
            }
            report(dt,3,BANKS);
        }
    }
    for (unsigned n = 1; n <= BANKS; n *= 8) {
        if (bench) printf("round-robin banks=%u ns/query: arithmetic hybrid\n",n);
        for (unsigned r = 0; r <= (bench ? 15u : 0u); ++r) {
            for (unsigned i = 0; i < N; ++i) {
                uint64_t x = draw();
                q[i] = (i/n)%2 ? x : patterns[i%n][i%WF_STRIPS] ^ rotate(bit(i/2%14)-1,x%64);
            }
            stamp dt[2];
            for (unsigned k = 0; k < 2; ++k) {
                unsigned m = k ^ (r%2);
                stamp t = now();
                if (m) {
                    for (unsigned i = 0; i < N; ++i) got[i] = wf_flags(&banks[i&(n-1)],q[i]);
                } else {
                    for (unsigned i = 0; i < N; ++i) expected[i] = pairwise(q[i],ordered[i&(n-1)]);
                }
                dt[m] = elapsed(t);
            }
            CHECK(!memcmp(expected,got,sizeof got));
            if (r) report(dt,2,N);
        }
    }
    /* Reuse one plan, including the cost of preparing a new set of 17
     * templates in each block. Hold the geometry and bias constant. */
    for (unsigned n = 64; n <= 16384; n *= 16) {
        if (bench) printf("retarget every %u queries ns/query: arithmetic hybrid\n",n);
        for (unsigned r = 0; r <= (bench ? 15u : 0u); ++r) {
            for (unsigned i = 0; i < N; ++i) {
                uint64_t x = draw();
                const uint64_t *templates = patterns[(i/n+r)%BANKS];
                q[i] = i%2 ? x : templates[i%WF_STRIPS] ^ rotate(bit(i/2%14)-1,x%64);
            }
            stamp dt[2];
            for (unsigned k = 0; k < 2; ++k) {
                unsigned m = k ^ (r%2);
                stamp t = now();
                for (unsigned i = 0; i < N; i += n) {
                    const uint64_t *templates = patterns[(i/n+r)%BANKS];
                    if (m) {
                        OK(wf_retarget(&plan,templates));
                        wf_batch(&plan,q+i,n,got+i);
                    } else {
                        uint64_t list[WF_STRIPS];
                        arrange(list,templates);
                        for (unsigned j = i; j < i+n; ++j) expected[j] = pairwise(q[j],list);
                    }
                }
                dt[m] = elapsed(t);
            }
            CHECK(!memcmp(expected,got,sizeof got));
            if (r) report(dt,2,N);
        }
    }
    for (unsigned i = 0; i < BANKS; ++i) {
        OK(wf_retarget(&plan,patterns[i]));
        CHECK(!memcmp(plan.score,banks[i].score,sizeof plan.score));
        CHECK(!memcmp(plan.last,banks[i].last,sizeof plan.last));
        CHECK(wf_flags(&plan,patterns[i][16]) == direct(patterns[i][16],patterns[i]));
        sg_step one, two;
        OK(wf_step(&plan,q[i],3*i,&one));
        OK(wf_step_words(&banks[i],q[i],3*i,&two));
        CHECK(!memcmp(&one,&two,sizeof one));
    }
    puts("64 retargeted banks agree; all round-robin and changing-template masks match");
    OK(wf_retarget(&plan,ref));
}

/* Reuse the fixed part of the program, with a new packed query each run. */
static void clock_trace(uint64_t q, sg_step *out) {
    sg_program *copy = &host->program;
    for (unsigned i = 0; i < 64; ++i) {
        unsigned slot = 3*i+((q>>i)&1);
        OK(sg_drive(copy,slot,1));
    }
    OK(sg_execute(host,copy,&initial,out,WF_TICKS,NULL));
    for (unsigned i = 0; i < 64; ++i) {
        unsigned slot = 3*i+((q>>i)&1);
        clear_bit(&copy->drive[slot],1);
        clear_bit(&copy->claimed[slot],1);
    }
}

static void packed_step(uint64_t q, unsigned t, sg_step *out) {
    time_input in = {1,{0}};
    for (unsigned i = 0; i < 64; ++i) {
        unsigned slot = 3*i+((q>>i)&1);
        in.ticks[slot/64] |= bit(slot);
    }
    OK(time_run(&temporal,&initial,&in,1,NULL,&history));
    *out = (sg_step){0};
    for (unsigned s = 0; s < p->sites; ++s) {
        if (history.active[t/64][s] & bit(t)) put(&out->active,s);
        if (history.bits[t/64][s] & bit(t)) put(&out->bits,s);
        if (history.pending[t/64][s] & bit(t)) put(&out->pending,s);
    }
}

static void snapshots(bool bench) {
    enum { N = 4096, METHODS = 5 };
    static uint64_t q[N];
    static unsigned tick[N];
    static sg_step out[METHODS][N];
    OK(time_compile(&temporal,p));
    host->program = *p;
    for (unsigned r = 0; r <= (bench ? 15u : 0u); ++r) {
        for (unsigned i = 0; i < N; ++i) {
            q[i] = query(i);
            tick[i] = draw()%WF_TICKS;
        }
        stamp dt[METHODS];
        for (unsigned k = 0; k < METHODS; ++k) {
            unsigned m = (r+k)%METHODS;
            stamp t = now();
            if (m == 0) for (unsigned i = 0; i < N; ++i) {
                clock_trace(q[i],trace);
                out[m][i] = trace[tick[i]];
            }
            if (m == 1) for (unsigned i = 0; i < N; ++i) packed_step(q[i],tick[i],out[m]+i);
            if (m == 2) for (unsigned i = 0; i < N; ++i) OK(wf_clock_step(&sequential,q[i],tick[i],out[m]+i));
            if (m == 3) for (unsigned i = 0; i < N; ++i) OK(wf_step_words(&plan,q[i],tick[i],out[m]+i));
            if (m == 4) for (unsigned i = 0; i < N; ++i) OK(wf_step(&plan,q[i],tick[i],out[m]+i));
            dt[m] = elapsed(t);
        }
        for (unsigned m = 1; m < METHODS; ++m) CHECK(!memcmp(out[m],out[0],sizeof out[0]));
        if (r) report(dt,METHODS,N);
        else {
            printf("%u random snapshots agree across %u methods\n",N,METHODS);
            if (bench) puts("one tick ns/query: clock packed stop_at words jump");
        }
    }
}

/* When every tick is requested, compare against one sequential pass.
 * All three methods write the same ordinary trace and pay for its audit. */
static void dense(bool bench) {
    enum { N = 64, METHODS = 3 };
    static sg_step out[METHODS][N][WF_TICKS];
    uint64_t q[N];
    host->program = *p;
    for (unsigned r = 0; r <= (bench ? 15u : 0u); ++r) {
        for (unsigned i = 0; i < N; ++i) q[i] = query(i);
        stamp dt[METHODS];
        for (unsigned k = 0; k < METHODS; ++k) {
            unsigned m = (r+k)%METHODS;
            stamp t = now();
            for (unsigned i = 0; i < N; ++i) {
                sg_step *dest = out[m][i];
                if (m == 0) clock_trace(q[i],dest);
                else {
                    if (m == 1) OK(wf_clock_trace(&sequential,q[i],dest));
                    else for (unsigned j = 0; j < WF_TICKS; ++j) OK(wf_step(&plan,q[i],j,dest+j));
                    OK(sg_audit(p,&initial,dest,NULL));
                }
            }
            dt[m] = elapsed(t);
        }
        for (unsigned m = 1; m < METHODS; ++m) CHECK(!memcmp(out[m],out[0],sizeof out[0]));
        if (r) report(dt,METHODS,N);
        else {
            printf("%u complete audited traces agree across %u methods\n",N,METHODS);
            if (bench) puts("all ticks ns/query: clock fixed jump");
        }
    }
}

int main(int argc, char **argv) {
    CHECK(argc == 2 && (!strcmp(argv[1],"check") || !strcmp(argv[1],"bench")));
    bool bench = !strcmp(argv[1],"bench");
    OK(sg_open(&host,HOST));
    OK(sg_open(&scalar,SG_SCALAR));
    p = sg_program_new(WF_TICKS);
    CHECK(p);
    printf("host %s, plan %zu bytes, fixed clock %zu bytes\n",sg_device_name(host),sizeof plan,sizeof sequential);
    rectangles();
    checks();
    reuse(bench);
    flags(bench);
    snapshots(bench);
    dense(bench);
    sg_program_free(p);
    sg_close(scalar);
    sg_close(host);
    return 0;
}
