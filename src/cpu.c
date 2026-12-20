#include "internal.h"
#ifdef __aarch64__
#include <arm_neon.h>
#endif

/* Independent reference: push a copy immediately into a future drive,
 * scatter individual pulses and flip each visited switch. It consumes
 * neither the packed edge masks nor the incoming-link lists. */
static sg_error reference(const sg_program *p, sg_plane bits, sg_step *trace) {
    sg_plane events[SG_TICKS], pending = {{0}};
    uint16_t outgoing[SG_TICKS], next[SG_WIRES+1];
    memcpy(events, p->drive, p->ticks*sizeof(sg_plane));
    memset(outgoing, 0, p->ticks*sizeof(uint16_t));
    for (unsigned k = 1; k <= p->wires; ++k) {
        unsigned t = p->links[k].tick;
        next[k] = outgoing[t];
        outgoing[t] = k;
    }
    for (unsigned t = 0; t < p->ticks; ++t) {
        sg_plane a = events[t], arrivals = {{0}};
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            if (pending.w[k] & a.w[k]) return SG_COLLISION;
            a.w[k] |= pending.w[k];
            for (uint64_t u = a.w[k]; u; u &= u-1) {
                unsigned i = 64*k + __builtin_ctzll(u);
                unsigned j = p->neighbor[i][has(&bits, i)];
                if (j != SG_SITES) put(&arrivals, j);
                bits.w[k] ^= bit(i);
            }
        }
        for (unsigned k = outgoing[t]; k; k = next[k]) {
            const sg_link *l = &p->links[k];
            if (has(&a, l->src)) put(&events[l->later], l->dest);
        }
        pending = arrivals;
        trace[t] = (sg_step){a, bits, pending};
    }
    return SG_OK;
}

#ifdef __aarch64__
static inline sg_plane route(const sg_program *p, const sg_plane *a, sg_plane *bits) {
    sg_plane next;
    uint64x2_t carry = vdupq_n_u64(0);
    for (unsigned i = 0; i < SG_WORDS; i += 2) {
        uint64x2_t x = vld1q_u64(a->w+i), b = vld1q_u64(bits->w+i);
        uint64x2_t n = vbicq_u64(x, b);
        uint64x2_t s1 = vorrq_u64(vandq_u64(vandq_u64(x, b), vld1q_u64(p->east.w+i)),
                                   vandq_u64(n, vld1q_u64(p->north[0].w+i)));
        uint64x2_t s2 = vandq_u64(n, vld1q_u64(p->north[1].w+i));
        uint64x2_t s3 = vandq_u64(n, vld1q_u64(p->north[2].w+i));
        uint64x2_t s6 = vandq_u64(n, vld1q_u64(p->north[3].w+i));
        uint64x2_t lo = vorrq_u64(vorrq_u64(vshlq_n_u64(s1,1), vshlq_n_u64(s2,2)),
                                   vorrq_u64(vshlq_n_u64(s3,3), vshlq_n_u64(s6,6)));
        uint64x2_t hi = vorrq_u64(vorrq_u64(vshrq_n_u64(s1,63), vshrq_n_u64(s2,62)),
                                   vorrq_u64(vshrq_n_u64(s3,61), vshrq_n_u64(s6,58)));
        /* The low lane also receives the previous vector's high carry. */
        vst1q_u64(next.w+i, vorrq_u64(lo, vextq_u64(carry, hi, 1)));
        vst1q_u64(bits->w+i, veorq_u64(x, b));
        carry = hi;
    }
    return next;
}
#endif

sg_error sg_run_cpu(const sg_program *p, const sg_plane *initial, sg_step *trace, bool neon) {
    if (!neon) return reference(p, *initial, trace);
#ifdef __aarch64__
    sg_plane b = *initial, pending = {{0}};
    for (unsigned t = 0; t < p->ticks; ++t) {
        sg_plane a = p->drive[t];
        for (unsigned id = p->incoming[t]; id; id = p->links[id].next) {
            const sg_link *l = &p->links[id];
            if (has(&trace[l->tick].active, l->src)) put(&a, l->dest);
        }
        uint64_t overlap = 0, active = 0;
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            overlap |= pending.w[k] & a.w[k];
            active |= (a.w[k] |= pending.w[k]);
        }
        if (overlap) return SG_COLLISION;
        if (active) pending = route(p, &a, &b);
        trace[t] = (sg_step){a, b, pending};
    }
    return SG_OK;
#else
    return SG_UNAVAILABLE;
#endif
}
