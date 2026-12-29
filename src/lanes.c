#include "internal.h"
#ifdef __aarch64__
#include <arm_neon.h>
#endif

/* Many runs of one program in one pass. Where a pulse can be depends on the
 * program alone, so each tick visits only those sites, and at each a vector
 * holds one bit per run: the runs with a pulse there, or with the switch set. */

typedef char lane_layout[SG_LANES == 128 && sizeof(sg_error) == 4 ? 1 : -1];

static inline unsigned in_lane(const sg_lanes *x, unsigned lane) {
    return (unsigned)(x->w[lane / 64] >> lane % 64) & 1;
}

/* The independent path: each run is an ordinary sg_execute of a copy of the
 * program that also drives the inputs of its lane. */
static void one_by_one(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                       unsigned lanes, const sg_point *in, size_t nin, sg_point *taps,
                       size_t ntaps, sg_plane *final, sg_error *status) {
    sg_program *q = &rt->program;
    memmove(q, p, sizeof *q);
    for (size_t i = 0; i < ntaps; ++i) taps[i].lanes = (sg_lanes){{0}};
    for (unsigned lane = 0; lane < lanes; ++lane) {
        for (size_t i = 0; i < nin; ++i)
            if (in_lane(&in[i].lanes, lane)) put(&q->drive[in[i].tick], in[i].site);
        status[lane] = sg_execute(rt, q, initial+lane, rt->trace, SG_TICKS, NULL);
        for (size_t i = 0; i < ntaps; ++i)
            if (!status[lane] && has(&rt->trace[taps[i].tick].active, taps[i].site))
                taps[i].lanes.w[lane / 64] |= bit(lane);
        if (final) final[lane] = status[lane] ? (sg_plane){{0}} : rt->trace[p->ticks-1].bits;
        for (size_t i = 0; i < nin; ++i) clear_bit(&q->drive[in[i].tick], in[i].site);
    }
}

#ifdef __aarch64__
typedef uint64x2_t lane;

static inline lane all(unsigned on) { return vdupq_n_u64(-(uint64_t)on); }

/* Rows are 64 runs and columns 64 sites, or the reverse: at each scale,
 * swap the two blocks off the diagonal. Each half of a vector is a matrix
 * of its own, so one call turns 128 runs. */
static void transpose(lane *a) {
    uint64_t m = UINT64_C(0x00000000ffffffff);
    for (unsigned j = 32; j; j >>= 1, m ^= m << j) {
        const int64x2_t up = vdupq_n_s64(j), down = vnegq_s64(up);
        const lane mask = vdupq_n_u64(m);
        for (unsigned k = 0; k < 64; k = ((k | j) + 1) & ~j) {
            lane t = vandq_u64(veorq_u64(vshlq_u64(a[k], down), a[k | j]), mask);
            a[k | j] = veorq_u64(a[k | j], t);
            a[k] = veorq_u64(a[k], vshlq_u64(t, up));
        }
    }
}

/* Every site that a pulse at one of these can move to, whichever way its
 * switch points: the shifts of the single-run router, without the switches. */
static inline sg_plane spread(const sg_program *p, const sg_plane *from) {
    sg_plane next;
    lane carry = vdupq_n_u64(0);
    for (unsigned i = 0; i < SG_WORDS; i += 2) {
        lane x = vld1q_u64(from->w+i);
        lane s1 = vandq_u64(x, vorrq_u64(vld1q_u64(p->east.w+i), vld1q_u64(p->north[0].w+i)));
        lane s2 = vandq_u64(x, vld1q_u64(p->north[1].w+i));
        lane s3 = vandq_u64(x, vld1q_u64(p->north[2].w+i));
        lane s6 = vandq_u64(x, vld1q_u64(p->north[3].w+i));
        lane lo = vorrq_u64(vorrq_u64(vshlq_n_u64(s1, 1), vshlq_n_u64(s2, 2)),
                            vorrq_u64(vshlq_n_u64(s3, 3), vshlq_n_u64(s6, 6)));
        lane hi = vorrq_u64(vorrq_u64(vshrq_n_u64(s1, 63), vshrq_n_u64(s2, 62)),
                            vorrq_u64(vshrq_n_u64(s3, 61), vshrq_n_u64(s6, 58)));
        vst1q_u64(next.w+i, vorrq_u64(lo, vextq_u64(carry, hi, 1)));
        carry = hi;
    }
    return next;
}

/* Word k of runs i and i+64. A run past the last one starts empty. */
static inline lane row(const sg_plane *x, unsigned lanes, unsigned i, unsigned k) {
    return vcombine_u64(vcreate_u64(i < lanes ? x[i].w[k] : 0),
                        vcreate_u64(i+64 < lanes ? x[i+64].w[k] : 0));
}

/* Sixteen runs a step: each bit of a mask becomes a byte, the most urgent
 * error is chosen last, and the bytes widen to the size of sg_error. */
static void verdicts(sg_error *status, unsigned lanes, const lane *failed) {
    static const uint8_t code[] = {SG_PENDING, SG_FROZEN, SG_COLLISION, SG_INVALID};
    static const uint8_t place[16] = {1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128};
    const uint8x16_t one = vld1q_u8(place);
    for (unsigned first = 0; first < lanes; first += 16) {
        uint8x16_t e = vdupq_n_u8(SG_OK);
        for (unsigned q = 0; q < 4; ++q) {
            uint64_t half = first < 64 ? vgetq_lane_u64(failed[q], 0) : vgetq_lane_u64(failed[q], 1);
            uint64_t sixteen = half >> first % 64;
            uint8x16_t m = vcombine_u8(vdup_n_u8((uint8_t)sixteen), vdup_n_u8((uint8_t)(sixteen >> 8)));
            e = vbslq_u8(vtstq_u8(m, one), vdupq_n_u8(code[q]), e);
        }
        uint16x8_t lo = vmovl_u8(vget_low_u8(e)), hi = vmovl_u8(vget_high_u8(e));
        uint32_t wide[16];
        vst1q_u32(wide, vmovl_u16(vget_low_u16(lo)));
        vst1q_u32(wide+4, vmovl_u16(vget_high_u16(lo)));
        vst1q_u32(wide+8, vmovl_u16(vget_low_u16(hi)));
        vst1q_u32(wide+12, vmovl_u16(vget_high_u16(hi)));
        unsigned n = lanes-first < 16 ? lanes-first : 16;
        memcpy(status+first, wide, n * sizeof *status);
    }
}

static void together(const sg_program *p, const sg_plane *initial, unsigned lanes,
                     const sg_point *in, size_t nin, sg_point *taps, size_t ntaps,
                     sg_plane *final, sg_error *status) {
    const unsigned words = (p->sites + 63) / 64, live = 64 * words;
    const lane none = vdupq_n_u64(0);
    /* bits: the switches. active: the pulses of this tick, where occupied
     * says some run has one. inject: what a link or an input adds. arrive:
     * what routing delivers, to this tick and to the next, with one more
     * place for what leaves a grid. Both are zero wherever now has no site.
     * sent: what a link carries, and due: the links that carry a pulse of
     * some run into each tick, chained through after. */
    lane bits[SG_SITES], active[SG_SITES], inject[SG_SITES], arrive[2][SG_SITES+1], sent[SG_WIRES+1];
    uint16_t due[SG_TICKS], after[SG_WIRES+1];
    /* A protected visit before the last tick, then the last tick word by
     * word, protected and undrained, as the audit reads it. */
    lane invalid = none, collision = none, frozen[1+SG_WORDS], undrained[SG_WORDS];
    memset(due, 0, p->ticks * sizeof *due);
    memset(inject, 0, live * sizeof(lane));
    memset(arrive[0], 0, live * sizeof(lane));
    memset(arrive[1], 0, live * sizeof(lane));
    arrive[0][SG_SITES] = arrive[1][SG_SITES] = none;
    memset(frozen, 0, sizeof frozen);
    memset(undrained, 0, sizeof undrained);
    for (unsigned k = 0; k < words; ++k) {
        for (unsigned i = 0; i < 64; ++i) bits[64*k+i] = row(initial, lanes, i, k);
        transpose(bits + 64*k);
    }
    /* A run may not start with a switch set outside the program. */
    for (unsigned s = p->sites; s < live; ++s) invalid = vorrq_u64(invalid, bits[s]);
    for (unsigned i = 0; i < 64; ++i) {
        lane outside = none;
        for (unsigned k = words; k < SG_WORDS; ++k) outside = vorrq_u64(outside, row(initial, lanes, i, k));
        invalid = vorrq_u64(invalid, vandq_u64(vtstq_u64(outside, outside), vdupq_n_u64(bit(i))));
    }

    sg_plane now = {{0}};
    lane *here = arrive[0], *there = arrive[1];
    sg_point *tap = taps;
    for (unsigned t = 0; t < p->ticks; ++t) {
        const sg_plane *drive = &p->drive[t], *hold = &p->hold[t];
        const unsigned last = t+1 == p->ticks;
        sg_plane occupied = {{0}};
        for (unsigned k = 0; k < words; ++k) now.w[k] |= drive->w[k];
        for (unsigned id = due[t]; id; id = after[id]) {
            unsigned dest = p->links[id].dest;
            inject[dest] = sent[id];
            now.w[dest / 64] |= bit(dest);
        }
        for (; nin && in->tick == t; ++in, --nin) {
            inject[in->site] = vld1q_u64(in->lanes.w);
            now.w[in->site / 64] |= bit(in->site);
        }
        for (unsigned k = 0; k < words; ++k) {
            const uint64_t driven = drive->w[k], held = hold->w[k], recorded = p->records.w[k];
            lane visited = none;
            uint64_t full = 0;
            for (uint64_t u = now.w[k]; u; u &= u-1) {
                unsigned j = (unsigned)__builtin_ctzll(u), s = 64*k + j;
                lane added = vorrq_u64(inject[s], all((unsigned)(driven >> j) & 1));
                lane a = vorrq_u64(here[s], added), b = bits[s];
                /* No run has a pulse here: nothing was added or delivered. */
                if (!(vgetq_lane_u64(a, 0) | vgetq_lane_u64(a, 1))) continue;
                full |= bit(j);
                collision = vorrq_u64(collision, vandq_u64(here[s], added));
                lane kept = vorrq_u64(all((unsigned)(held >> j) & 1),
                                      vandq_u64(all((unsigned)(recorded >> j) & 1), b));
                visited = vorrq_u64(visited, vandq_u64(a, kept));
                unsigned north = p->neighbor[s][0], east = p->neighbor[s][1];
                there[north] = vorrq_u64(there[north], vbicq_u64(a, b));
                there[east] = vorrq_u64(there[east], vandq_u64(a, b));
                bits[s] = veorq_u64(b, a);
                active[s] = a;
                inject[s] = here[s] = none;
            }
            lane *seen = &frozen[last ? 1+k : 0];
            *seen = vorrq_u64(*seen, visited);
            occupied.w[k] = full;
        }
        for (unsigned id = p->outgoing[t]; id; id = p->links[id].after) {
            const sg_link *l = &p->links[id];
            if (!has(&occupied, l->src)) continue;
            sent[id] = active[l->src];
            after[id] = due[l->later];
            due[l->later] = (uint16_t)id;
        }
        for (; ntaps && taps->tick == t; ++taps, --ntaps)
            vst1q_u64(taps->lanes.w, has(&occupied, taps->site) ? active[taps->site] : none);
        now = spread(p, &occupied);
        lane *swap = here;
        here = there;
        there = swap;
    }
    for (unsigned k = 0; k < words; ++k)
        for (uint64_t u = now.w[k]; u; u &= u-1)
            undrained[k] = vorrq_u64(undrained[k], here[64*k + (unsigned)__builtin_ctzll(u)]);

    lane failed[4] = {none, frozen[0], collision, invalid}; /* as verdicts reads them */
    lane decided = frozen[0];
    for (unsigned k = 0; k < SG_WORDS; ++k) {
        failed[1] = vorrq_u64(failed[1], vbicq_u64(frozen[1+k], decided));
        decided = vorrq_u64(decided, frozen[1+k]);
        failed[0] = vorrq_u64(failed[0], vbicq_u64(undrained[k], decided));
        decided = vorrq_u64(decided, undrained[k]);
    }
    verdicts(status, lanes, failed);

    const uint64_t full = ~UINT64_C(0);
    const uint64_t ran[2] = {lanes < 64 ? bit(lanes) - 1 : full,
                             lanes <= 64 ? 0 : lanes < 128 ? bit(lanes) - 1 : full};
    const lane good = vbicq_u64(vld1q_u64(ran), vorrq_u64(vorrq_u64(decided, collision), invalid));
    for (; tap < taps; ++tap) vst1q_u64(tap->lanes.w, vandq_u64(vld1q_u64(tap->lanes.w), good));
    if (!final) return;
    memset(final, 0, lanes * sizeof *final);
    for (unsigned k = 0; k < words; ++k) {
        lane *x = bits + 64*k;
        for (unsigned i = 0; i < 64; ++i) x[i] = vandq_u64(x[i], good);
        transpose(x);
        for (unsigned i = 0; i < 64 && i < lanes; ++i) final[i].w[k] = vgetq_lane_u64(x[i], 0);
        for (unsigned i = 0; i+64 < lanes; ++i) final[i+64].w[k] = vgetq_lane_u64(x[i], 1);
    }
}
#endif

/* Distance in elements on the supported flat address spaces. Do not
 * subtract unrelated pointers or multiply caller-supplied lengths. */
static bool overlaps(const void *a, size_t na, const void *b, size_t nb, size_t size) {
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return x <= y ? (y-x)/size < na : (x-y)/size < nb;
}

sg_error sg_execute_lanes(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                          unsigned lanes, const sg_point *inputs, size_t ninputs,
                          sg_point *taps, size_t ntaps, sg_plane *final, sg_error *status) {
    static const sg_plane empty = {{0}};
    if (!rt || !status || !lanes || lanes > SG_LANES || (ninputs && !inputs) || (ntaps && !taps))
        return SG_INVALID;
    TRY(sg_check_start(p, initial ? &empty : NULL));
    if (ninputs && ntaps && overlaps(inputs, ninputs, taps, ntaps, sizeof *inputs)) return SG_INVALID;
    if (final && final != initial && overlaps(initial, lanes, final, lanes, sizeof *initial)) return SG_INVALID;
    for (size_t i = 0; i < ninputs; ++i) {
        const sg_point *x = inputs+i;
        if (x->tick >= p->ticks || x->site >= p->sites || !has(&p->ports, x->site)) return SG_INVALID;
        if (i && (x[-1].tick > x->tick || (x[-1].tick == x->tick && x[-1].site >= x->site)))
            return SG_INVALID;
        if (has(&p->claimed[x->tick], x->site)) return SG_COLLISION;
    }
    for (size_t i = 0; i < ntaps; ++i) {
        if (taps[i].tick >= p->ticks || taps[i].site >= p->sites) return SG_INVALID;
        if (i && taps[i-1].tick > taps[i].tick) return SG_INVALID;
    }
#ifdef __aarch64__
    if (rt->backend == SG_NEON) {
        together(p, initial, lanes, inputs, ninputs, taps, ntaps, final, status);
        return SG_OK;
    }
#endif
    if (rt->backend != SG_SCALAR) return SG_UNAVAILABLE;
    one_by_one(rt, p, initial, lanes, inputs, ninputs, taps, ntaps, final, status);
    return SG_OK;
}
