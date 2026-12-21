#include <stddef.h>
#include <stdint.h>
#ifdef __aarch64__
#include <arm_neon.h>
#ifndef DCZID /* a test may show memset another processor */
#define DCZID(x) __asm__("mrs %0, dczid_el0" : "=r"(x))
#endif
#endif
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("no-tree-loop-distribute-patterns") /* or memset calls memset */
#endif

/* The functions a C compiler calls on its own. They are linked into `sg`
 * only: libsg.a leaves them to the program that contains it. Short sizes
 * use two overlapping moves. Longer ones read both ends first and write them
 * last, which frees the loop between to use aligned stores. */
#ifndef OWN
#define OWN(name) name
#endif
#pragma GCC visibility push(hidden)

#ifdef __aarch64__
typedef uint8x16x2_t wide;
static inline wide take(const uint8_t *p) { return (wide){{vld1q_u8(p), vld1q_u8(p+16)}}; }
static inline void give(uint8_t *p, wide v) { vst1q_u8(p, v.val[0]); vst1q_u8(p+16, v.val[1]); }
#else
typedef struct { uint64_t w[4]; } wide;
static inline wide take(const uint8_t *p) { wide v; __builtin_memcpy(&v, p, 32); return v; }
static inline void give(uint8_t *p, wide v) { __builtin_memcpy(p, &v, 32); }
#endif

#define ENDS(type, n) do { type a_, b_; \
    __builtin_memcpy(&a_, s, sizeof a_); __builtin_memcpy(&b_, s+(n)-sizeof b_, sizeof b_); \
    __builtin_memcpy(d, &a_, sizeof a_); __builtin_memcpy(d+(n)-sizeof b_, &b_, sizeof b_); \
} while (0)
typedef struct { uint64_t w[2]; } pair;

void *OWN(memmove)(void *to, const void *from, size_t n) {
    uint8_t *d = to;
    const uint8_t *s = from;
    if (n < 32) {
        if (n >= 16) ENDS(pair, n);
        else if (n >= 8) ENDS(uint64_t, n);
        else if (n >= 4) ENDS(uint32_t, n);
        else if (n >= 2) ENDS(uint16_t, n);
        else if (n) *d = *s;
    } else if ((uintptr_t)d-(uintptr_t)s >= n) {
        wide first = take(s), last = take(s+n-32);
        size_t i = 32;
        if (n > 64) {
            wide before = take(s+n-64);
            for (i -= (uintptr_t)d%32; n-i > 64; i += 64) {
                wide a = take(s+i), b = take(s+i+32);
                give(d+i, a);
                give(d+i+32, b);
            }
            give(d+n-64, before);
        }
        give(d+n-32, last);
        give(d, first);
    } else {
        wide first = take(s);
        size_t i = n;
        for (; i > 64; i -= 64) {
            wide a = take(s+i-32), b = take(s+i-64);
            give(d+i-32, a);
            give(d+i-64, b);
        }
        if (i > 32) give(d+i-32, take(s+i-32));
        give(d, first);
    }
    return to;
}

void *OWN(memcpy)(void *restrict to, const void *restrict from, size_t n) {
    return OWN(memmove)(to, from, n);
}

void *OWN(memset)(void *to, int value, size_t n) {
    uint8_t *d = to;
    if (n < 16) {
        for (size_t i = 0; i < n; ++i) d[i] = (uint8_t)value;
        return to;
    }
    uint64_t v = UINT64_C(0x0101010101010101)*(uint8_t)value;
    pair q = {{v, v}};
    if (n >= 128) {
        uint8_t *end = d+n;
        for (unsigned k = 0; k < 64; k += 16) {
            __builtin_memcpy(d+k, &q, 16);
            __builtin_memcpy(end-64+k, &q, 16);
        }
        d += 64-(uintptr_t)d%64;
#ifdef __aarch64__
        uint64_t lines; /* 4: the processor clears 64 bytes at once */
        DCZID(lines);
        if (!v && lines == 4)
            for (; end-d > 64; d += 64) __asm__ volatile("dc zva, %0" : : "r"(d) : "memory");
#endif
        for (; end-d > 64; d += 64)
            for (unsigned k = 0; k < 64; k += 16) __builtin_memcpy(d+k, &q, 16);
        return to;
    }
    for (size_t i = 0; n-i >= 16; i += 16) __builtin_memcpy(d+i, &q, 16);
    __builtin_memcpy(d+n-16, &q, 16);
    return to;
}

int OWN(memcmp)(const void *left, const void *right, size_t n) {
    const uint8_t *a = left, *b = right;
    size_t i = 0;
#ifdef __aarch64__
    for (; n-i >= 64; i += 64) {
        uint8x16_t x = veorq_u8(vld1q_u8(a+i), vld1q_u8(b+i));
        x = vorrq_u8(x, veorq_u8(vld1q_u8(a+i+16), vld1q_u8(b+i+16)));
        x = vorrq_u8(x, veorq_u8(vld1q_u8(a+i+32), vld1q_u8(b+i+32)));
        x = vorrq_u8(x, veorq_u8(vld1q_u8(a+i+48), vld1q_u8(b+i+48)));
        if (vmaxvq_u32(vreinterpretq_u32_u8(x))) break;
    }
#endif
    for (; n-i >= 8; i += 8) {
        uint64_t x, y;
        __builtin_memcpy(&x, a+i, 8);
        __builtin_memcpy(&y, b+i, 8);
        if (x != y) break;
    }
    for (; i < n; ++i) if (a[i] != b[i]) return a[i]-b[i];
    return 0;
}

#ifdef __APPLE__ /* Clang's names here for clearing and for checked copies */
void OWN(bzero)(void *to, size_t n) { OWN(memset)(to, 0, n); }
void *OWN(__memcpy_chk)(void *restrict to, const void *restrict from, size_t n, size_t room) {
    if (n > room) __builtin_trap();
    return OWN(memmove)(to, from, n);
}
void *OWN(__memset_chk)(void *to, int value, size_t n, size_t room) {
    if (n > room) __builtin_trap();
    return OWN(memset)(to, value, n);
}
#else /* and elsewhere for a comparison that only asks whether bytes differ */
int OWN(bcmp)(const void *left, const void *right, size_t n) { return OWN(memcmp)(left, right, n); }
#endif
#pragma GCC visibility pop
