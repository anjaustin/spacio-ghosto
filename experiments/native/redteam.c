/* Independent clocks for the two shortcuts. See journal/native_redteam.md.
 * No prefix XOR, diagonal arithmetic, phase table or runtime edge masks in
 * the reference transitions. */
#include "check.h"
#include "temporal.h"
#include "wavefront.h"

/* A 1 x 2 has two injection ports. At time t each can be idle, driven,
 * or sample either site at any earlier time. Local traffic goes only from
 * site 0 to site 1. Enumerate the entire four-tick program space. */
enum { LENGTH = 4 };
typedef unsigned schedule[LENGTH][2];

static sg_error column(schedule src, unsigned bits, bool record, sg_step *steps) {
    unsigned pending = 0;
    bool frozen = false;
    for (unsigned t = 0; t < LENGTH; ++t) {
        unsigned a = 0;
        for (unsigned s = 0; s < 2; ++s) {
            unsigned n = src[t][s];
            if (n == 1 || (n >= 2 && has(&steps[n/2-1].active, n%2))) a |= 1u << s;
        }
        if (a & pending) return SG_COLLISION;
        a |= pending;
        if (record && (a & bits & 2)) frozen = true;
        pending = (a & 1) && !(bits & 1) ? 2 : 0;
        bits ^= a;
        steps[t] = (sg_step){ {{a}}, {{bits}}, {{pending}} };
    }
    return frozen ? SG_FROZEN : pending ? SG_PENDING : SG_OK;
}

/* Try every partition, including cuts that the greedy rule would skip. */
static unsigned optimum(schedule src) {
    unsigned best = LENGTH;
    for (unsigned mask = 0; mask < (1u << (LENGTH-1)); ++mask) {
        bool legal = true;
        for (unsigned t = 1; t < LENGTH; ++t) for (unsigned s = 0; s < 2; ++s) {
            unsigned n = src[t][s];
            if (n < 2 || n%2 < s) continue;
            unsigned sample = n/2-1;
            if (!(mask & ((1u << t)-(1u << sample)))) legal = false;
        }
        unsigned size = 1+__builtin_popcount(mask);
        if (legal && size < best) best = size;
    }
    return best;
}

static time_plan packed_plan;
static time_trace history;
static sg_runtime *scalar;
static sg_program *program;

static void feedback(void) {
    unsigned programs = 1, counts[SG_PENDING+1] = {0}, windows[LENGTH+1] = {0};
    for (unsigned t = 0; t < LENGTH; ++t) programs *= (2+2*t)*(2+2*t);
    for (unsigned code = 0; code < programs; ++code) {
        OK(sg_program_reset(program, LENGTH));
        OK(sg_grid(program, 1, 2));
        unsigned value = code;
        schedule src;
        for (unsigned t = 0; t < LENGTH; ++t) for (unsigned s = 0; s < 2; ++s) {
            unsigned n = src[t][s] = value % (2+2*t);
            value /= 2+2*t;
            if (n == 1) OK(sg_drive(program, t, s));
            if (n >= 2) OK(sg_wire(program, n/2-1, n%2, t, s));
        }
        unsigned best = optimum(src);
        ++windows[best];
        for (unsigned guard = 0; guard <= 1; ++guard) {
            if (guard) OK(sg_record(program, 1));
            OK(time_compile(&packed_plan, program));
            CHECK(packed_plan.windows == best);
            for (unsigned b = 0; b < 4; ++b) {
                sg_step want[LENGTH], actual[LENGTH];
                sg_plane initial = {{b}}, end = {{99}};
                sg_error e = column(src, b, guard, want);
                ++counts[e];
                CHECK(sg_execute(scalar,program,&initial,actual,LENGTH,NULL) == e);
                CHECK(time_run(&packed_plan,&initial,NULL,0,&end,&history) == e);
                if (e) {
                    CHECK(end.w[0] == 99);
                    continue;
                }
                CHECK(!memcmp(actual,want,sizeof want));
                time_unpack(&packed_plan,&history,actual);
                CHECK(!memcmp(actual,want,sizeof want));
                CHECK(!memcmp(&end,&want[LENGTH-1].bits,sizeof end));
            }
        }
    }
    printf("feedback: %u programs, minimum windows 1..4: %u %u %u %u\n",
           programs,windows[1],windows[2],windows[3],windows[4]);
    printf("feedback: %u accepted, %u collisions, %u protected, %u undrained\n",
           counts[SG_OK],counts[SG_COLLISION],counts[SG_FROZEN],counts[SG_PENDING]);
}

/* Route one occupied site at a time from its coordinates. The only state
 * needed at a symbol boundary is the switch field and local arrivals. */
typedef struct { unsigned bits, pending; } state;

static state start(unsigned bias) {
    state s = {4,0};
    for (unsigned y = 1; y <= 7; ++y)
        if (bias & (1u << (y-1))) s.bits |= 1u << (2*y+1);
    return s;
}

static unsigned advance(state *s, unsigned drive) {
    CHECK(!(s->pending & drive));
    unsigned active = drive | s->pending;
    s->pending = 0;
    for (unsigned u = active; u; u &= u-1) {
        unsigned site = __builtin_ctz(u), x = site%2, y = site/2;
        if (s->bits & (1u << site)) ++x;
        else ++y;
        if (x < 2 && y < 8) s->pending |= 1u << (2*y+x);
    }
    s->bits ^= active;
    return active;
}

static unsigned launch(unsigned pair, unsigned phase) {
    if (phase == 2) return 6;
    return ((pair%2 == phase) ? 2 : 0) | ((pair/2 == phase) ? 4 : 0);
}

static unsigned different(unsigned pair) {
    return pair == 1 || pair == 2;
}

/* At the start of symbol i group all histories by the last two pairs
 * (zero-padded at startup) and bias minus all older disagreements mod 128.
 * A class must have ONE actual (bits,pending) state. Extend every reachable
 * class by every pair and check every coalescence, including across biases. */
static void induction(void) {
    enum { KEYS = 128*16 };
    state current[KEYS] = {{0}};
    for (unsigned b = 0; b < 128; ++b) current[16*b] = start(b);
    unsigned transitions = 0, joins = 0;
    for (unsigned i = 0; i < 64; ++i) {
        state next[KEYS] = {{0}};
        for (unsigned k = 0; k < KEYS; ++k) {
            if (!current[k].bits) continue; /* site 2 is one between symbols */
            unsigned residue = (k/16 + 128 - different(k%16/4))%128;
            for (unsigned pair = 0; pair < 4; ++pair) {
                state s = current[k];
                for (unsigned phase = 0; phase < 3; ++phase) advance(&s,launch(pair,phase));
                CHECK((s.bits & 6) == 4);
                state *dst = &next[16*residue + 4*(k%4) + pair];
                if (dst->bits) {
                    CHECK(dst->bits == s.bits && dst->pending == s.pending);
                    ++joins;
                }
                *dst = s;
                ++transitions;
            }
        }
        memcpy(current,next,sizeof next);
    }
    for (unsigned k = 0; k < KEYS; ++k) {
        state s = current[k];
        CHECK(s.bits);
        for (unsigned t = 192; t <= 198; ++t) advance(&s,0);
        unsigned value = (k/16+64-different(k%16/4)-different(k%4))%128;
        CHECK(!s.pending && s.bits == start(value).bits);
    }
    printf("strip induction: %u extensions, %u matching joins, %u drained classes\n",
           transitions,joins,KEYS);
}

static wf_plan jump;
static wf_clock sequential;
static sg_step expected[WF_TICKS], actual[WF_TICKS];

/* Construct an ordinary program with actual links. The separate clock
 * below instead drives each strip from its own two input words. */
static sg_plane prepare(const uint64_t *ref, unsigned bias, bool retarget) {
    OK(sg_program_reset(program,WF_TICKS));
    sg_plane initial = {{0}};
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        OK(sg_grid(program,2,8));
        unsigned off = 16*j, delay = !!j;
        initial.w[j/4] |= (uint64_t)start(bias).bits << (off%64);
        for (unsigned t = 0; t < 192; ++t) {
            if (t%3 == 2) OK(sg_drive(program,t+delay,off+1));
            else if (j) OK(sg_wire(program,t,1,t+1,off+1));
            if (t%3 == 2 || t%3 == (ref[j] >> (t/3) & 1))
                OK(sg_drive(program,t+delay,off+2));
        }
    }
    CHECK(program->wires == SG_WIRES);
    OK(time_compile(&packed_plan,program));
    if (retarget) OK(wf_retarget(&jump,ref));
    else OK(wf_compile(&jump,ref,bias));
    OK(wf_clock_init(&sequential,ref,bias));
    return initial;
}

static unsigned simulate(const uint64_t *ref, unsigned bias, uint64_t q) {
    memset(expected,0,sizeof expected);
    unsigned mask = 0;
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        state s = start(bias);
        for (int t = 0; t < WF_TICKS; ++t) {
            int u = t - (j != 0);
            unsigned drive = 0;
            if (0 <= u && u < 192) {
                unsigned pair = ((q >> (u/3)) & 1) + 2*((ref[j] >> (u/3)) & 1);
                drive = launch(pair,u%3);
            }
            unsigned active = advance(&s,drive);
            unsigned n = (j%4)*16;
            expected[t].active.w[j/4] |= (uint64_t)active << n;
            expected[t].bits.w[j/4] |= (uint64_t)s.bits << n;
            expected[t].pending.w[j/4] |= (uint64_t)s.pending << n;
        }
        unsigned d = __builtin_popcountll(q ^ ref[j]);
        CHECK(!s.pending && s.bits == start((bias+64-d)%128).bits);
        mask |= (s.bits >> 15) << j;
    }
    return mask;
}

static void compare(sg_plane initial, const uint64_t *ref, unsigned bias, uint64_t q) {
    unsigned mask = simulate(ref,bias,q);
    CHECK(wf_flags(&jump,q) == mask && wf_table_flags(&jump,q) == mask);
    OK(wf_clock_trace(&sequential,q,actual));
    CHECK(!memcmp(expected,actual,sizeof actual));
    for (unsigned t = 0; t < WF_TICKS; ++t) {
        sg_step a, b;
        OK(wf_step_words(&jump,q,t,&a));
        OK(wf_step(&jump,q,t,&b));
        if (memcmp(&a,&expected[t],sizeof a) || memcmp(&b,&expected[t],sizeof b)) {
            fprintf(stderr,"bias %u tick %u query %016" PRIx64 " ref0 %016" PRIx64 "\n",
                    bias,t,q,ref[0]);
            exit(1);
        }
    }
    sg_program *copy = &scalar->program;
    *copy = *program;
    time_input extra = {1,{0}};
    for (unsigned i = 0; i < 64; ++i) {
        unsigned t = 3*i + ((q >> i) & 1);
        OK(sg_drive(copy,t,1));
        extra.ticks[t/64] |= bit(t);
    }
    sg_stats stats;
    OK(sg_execute(scalar,copy,&initial,actual,WF_TICKS,&stats));
    CHECK(stats.scheduled == 2048 && stats.fired == 1024);
    CHECK(!memcmp(expected,actual,sizeof actual));
    OK(time_run(&packed_plan,&initial,&extra,1,NULL,&history));
    time_unpack(&packed_plan,&history,actual);
    CHECK(!memcmp(expected,actual,sizeof actual));
}

static void alignments(void) {
    uint64_t ref[WF_STRIPS];
    unsigned periodic = 0, distances = 0;
    for (unsigned b = 0; b < 128; ++b) {
        /* In any four adjacent positions a repeated nibble is a permutation
         * of its four bits. Vary both words, including every delayed lane. */
        for (unsigned r = 0; r < 16; ++r) {
            for (unsigned j = 0; j < WF_STRIPS; ++j)
                ref[j] = ((r+j)%16)*UINT64_C(0x1111111111111111);
            sg_plane initial = prepare(ref,b,r != 0);
            for (unsigned x = 0; x < 16; ++x) {
                compare(initial,ref,b,x*UINT64_C(0x1111111111111111));
                ++periodic;
            }
        }
        /* All 65 distances, all biases, all strips tied, including the
         * exact match at 64 and the wrap at distance 63 for bias 127. */
        memset(ref,0,sizeof ref);
        sg_plane initial = prepare(ref,b,true);
        uint64_t q = 0;
        for (unsigned d = 0; d <= 64; ++d) {
            compare(initial,ref,b,q);
            unsigned hit = b < 64 ? d <= b : d > b-64;
            CHECK(wf_flags(&jump,q) == (hit ? 0x1ffffu : 0));
            q = 2*q+1;
            ++distances;
        }
    }
    printf("alignment: %u periodic pairs and biases, %u distances and biases, %u full steps\n",
           periodic,distances,(periodic+distances)*WF_TICKS);
}

static void controls(void) {
    uint64_t ref[WF_STRIPS] = {0};
    sg_plane initial = prepare(ref,2,false);
    unsigned inputs[] = {1,2,17};
    unsigned first[] = {0x96,0x96,0x94}, delayed[] = {0xa6,0x80a6,0xa6};
    for (unsigned k = 0; k < 3; ++k) {
        compare(initial,ref,2,inputs[k]);
        CHECK((expected[12].active.w[0] & 65535) == first[k]);
        CHECK((expected[12].active.w[0] >> 16 & 65535) == delayed[k]);
    }
    puts("tick 12, queries 1/2/17: first strip active 0096/0096/0094, delayed 00a6/80a6/00a6");

    /* Queries 1 and 2 even have the same whole settled field. */
    compare(initial,ref,2,2);
    const sg_program *loaded = &scalar->program;
    actual[12].pending.w[0] ^= 1;
    OK(sg_audit(loaded,&initial,actual,NULL));
    CHECK(memcmp(expected,actual,sizeof actual));
    actual[12].pending.w[0] ^= 1;
    actual[12].bits.w[0] ^= 1;
    CHECK(sg_audit(loaded,&initial,actual,NULL) == SG_MISMATCH);
    actual[12].bits.w[0] ^= 1;
    actual[199].pending.w[0] ^= 1;
    CHECK(sg_audit(loaded,&initial,actual,NULL) == SG_PENDING);
    OK(wf_clock_trace(&sequential,1,actual));
    OK(sg_audit(loaded,&initial,actual,NULL));
    CHECK(!memcmp(expected+199,actual+199,sizeof *actual));
    CHECK(memcmp(expected,actual,sizeof actual));
    puts("common audit rejects wrong flips and failed drain; full comparison catches wrong query with identical end and wrong intermediate pending");
}

int main(void) {
    OK(sg_open(&scalar,SG_SCALAR));
    program = sg_program_new(LENGTH);
    CHECK(program);
    feedback();
    induction();
    alignments();
    controls();
    sg_program_free(program);
    sg_close(scalar);
    return 0;
}
