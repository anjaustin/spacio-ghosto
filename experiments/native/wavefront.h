#ifndef SG_WAVEFRONT_H
#define SG_WAVEFRONT_H

/* Exact shortcuts for the alignment bank in possibility.c. Bit 0 of each
 * 64-bit input arrives first. The 17 templates may repeat; each strip has
 * the same bias. Strip 0 launches immediately, the others one tick later.
 * Read site (x,y) of strip j at bit 16*j + 2*y + x in each sg_step plane.
 * The first tick is 0. See USAGE.md for a complete example. */
#include "sg.h"

enum { WF_STRIPS = 17, WF_TICKS = 200 };
typedef struct { uint16_t active, bits, pending; } wf_strip;
typedef struct {
    uint64_t base, prefix;
    int first;
    unsigned phase, current;
    wf_strip other[4]; /* everything except the seven right counter bits */
} wf_frame;
typedef struct {
    uint8_t score[8][256][16]; /* first 16 strips, two interleaved groups */
    uint8_t last[8][256];
    uint64_t ref[WF_STRIPS];
    unsigned bias;
    uint64_t adjust[3][16][16];
    uint8_t by_time[3][16][8][16]; /* same adjustments, transposed for SIMD */
    uint8_t column[10][16]; /* bytes of the delayed templates, padded at either end */
    uint16_t spread[128];
    wf_frame frame[WF_TICKS+1]; /* time relative to strip start, -1 to 199 */
} wf_plan;

/* The plan owns its copy of the templates. Bias is 0..127. Flag j is
 * bit 6 of (bias + 64 - Hamming distance to ref[j]) modulo 128. For
 * bias < 64 this is exactly distance <= bias. */
sg_error wf_compile(wf_plan *plan, const uint64_t ref[WF_STRIPS], unsigned bias);
/* Replace only the templates in an already compiled plan. The geometry,
 * bias and correction tables stay fixed. */
sg_error wf_retarget(wf_plan *plan, const uint64_t ref[WF_STRIPS]);
/* Pass a successfully compiled plan. Bit j in the result is flag j;
 * multiple flags or none can be set. Batch calls take n query words and
 * write n unsigned masks in order to a separate output buffer. The table
 * variants also use lookups for template 16, saving one population count. */
unsigned wf_flags(const wf_plan *plan, uint64_t query);
unsigned wf_table_flags(const wf_plan *plan, uint64_t query);
void wf_batch(const wf_plan *plan, const uint64_t *queries, size_t n, unsigned *out);
void wf_table_batch(const wf_plan *plan, const uint64_t *queries, size_t n, unsigned *out);
/* Each call returns all three planes of one tick without replay. The
 * word version works on one strip at a time, including on SIMD hosts. */
sg_error wf_step_words(const wf_plan *plan, uint64_t query, unsigned tick, sg_step *out);
sg_error wf_step(const wf_plan *plan, uint64_t query, unsigned tick, sg_step *out);

/* Sequential control for the same circuit. The clock owns an independent
 * schedule. Reinitialize it after changing templates or bias. It can stop
 * at one tick or write all WF_TICKS steps. These experiments return the
 * planes only; the caller can audit a full trace. */
typedef struct {
    uint16_t initial;
    uint16_t drive[WF_TICKS][WF_STRIPS];
} wf_clock;
sg_error wf_clock_init(wf_clock *clock, const uint64_t ref[WF_STRIPS], unsigned bias);
sg_error wf_clock_step(const wf_clock *clock, uint64_t query, unsigned tick, sg_step *out);
sg_error wf_clock_trace(const wf_clock *clock, uint64_t query, sg_step out[WF_TICKS]);

#endif
