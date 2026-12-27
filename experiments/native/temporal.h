#ifndef TEMPORAL_H
#define TEMPORAL_H

/* Experimental CPU executor. Compiled with src/ and linked with parts.a.
 * Bit t%64 of [t/64][s] describes site s at tick t. Read only the sites
 * and ticks in the program. Allocate the large plan and trace off-stack. */
#include "internal.h"

enum { TIME_WORDS = (SG_TICKS+63)/64 };
typedef uint64_t time_plane[TIME_WORDS][SG_SITES];
typedef struct { time_plane active, bits, pending; } time_trace;
typedef struct { unsigned site; uint64_t ticks[TIME_WORDS]; } time_input;

typedef struct {
    uint64_t mask;
    uint16_t word, dest, shift, next;
} time_copy;

typedef struct {
    const sg_program *p;
    time_plane drive, reserved, hold;
    uint16_t head[TIME_WORDS][SG_SITES];
    time_copy copy[SG_WIRES+1];
    unsigned copies, windows;
    uint16_t end[SG_TICKS]; /* exclusive */
    sg_plane ports[SG_TICKS]; /* scheduled destinations in each window */
} time_plan;

/* Keep the source program alive and unchanged until the last run. Extra
 * inputs are distinct ports in increasing site order, with no bits outside
 * the program or in reserved slots. Both outputs are optional. On failure
 * final is unchanged and the trace must be discarded. */
sg_error time_compile(time_plan *plan, const sg_program *p);
sg_error time_run(const time_plan *plan, const sg_plane *start,
                  const time_input *in, unsigned count, sg_plane *final, time_trace *trace);
void time_unpack(const time_plan *plan, const time_trace *packed, sg_step *trace);

#if defined(__aarch64__) && defined(__ARM_FEATURE_AES) && !defined(TIME_PORTABLE)
#include <arm_neon.h>
#define TIME_PMULL 1
#else
#define TIME_PMULL 0
#endif

/* Bit j of the low half is x[0] XOR ... XOR x[j]. */
static inline uint64_t time_prefix(uint64_t x) {
#if TIME_PMULL
    return (uint64_t)vmull_p64(x, UINT64_MAX);
#else
    x ^= x << 1;
    x ^= x << 2;
    x ^= x << 4;
    x ^= x << 8;
    x ^= x << 16;
    return x ^ (x << 32);
#endif
}

#endif
