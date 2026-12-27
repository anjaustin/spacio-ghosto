#include "wavefront.h"
#include <string.h>
#if defined(__aarch64__) && !defined(__AARCH64EB__) && !defined(WF_PORTABLE)
#include <arm_neon.h>
#define WF_NEON 1
#else
#define WF_NEON 0
#endif

static const uint64_t ones = UINT64_C(0x0101010101010101);

/* Local time u = tick - strip delay - (x+y-1). The side input at the
 * end of symbol i subtracts twice its lowest set bit. See native_wavefront.md.
 * The fixed cost also includes one visit per started symbol. */
static unsigned clamp(int n) { return n < 0 ? 0 : n > 64 ? 64 : (unsigned)n; }

static unsigned fixed(int u, const unsigned *side) {
    return (u < 0 ? 0 : clamp(u/3+1)) + side[clamp((u+1)/3)];
}

/* The left column above the entry subtracts one at every third slot. */
static unsigned left(int t) {
    unsigned field = 0;
    for (int y = 2; y < 8; ++y) {
        int u = t-(y-1);
        unsigned value = -clamp((u+1)/3);
        field |= ((value >> (y-2)) & 1) << (2*y);
    }
    return field;
}

/* In addition to the fixed left column, track both entry switches and
 * what they have sent to the first meeting site at this tick. */
static wf_strip other(int t, unsigned a, unsigned b) {
    unsigned visits = 0, bits = 4, to_meeting = 0;
    if (t >= 0 && t < 192) {
        unsigned phase = t%3;
        visits = ((phase == a || phase == 2) << 1) | ((phase == b || phase == 2) << 2);
        if (phase != 2) {
            bits = ((phase >= a) << 1) | ((phase < b) << 2);
            to_meeting = !!visits << 3;
        }
    }
    unsigned now = left(t);
    return (wf_strip){visits | (left(t-1) ^ now), bits | now, to_meeting | (now ^ left(t+1))};
}

static void frames(wf_plan *plan) {
    unsigned side[65] = {0};
    for (unsigned i = 0; i < 64; ++i) side[i+1] = side[i] + 2*(i & -i);
    for (unsigned b = 0; b < 128; ++b) {
        unsigned field = 0;
        for (unsigned y = 0; y < 7; ++y) field |= ((b >> y) & 1) << (2*y+3);
        plan->spread[b] = field;
    }
    for (int t = -1; t < WF_TICKS; ++t) {
        wf_frame *f = &plan->frame[t+1];
        /* Eight consecutive local times t-8..t-1. Offset by nine before
         * division so that first is floor((t-8)/3) even during startup. */
        f->first = (t+1)/3-3;
        f->phase = (t+1)%3;
        f->current = (f->phase+8)/3;
        f->prefix = f->first <= 0 ? 0 : (UINT64_C(1) << f->first)-1;
        f->base = 0;
        for (unsigned k = 0; k < 8; ++k) {
            unsigned v = (plan->bias + 1 - fixed(t-8+(int)k, side)) & 127;
            f->base |= (uint64_t)(128+v) << (8*k);
        }
        for (unsigned i = 0; i < 4; ++i) f->other[i] = other(t, i & 1, i >> 1);
    }
    /* Each byte subtracts the disagreements since first. A 11 pair has
     * no visit in slot zero: undo its provisional first subtraction.
     * Adding one to both operands keeps the correction nonnegative. */
    for (unsigned r = 0; r < 3; ++r) for (unsigned x = 0; x < 16; ++x)
        for (unsigned y = 0; y < 16; ++y) {
            uint64_t d = 0;
            for (unsigned k = 0; k < 8; ++k) {
                unsigned pos = r+k, through = (pos+2)/3;
                unsigned n = __builtin_popcount((x^y) & ((1u << through)-1));
                unsigned late = pos%3 == 0 && ((x & y) >> (pos/3) & 1);
                plan->by_time[r][x][k][y] = 1+n-late;
                d |= (uint64_t)(1+n-late) << (8*k);
            }
            plan->adjust[r][x][y] = d;
        }
}

sg_error wf_retarget(wf_plan *plan, const uint64_t ref[WF_STRIPS]) {
    if (!plan || !ref) return SG_INVALID;
    memmove(plan->ref, ref, sizeof plan->ref);
    memset(plan->column[0], 0, 16);
    memset(plan->column[9], 0, 16);
    for (unsigned i = 0; i < 8; ++i) {
        uint8_t (*row)[16] = plan->score[i];
        uint8_t pattern[16];
        for (unsigned j = 0; j < 16; ++j) {
            plan->column[i+1][j] = plan->ref[j+1] >> (8*i);
            pattern[j] = plan->ref[j/2+8*(j%2)] >> (8*i);
            row[0][j] = 8-__builtin_popcount(pattern[j]);
        }
        unsigned last = (uint8_t)(plan->ref[16] >> (8*i));
        plan->last[i][0] = 8-__builtin_popcount(last);
        /* Turning on one new query bit adds one merger for templates
         * with that bit set, and removes one for the rest. Double the
         * populated part of this table at every step. */
        for (unsigned k = 1; k < 256; k *= 2) {
            int8_t delta[16];
            for (unsigned j = 0; j < 16; ++j) delta[j] = pattern[j] & k ? 1 : -1;
            for (unsigned x = 0; x < k; ++x) {
                for (unsigned j = 0; j < 16; ++j)
                    row[x+k][j] = row[x][j] + delta[j];
                plan->last[i][x+k] = plan->last[i][x] + (last & k ? 1 : -1);
            }
        }
    }
    return SG_OK;
}

sg_error wf_compile(wf_plan *plan, const uint64_t ref[WF_STRIPS], unsigned bias) {
    if (bias > 127) return SG_INVALID;
    sg_error rc = wf_retarget(plan, ref);
    if (rc) return rc;
    plan->bias = bias;
    frames(plan);
    return SG_OK;
}

static inline unsigned first16(const wf_plan *p, uint64_t q) {
#if WF_NEON
    uint8x16_t sum = vdupq_n_u8(p->bias);
    for (unsigned i = 0; i < 8; ++i)
        sum = vaddq_u8(sum, vld1q_u8(p->score[i][(uint8_t)(q >> (8*i))]));
    uint8x16_t flags = vtstq_u8(sum, vdupq_n_u8(64));
    uint8x16_t weight = {1,1,2,2,4,4,8,8,16,16,32,32,64,64,128,128};
    return vaddvq_u16(vreinterpretq_u16_u8(vandq_u8(flags, weight)));
#else
    unsigned sum[16] = {0}, mask = 0;
    for (unsigned i = 0; i < 8; ++i) {
        const uint8_t *row = p->score[i][(uint8_t)(q >> (8*i))];
        for (unsigned j = 0; j < 16; ++j) sum[j] += row[j];
    }
    for (unsigned j = 0; j < 16; ++j)
        mask |= ((sum[j]+p->bias) >> 6 & 1) << (j/2+8*(j%2));
    return mask;
#endif
}

unsigned wf_flags(const wf_plan *p, uint64_t q) {
    unsigned last = p->bias + __builtin_popcountll(~(q ^ p->ref[16]));
    return first16(p, q) | ((last & 64) << 10);
}

unsigned wf_table_flags(const wf_plan *p, uint64_t q) {
    unsigned last = p->bias;
    for (unsigned i = 0; i < 8; ++i) last += p->last[i][(uint8_t)(q >> (8*i))];
    return first16(p, q) | ((last & 64) << 10);
}

void wf_batch(const wf_plan *p, const uint64_t *queries, size_t n, unsigned *out) {
    for (size_t i = 0; i < n; ++i) out[i] = wf_flags(p, queries[i]);
}

void wf_table_batch(const wf_plan *p, const uint64_t *queries, size_t n, unsigned *out) {
    for (size_t i = 0; i < n; ++i) out[i] = wf_table_flags(p, queries[i]);
}

static inline unsigned nibble(uint64_t x, int first) {
    return (first < 0 ? x << -first : x >> first) & 15;
}

/* Each selected byte contributes a different power of two. */
static inline unsigned diagonal(uint64_t x, uint64_t mask) {
    return ((x & mask) * ones) >> 56;
}

static inline wf_strip strip(const wf_plan *p, uint64_t q, uint64_t ref, const wf_frame *f) {
    unsigned a = nibble(q, f->first), b = nibble(ref, f->first);
    unsigned early = __builtin_popcountll((q ^ ref) & f->prefix);
    /* The high guard bit in every byte prevents borrowing across
     * bytes. All eight counter states are now available at once. */
    uint64_t v = f->base - early*ones - p->adjust[f->phase][a][b];
    unsigned prev = diagonal(v, UINT64_C(0x0001020408102040));
    unsigned now = diagonal(v, UINT64_C(0x0102040810204000));
    unsigned next = diagonal(v, UINT64_C(0x0204081020400000));
    /* Bit zero of pending comes directly from the entry switches. */
    const wf_strip *rest = &f->other[((a >> f->current) & 1) | (((b >> f->current) & 1) << 1)];
    return (wf_strip){rest->active | p->spread[prev ^ now], rest->bits | p->spread[now],
                      rest->pending | p->spread[(now ^ next) & 126]};
}

sg_error wf_step_words(const wf_plan *p, uint64_t q, unsigned tick, sg_step *out) {
    if (!p || !out || tick >= WF_TICKS) return SG_INVALID;
    *out = (sg_step){0};
    for (unsigned j = 0; j < WF_STRIPS; ++j) {
        wf_strip s = strip(p, q, p->ref[j], &p->frame[tick+(j == 0)]);
        unsigned shift = (j%4)*16;
        out->active.w[j/4] |= (uint64_t)s.active << shift;
        out->bits.w[j/4] |= (uint64_t)s.bits << shift;
        out->pending.w[j/4] |= (uint64_t)s.pending << shift;
    }
    return SG_OK;
}

#if WF_NEON
/* Squaring a polynomial over GF(2) moves coefficient i to 2*i. Shift
 * three more places to occupy just sites 3,5,...,15 in each strip. */
static inline uint16x8_t spread(uint8x8_t x) {
    poly8x8_t a = vreinterpret_p8_u8(x);
    return vshlq_n_u16(vreinterpretq_u16_p16(vmull_p8(a,a)), 3);
}

static inline void plane(sg_plane *out, uint16_t first, uint8x16_t right,
                         uint8x16_t select, uint16_t zero, uint16_t one) {
    /* Only the low byte of the other switches varies with the template. */
    uint8x16_t low = vbslq_u8(select, vdupq_n_u8(one), vdupq_n_u8(zero));
    uint8x16_t high = vdupq_n_u8(zero >> 8);
    uint16x8_t a = vorrq_u16(spread(vget_low_u8(right)), vreinterpretq_u16_u8(vzip1q_u8(low,high)));
    uint16x8_t b = vorrq_u16(spread(vget_high_u8(right)), vreinterpretq_u16_u8(vzip2q_u8(low,high)));
    out->w[0] = first;
    out->w[4] = 0;
    out->w[5] = 0;
    memcpy((uint8_t *)out+2, &a, sizeof a);
    memcpy((uint8_t *)out+18, &b, sizeof b);
}
#endif

sg_error wf_step(const wf_plan *p, uint64_t q, unsigned tick, sg_step *out) {
#if WF_NEON
    if (!p || !out || tick >= WF_TICKS) return SG_INVALID;
    wf_strip first = strip(p, q, p->ref[0], &p->frame[tick+1]);
    const wf_frame *f = &p->frame[tick];
    /* The other strips all have the same delay. Count their earlier
     * disagreements in parallel, then index eight 16-entry byte tables
     * with the four template bits near the requested tick. */
    uint8x16_t counts[8];
    for (unsigned i = 0; i < 8; ++i) {
        uint64x2_t diff = veorq_u64(vld1q_u64(p->ref+1+2*i), vdupq_n_u64(q));
        counts[i] = vcntq_u8(vreinterpretq_u8_u64(vandq_u64(diff,vdupq_n_u64(f->prefix))));
    }
    for (unsigned n = 4; n; n >>= 1) for (unsigned i = 0; i < n; ++i)
        counts[i] = vpaddq_u8(counts[2*i],counts[2*i+1]);
    unsigned a = nibble(q, f->first), index = (f->first+8)/8;
    int offset = (f->first+8)%8;
    uint8x16_t lo = vshlq_u8(vld1q_u8(p->column[index]), vdupq_n_s8(-offset));
    uint8x16_t hi = vshlq_u8(vld1q_u8(p->column[index+1]), vdupq_n_s8(8-offset));
    uint8x16_t b = vandq_u8(vorrq_u8(lo,hi),vdupq_n_u8(15));
    uint8x16_t prev = vdupq_n_u8(0), now = prev, next = prev;
    for (unsigned k = 0; k < 8; ++k) {
        uint8x16_t table = vld1q_u8(p->by_time[f->phase][a][k]);
        uint8x16_t cost = vaddq_u8(counts[0], vqtbl1q_u8(table,b));
        uint8x16_t v = vsubq_u8(vdupq_n_u8(f->base >> (8*k)), cost);
        prev = vbslq_u8(vdupq_n_u8(64 >> k), v, prev);
        now = vbslq_u8(vdupq_n_u8(128 >> k), v, now);
        next = vbslq_u8(vdupq_n_u8(256 >> k), v, next);
    }
    uint8x16_t select = vtstq_u8(b, vdupq_n_u8(1 << f->current));
    const wf_strip *s = &f->other[(a >> f->current) & 1];
    plane(&out->active, first.active, veorq_u8(prev,now), select, s[0].active, s[2].active);
    plane(&out->bits, first.bits, now, select, s[0].bits, s[2].bits);
    uint8x16_t pending = vandq_u8(veorq_u8(now,next),vdupq_n_u8(126));
    plane(&out->pending, first.pending, pending, select, s[0].pending, s[2].pending);
    return SG_OK;
#else
    return wf_step_words(p, q, tick, out);
#endif
}

sg_error wf_clock_init(wf_clock *c, const uint64_t ref[WF_STRIPS], unsigned bias) {
    if (!c || !ref || bias > 127) return SG_INVALID;
    memset(c, 0, sizeof *c);
    c->initial = 4;
    for (unsigned y = 1; y < 8; ++y) c->initial |= ((bias >> (y-1)) & 1) << (2*y+1);
    for (unsigned j = 0; j < WF_STRIPS; ++j) for (unsigned i = 0; i < 64; ++i) {
        unsigned t = 3*i+(j != 0);
        c->drive[t+((ref[j] >> i) & 1)][j] = 4;
        c->drive[t+2][j] = 6;
    }
    return SG_OK;
}

static inline void store(sg_plane *plane, const uint16_t *v) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    memcpy(plane->w, v, WF_STRIPS*sizeof *v);
    memset((uint8_t *)plane+WF_STRIPS*sizeof *v, 0, sizeof *plane-WF_STRIPS*sizeof *v);
#else
    *plane = (sg_plane){{0}};
    for (unsigned j = 0; j < WF_STRIPS; ++j)
        plane->w[j/4] |= (uint64_t)v[j] << (16*(j%4));
#endif
}

/* Each 16-bit lane holds a rectangle. Deliver copies directly, writing
 * either all steps or just the last requested step. */
static inline void replay(const wf_clock *c, uint64_t q, unsigned stop, bool all, sg_step *out) {
    uint16_t a[WF_STRIPS], bits[WF_STRIPS], pending[WF_STRIPS] = {0}, copy = 0;
    for (unsigned j = 0; j < WF_STRIPS; ++j) bits[j] = c->initial;
    for (unsigned t = 0; t <= stop; ++t) {
        uint16_t input = t < 192 && t%3 == ((q >> (t/3)) & 1) ? 2 : 0;
        for (unsigned j = 0; j < WF_STRIPS; ++j) {
            a[j] = pending[j] | c->drive[t][j] | (j ? copy : input);
            pending[j] = ((a[j] & ~bits[j]) << 2) | ((a[j] & bits[j] & 0x5555) << 1);
            bits[j] ^= a[j];
        }
        copy = input;
        if (all) {
            store(&out[t].active,a);
            store(&out[t].bits,bits);
            store(&out[t].pending,pending);
        }
    }
    if (!all) {
        store(&out->active,a);
        store(&out->bits,bits);
        store(&out->pending,pending);
    }
}

sg_error wf_clock_step(const wf_clock *c, uint64_t q, unsigned tick, sg_step *out) {
    if (!c || !out || tick >= WF_TICKS) return SG_INVALID;
    replay(c,q,tick,false,out);
    return SG_OK;
}

sg_error wf_clock_trace(const wf_clock *c, uint64_t q, sg_step out[WF_TICKS]) {
    if (!c || !out) return SG_INVALID;
    replay(c,q,WF_TICKS-1,true,out);
    return SG_OK;
}
