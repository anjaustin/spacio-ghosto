#ifndef WF_CONTROL_H
#define WF_CONTROL_H

/* Shared arithmetic control for both timing experiments, radius 13.
 * Adjacent bytes pack bits of the two halves of the output mask. */
#include <stdint.h>
#ifdef __aarch64__
#include <arm_neon.h>
#endif

enum { BIAS = 13 };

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

#endif
