/* Apple M4 follow-up. Give ordinary Hamming comparisons the same layout
 * and lookup budget. Separately charge for initialization, including the
 * very first query, and for materializing a trace for repeated requests. */
#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif
#include "check.h"
#include "wavefront.h"
#include "wavefront_control.h"
#include <time.h>

#if !defined(__aarch64__) || defined(__AARCH64EB__) || defined(WF_PORTABLE)
#error The red-team timing controls require a little-endian ARM64 NEON build
#endif

enum { BANKS = 64, FLAGS = 65536, STEPS = 4096, REPEAT = 256, ROUNDS = 16 };
static uint64_t seed = UINT64_C(0x45bf2749ad10e3b5);
static uint64_t ref[BANKS][WF_STRIPS], q[FLAGS];
static wf_plan plan;
static wf_clock fixed;

static uint64_t draw(void) {
    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
    return seed;
}

static uint64_t ns(clockid_t id) {
    struct timespec t;
    CHECK(clock_gettime(id,&t) == 0);
    return t.tv_sec*UINT64_C(1000000000) + t.tv_nsec;
}

typedef struct { uint64_t wall, cpu; } stamp;
static stamp begin(void) {
    uint64_t wall = ns(CLOCK_MONOTONIC);
    return (stamp){wall,ns(CLOCK_THREAD_CPUTIME_ID)};
}

static stamp elapsed(stamp s) {
    uint64_t cpu = ns(CLOCK_THREAD_CPUTIME_ID);
    return (stamp){ns(CLOCK_MONOTONIC)-s.wall,cpu-s.cpu};
}

static void report(const stamp *dt, unsigned methods, unsigned n) {
    for (unsigned k = 0; k < 2; ++k) {
        printf("%s",k ? "cpu" : "wall");
        for (unsigned j = 0; j < methods; ++j)
            printf(" %.3f",(double)(k ? dt[j].cpu : dt[j].wall)/n);
        puts("");
    }
}

enum mode { PREPARED, RETARGET, REBUILD };
static const char *const modes[] = {"prepared","retarget","rebuild"};

static unsigned bank(enum mode mode, unsigned round, unsigned i, unsigned block) {
    return mode == PREPARED ? 0 : 1+(round+i/block)%(BANKS-1);
}

/* Half uniform pseudorandom words, half templates with 0..14 distinct
 * flips scattered throughout the word, including both sides of radius 13. */
static void generate(enum mode mode, unsigned round, unsigned block, unsigned n) {
    for (unsigned i = 0; i < n; ++i) {
        const uint64_t *b = ref[bank(mode,round,i,block)];
        if (i%2) q[i] = draw();
        else {
            uint64_t mask = 0;
            while ((unsigned)__builtin_popcountll(mask) < i/2%15) mask |= bit(draw()%64);
            q[i] = b[i%WF_STRIPS] ^ mask;
        }
    }
}

typedef struct { uint8x16_t bytes[8]; uint64_t last; } columns;
typedef struct { uint8x16_t dist[8][256]; uint64_t last; } distances;

static void transpose(columns *c, const uint64_t *b) {
    uint64_t ordered[WF_STRIPS];
    arrange(ordered,b);
    for (unsigned i = 0; i < 8; ++i) {
        uint8_t row[16];
        for (unsigned j = 0; j < 16; ++j) row[j] = ordered[j] >> (8*i);
        c->bytes[i] = vld1q_u8(row);
    }
    c->last = b[16];
}

static void tabulate(distances *d, const uint64_t *b) {
    columns c;
    transpose(&c,b);
    for (unsigned i = 0; i < 8; ++i)
        for (unsigned x = 0; x < 256; ++x)
            d->dist[i][x] = vcntq_u8(veorq_u8(c.bytes[i],vdupq_n_u8(x)));
    d->last = c.last;
}

static inline unsigned pack(uint8x16_t d, uint64_t last) {
    uint8x16_t hits = vcleq_u8(d,vdupq_n_u8(BIAS));
    uint8x16_t weights = {1,1,2,2,4,4,8,8,16,16,32,32,64,64,128,128};
    return vaddvq_u16(vreinterpretq_u16_u8(vandq_u8(hits,weights))) |
           ((__builtin_popcountll(last) <= BIAS) << 16);
}

/* Charge one batch call to each method. No per-query checks or reduction
 * to a checksum: all 17-bit outputs are read back after timing. */
static __attribute__((noinline)) void pairs(const uint64_t *o, const uint64_t *x,
                                            unsigned n, unsigned *out) {
    for (unsigned j = 0; j < n; ++j) out[j] = pairwise(x[j],o);
}

static __attribute__((noinline)) void vertical(const columns *c, const uint64_t *x,
                                               unsigned n, unsigned *out) {
    for (unsigned j = 0; j < n; ++j) {
        uint8x16_t d = vdupq_n_u8(0);
        for (unsigned i = 0; i < 8; ++i) {
            uint8x16_t bytes = vdupq_n_u8(x[j] >> (8*i));
            d = vaddq_u8(d,vcntq_u8(veorq_u8(bytes,c->bytes[i])));
        }
        out[j] = pack(d,x[j]^c->last);
    }
}

static __attribute__((noinline)) void lookup(const distances *table, const uint64_t *x,
                                             unsigned n, unsigned *out) {
    for (unsigned j = 0; j < n; ++j) {
        uint8x16_t d = vdupq_n_u8(0);
        for (unsigned i = 0; i < 8; ++i)
            d = vaddq_u8(d,table->dist[i][(uint8_t)(x[j] >> (8*i))]);
        out[j] = pack(d,x[j]^table->last);
    }
}

static void flags(enum mode mode, unsigned block) {
    enum { PAIRS, VERTICAL, LOOKUP, HYBRID, METHODS };
    static unsigned masks[METHODS][FLAGS];
    static distances table;
    columns c;
    uint64_t ordered[WF_STRIPS];
    arrange(ordered,ref[0]);
    transpose(&c,ref[0]);
    tabulate(&table,ref[0]);
    OK(wf_compile(&plan,ref[0],BIAS));
    printf("flags %s %u ns/query: pairs vertical hamming_table hybrid\n",modes[mode],block);
    for (unsigned r = 0; r <= ROUNDS; ++r) {
        generate(mode,r,block,FLAGS);
        stamp dt[METHODS];
        for (unsigned k = 0; k < METHODS; ++k) {
            unsigned m = (k+r)%METHODS;
            stamp start = begin();
            for (unsigned i = 0; i < FLAGS; i += block) {
                const uint64_t *b = ref[bank(mode,r,i,block)];
                unsigned *dest = masks[m]+i;
                if (m == PAIRS) {
                    if (mode != PREPARED) arrange(ordered,b);
                    pairs(ordered,q+i,block,dest);
                } else if (m == VERTICAL) {
                    if (mode != PREPARED) transpose(&c,b);
                    vertical(&c,q+i,block,dest);
                } else if (m == LOOKUP) {
                    if (mode != PREPARED) tabulate(&table,b);
                    lookup(&table,q+i,block,dest);
                } else {
                    if (mode == RETARGET) OK(wf_retarget(&plan,b));
                    if (mode == REBUILD) OK(wf_compile(&plan,b,BIAS));
                    wf_batch(&plan,q+i,block,dest);
                }
            }
            dt[m] = elapsed(start);
        }
        for (unsigned i = 0; i < FLAGS; ++i) {
            const uint64_t *b = ref[bank(mode,r,i,block)];
            unsigned want = 0;
            for (unsigned j = 0; j < WF_STRIPS; ++j)
                if (__builtin_popcountll(b[j]^q[i]) <= BIAS) want |= 1u << j;
            for (unsigned m = 0; m < METHODS; ++m) CHECK(masks[m][i] == want);
        }
        if (r) report(dt,METHODS,FLAGS);
    }
}

static void snapshots(enum mode mode, unsigned block, int tick) {
    static sg_step out[2][STEPS];
    unsigned ticks[STEPS];
    OK(wf_compile(&plan,ref[0],BIAS));
    OK(wf_clock_init(&fixed,ref[0],BIAS));
    printf("tick %d %s %u ns/query: stop jump\n",tick,modes[mode],block);
    for (unsigned r = 0; r <= ROUNDS; ++r) {
        generate(mode,r,block,STEPS);
        for (unsigned i = 0; i < STEPS; ++i)
            ticks[i] = tick < 0 ? draw()%WF_TICKS : (unsigned)tick;
        stamp dt[2];
        for (unsigned k = 0; k < 2; ++k) {
            unsigned m = (k+r)%2;
            stamp start = begin();
            for (unsigned i = 0; i < STEPS; i += block) {
                const uint64_t *b = ref[bank(mode,r,i,block)];
                if (m) {
                    if (mode == REBUILD) OK(wf_compile(&plan,b,BIAS));
                    if (mode == RETARGET) OK(wf_retarget(&plan,b));
                    for (unsigned j = i; j < i+block; ++j)
                        OK(wf_step(&plan,q[j],ticks[j],out[m]+j));
                } else {
                    if (mode != PREPARED) OK(wf_clock_init(&fixed,b,BIAS));
                    for (unsigned j = i; j < i+block; ++j)
                        OK(wf_clock_step(&fixed,q[j],ticks[j],out[m]+j));
                }
            }
            dt[m] = elapsed(start);
        }
        CHECK(!memcmp(out[0],out[1],sizeof out[0]));
        if (r) report(dt,2,STEPS);
    }
}

/* Different, out-of-order ticks of the same query. Both return the
 * requested copies. The clock also pays to construct its scratch trace. */
static void many(unsigned count) {
    static sg_step out[2][REPEAT*WF_TICKS], scratch[WF_TICKS];
    unsigned ticks[REPEAT][WF_TICKS];
    OK(wf_compile(&plan,ref[0],BIAS));
    OK(wf_clock_init(&fixed,ref[0],BIAS));
    printf("reuse %u ns/query: save_and_read jumps\n",count);
    for (unsigned r = 0; r <= ROUNDS; ++r) {
        generate(PREPARED,r,REPEAT,REPEAT);
        for (unsigned i = 0; i < REPEAT; ++i) {
            unsigned offset = draw()%WF_TICKS;
            for (unsigned k = 0; k < count; ++k) ticks[i][k] = (137*k+offset)%WF_TICKS;
        }
        stamp dt[2];
        for (unsigned k = 0; k < 2; ++k) {
            unsigned m = (k+r)%2;
            stamp start = begin();
            for (unsigned i = 0; i < REPEAT; ++i) {
                sg_step *dest = out[m]+i*count;
                if (m) {
                    for (unsigned j = 0; j < count; ++j) OK(wf_step(&plan,q[i],ticks[i][j],dest+j));
                } else {
                    OK(wf_clock_trace(&fixed,q[i],scratch));
                    for (unsigned j = 0; j < count; ++j) dest[j] = scratch[ticks[i][j]];
                }
            }
            dt[m] = elapsed(start);
        }
        CHECK(!memcmp(out[0],out[1],REPEAT*count*sizeof(sg_step)));
        if (r) report(dt,2,REPEAT);
    }
}

int main(int argc, char **argv) {
    CHECK(argc == 1 || (argc == 2 && (argv[1][0] == '1' || argv[1][0] == '2') && !argv[1][1]));
    if (argc == 2) seed += argv[1][0]-'0';
    printf("warmup + %u rounds, seed %016" PRIx64 ", Hamming table %zu bytes, wavefront plan %zu bytes\n",
           ROUNDS,seed,sizeof(distances),sizeof plan);
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        uint64_t base = UINT64_C(0xd6e8feb86659fd93);
        unsigned r = (56+j)%64;
        ref[0][j] = (base << r) | (base >> ((64-r)%64));
        for (unsigned i = 1; i < BANKS; ++i) ref[i][j] = draw();
    }
    flags(PREPARED,FLAGS);
    const unsigned blocks[] = {1,64,1024,16384};
    for (unsigned i = 0; i < sizeof blocks/sizeof blocks[0]; ++i) {
        flags(RETARGET,blocks[i]);
        flags(REBUILD,blocks[i]);
    }
    snapshots(PREPARED,STEPS,0);
    snapshots(PREPARED,STEPS,7);
    snapshots(PREPARED,STEPS,199);
    snapshots(PREPARED,STEPS,-1);
    for (unsigned n = 1; n <= 64; n *= 4) {
        snapshots(RETARGET,n,-1);
        snapshots(REBUILD,n,-1);
    }
    const unsigned requests[] = {1,16,64,128,200};
    for (unsigned i = 0; i < sizeof requests/sizeof requests[0]; ++i) many(requests[i]);
    puts("all masks and snapshots agree");
    return 0;
}
