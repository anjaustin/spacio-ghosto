#include "internal.h"
#ifdef __aarch64__
#include <arm_neon.h>

/* Fixed 11-tick reader, specialized to its sole observable (the root
 * pulse). A pair of launches restores W. Only its first north departure
 * reaches the timed tap. Each balanced 2x2 parent merges its two inputs
 * three ticks later. CMTST performs all three OR levels for each byte,
 * returning 0xff for a nonempty intersection. No trace is synthesized. */
static inline uint8x16_t read16(uint8x16_t q, uint8x16_t live) {
    uint8x16_t high = vandq_u8(vtstq_u8(q, live), vdupq_n_u8(2));
    uint8x16_t low = vandq_u8(vtstq_u8(vmvnq_u8(q), live), vdupq_n_u8(1));
    return vorrq_u8(high, low);
}
#endif

sg_error sg_fixed(uint8_t physical, sg_order order, const uint8_t *x, uint8_t *out,
                  size_t count) {
#ifdef __aarch64__
    /* Pull the physical placement back once per batch, before the SIMD loop. */
    uint8x16_t live = vdupq_n_u8(sg_place(physical, order));
    while (count >= 16) {
        vst1q_u8(out, read16(vld1q_u8(x), live));
        x += 16;
        out += 16;
        count -= 16;
    }
    if (count) {
        uint8_t tail[16] = {0};
        memcpy(tail, x, count);
        vst1q_u8(tail, read16(vld1q_u8(tail), live));
        memcpy(out, tail, count);
    }
    return SG_OK;
#else
    (void)physical; (void)order; (void)x; (void)out; (void)count;
    return SG_UNAVAILABLE;
#endif
}

static sg_plane launch(uint8_t mask) {
    sg_plane a = {{0}};
    for (unsigned i = 0; i < 8; ++i)
        if (mask & (1u << i)) put(&a, 5*i+1);
    return a;
}

static sg_error batch(sg_runtime *rt, const sg_plane *initial, sg_order order,
                      const uint8_t *x, uint8_t *out, unsigned n, sg_step *traces) {
    sg_plane drives[SG_BATCH];
    for (unsigned j = 0; j < n; ++j) {
        drives[2*j] = launch(sg_place(x[j], order));
        drives[2*j+1] = launch(sg_place(~x[j], order));
    }
    TRY(sg_cl_run(rt, &rt->program, initial, drives, 2*n, traces));
    for (unsigned j = 0; j < 2*n; ++j) {
        sg_step *tr = traces+j*SG_QUERY_TICKS;
        TRY(sg_audit(&rt->program, initial, tr, NULL));
        unsigned tap = has(&tr[10].active, 67);
        if (j & 1) out[j/2] |= tap;
        else out[j/2] = 2*tap;
    }
    return SG_OK;
}

sg_error sg_read(sg_runtime *rt, uint8_t physical, sg_order order, const uint8_t *x,
                 uint8_t *out, size_t count) {
    if (rt->backend == SG_NEON) return sg_fixed(physical, order, x, out, count);
    sg_plane initial = launch(~physical);
    sg_program *p = &rt->program;
    TRY(sg_compile_reader(p));
    if (rt->backend == SG_OPENCL) {
        const size_t size = SG_BATCH*SG_QUERY_TICKS*sizeof(sg_step);
        sg_step *traces = sg_map(size);
        if (!traces) return SG_NOMEM;
        sg_error rc = SG_OK;
        while (count && !rc) {
            unsigned n = count > SG_BATCH/2 ? SG_BATCH/2 : (unsigned)count;
            rc = batch(rt, &initial, order, x, out, n, traces);
            x += n;
            out += n;
            count -= n;
        }
        sg_unmap(traces, size);
        return rc;
    }
    for (size_t j = 0; j < count; ++j) {
        unsigned pair = 0;
        for (unsigned inv = 0; inv < 2; ++inv) {
            p->drive[0] = p->drive[1] = launch(sg_place(x[j] ^ (255*inv), order));
            TRY(sg_execute(rt, p, &initial, rt->trace, SG_TICKS, NULL));
            pair = 2*pair + has(&rt->trace[10].active, 67);
        }
        out[j] = pair;
    }
    return SG_OK;
}
