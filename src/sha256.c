#include "internal.h"
#ifdef __ARM_FEATURE_SHA2
#include <arm_neon.h>
#endif

/* FIPS 180-4 SHA-256, with the ARMv8 instructions where the compiler may
 * use them. The tests compare them with the portable version below. */
static const uint32_t k[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

#ifdef __ARM_FEATURE_SHA2
static void blocks(uint32_t h[8], const uint8_t *p, size_t n) {
    uint32x4_t a = vld1q_u32(h), e = vld1q_u32(h+4);
    for (; n; --n, p += 64) {
        uint32x4_t w[4], a0 = a, e0 = e;
        for (unsigned i = 0; i < 4; ++i)
            w[i] = vreinterpretq_u32_u8(vrev32q_u8(vld1q_u8(p+16*i)));
        for (unsigned i = 0; i < 16; ++i) {
            uint32x4_t x = w[i%4], y = vaddq_u32(x, vld1q_u32(k+4*i)), old = a;
            a = vsha256hq_u32(a, e, y);
            e = vsha256h2q_u32(e, old, y);
            w[i%4] = vsha256su1q_u32(vsha256su0q_u32(x, w[(i+1)%4]), w[(i+2)%4], w[(i+3)%4]);
        }
        a = vaddq_u32(a, a0);
        e = vaddq_u32(e, e0);
    }
    vst1q_u32(h, a);
    vst1q_u32(h+4, e);
}
#else
static uint32_t ror(uint32_t x, unsigned n) { return (x >> n) | (x << (32-n)); }

static void block(uint32_t h[8], const uint8_t *p) {
    uint32_t w[64], s[8];
    for (unsigned i = 0; i < 16; ++i)
        w[i] = (uint32_t)p[4*i] << 24 | (uint32_t)p[4*i+1] << 16 | (uint32_t)p[4*i+2] << 8 | p[4*i+3];
    for (unsigned i = 16; i < 64; ++i)
        w[i] = w[i-16] + (ror(w[i-15],7) ^ ror(w[i-15],18) ^ (w[i-15] >> 3)) +
               w[i-7] + (ror(w[i-2],17) ^ ror(w[i-2],19) ^ (w[i-2] >> 10));
    memcpy(s, h, sizeof s);
    for (unsigned i = 0; i < 64; ++i) {
        uint32_t a = s[7] + (ror(s[4],6) ^ ror(s[4],11) ^ ror(s[4],25)) +
                     ((s[4] & s[5]) ^ (~s[4] & s[6])) + k[i] + w[i];
        uint32_t b = (ror(s[0],2) ^ ror(s[0],13) ^ ror(s[0],22)) +
                     ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        memmove(s+1, s, 7*sizeof *s);
        s[4] += a;
        s[0] = a+b;
    }
    for (unsigned i = 0; i < 8; ++i) h[i] += s[i];
}

static void blocks(uint32_t h[8], const uint8_t *p, size_t n) {
    for (; n; --n, p += 64) block(h, p);
}
#endif

void sg_sha_start(sg_sha *c) {
    *c = (sg_sha){.h = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}};
}

void sg_sha_add(sg_sha *c, const void *data, size_t n) {
    const uint8_t *p = data;
    size_t used = c->bytes % 64;
    c->bytes += n;
    if (used) {
        size_t take = n < 64-used ? n : 64-used;
        memcpy(c->tail+used, p, take);
        if (used+take < 64) return;
        blocks(c->h, c->tail, 1);
        p += take;
        n -= take;
    }
    blocks(c->h, p, n/64);
    p += n/64*64;
    n %= 64;
    if (n) memcpy(c->tail, p, n);
}

sg_digest sg_sha_end(sg_sha *c) {
    uint64_t bits = 8*c->bytes;
    uint8_t pad[72] = {0x80};
    size_t n = 1 + (119 - c->bytes%64)%64;
    for (unsigned i = 0; i < 8; ++i) pad[n+i] = (uint8_t)(bits >> (56-8*i));
    sg_sha_add(c, pad, n+8);
    sg_digest out;
    for (unsigned i = 0; i < 32; ++i) out.b[i] = (uint8_t)(c->h[i/4] >> (24-8*(i%4)));
    return out;
}
