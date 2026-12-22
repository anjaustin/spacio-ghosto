#ifndef SG_INTERNAL_H
#define SG_INTERNAL_H

#include "sg.h"
#include <string.h> /* memcpy, memmove, memset, memcmp */

#define TRY(call) do { sg_error sg_rc_ = (call); if (sg_rc_ != SG_OK) return sg_rc_; } while (0)

enum { SG_BANK = 92, SG_READER = 68, SG_VOTER = 276, SG_FINAL = 288,
       SG_TOTAL = 356, SG_QUERY_TICKS = 11, SG_BATCH = 128 };
/* Per bank: four 33-tick lessons, drain, three-tick snapshot. The last
 * two banks are each followed by eight 13-tick votes. */
static const unsigned sg_begin[] = {0, 136, 376, 616};

/* next: the following link into the same tick; after: out of the same tick. */
typedef struct { uint16_t tick, src, later, dest, next, after; } sg_link;
typedef struct { uint16_t offset, width, height; } sg_rect;
struct sg_program {
    unsigned ticks, sites, wires, grids;
    sg_rect rect[SG_SITES];
    uint16_t neighbor[SG_SITES][2]; /* north, east; SG_SITES absorbs a pulse */
    sg_plane east, north[4], ports, records;
    sg_plane drive[SG_TICKS], claimed[SG_TICKS], hold[SG_TICKS];
    uint16_t incoming[SG_TICKS], outgoing[SG_TICKS];
    sg_link links[SG_WIRES + 1]; /* one-based lists */
};

/* Digests, and optionally copies, every circuit run while installed. */
typedef struct { uint32_t h[8]; uint64_t bytes; uint8_t tail[64]; } sg_sha;
typedef struct {
    sg_sha circuit, trace;
    sg_step *copy;
    size_t capacity;
    unsigned ticks;
} sg_tape;

/* Output: a file once the buffer fills or is flushed, or text with fd -1. */
typedef struct { char *buf; size_t size, used, total; int fd; bool failed; } sg_text;
enum { SG_UTC = 24, SG_PATH = 4352 }; /* longer than any path a kernel accepts */

typedef struct sg_cl sg_cl;
typedef struct sg_aie sg_aie;
struct sg_runtime {
    sg_backend backend;
    char device[160];
    sg_cl *cl;
    sg_aie *aie;
    sg_tape *tape;
    sg_program program;
    sg_step trace[SG_TICKS];
};

static inline uint64_t bit(unsigned i) { return UINT64_C(1) << (i & 63); }
static inline unsigned has(const sg_plane *p, unsigned i) {
    return (unsigned)((p->w[i / 64] >> (i & 63)) & 1);
}
static inline void put(sg_plane *p, unsigned i) { p->w[i / 64] |= bit(i); }
static inline void clear_bit(sg_plane *p, unsigned i) { p->w[i / 64] &= ~bit(i); }
static inline unsigned pop8(uint8_t x) { return (unsigned)__builtin_popcount(x); }
static inline unsigned permute(unsigned i, sg_order order) {
    return order == SG_HIGH_FIRST ? i : ((i & 1) << 2) | (i & 2) | (i >> 2);
}
#define SG_FORMAT(f, args) __attribute__((format(printf, f, args)))
void *sg_map(size_t size);
void sg_unmap(void *p, size_t size);
size_t sg_len(const char *s);
bool sg_equal(const char *a, const char *b);
bool sg_starts(const char *s, const char *with);
const char *sg_last(const char *s, char c);
bool sg_number(const char *s, uint64_t max, uint64_t *out);
bool sg_flush(sg_text *t);
void sg_print(sg_text *t, const char *f, ...) SG_FORMAT(2, 3);
size_t sg_format(char *out, size_t size, const char *f, ...) SG_FORMAT(3, 4);
void sg_warn(const char *f, ...) SG_FORMAT(1, 2);
void sg_utc(char out[SG_UTC], uint64_t seconds);

uint8_t sg_place(uint8_t word, sg_order order);
uint8_t sg_lesson_word(sg_order order, unsigned lesson);
uint8_t sg_rails(const sg_plane *field, unsigned base);
void sg_reset(sg_program *p, unsigned ticks);
sg_error sg_check_start(const sg_program *p, const sg_plane *initial);
sg_error sg_run_cpu(const sg_program *p, const sg_plane *initial, sg_step *trace, bool neon);
sg_error sg_audit(const sg_program *p, const sg_plane *initial, const sg_step *trace,
                  sg_stats *stats);
sg_error sg_compile_reader(sg_program *p);
sg_error sg_compile_probe(sg_program *p, uint8_t physical);
sg_error sg_compile_lesson(sg_program *p, uint8_t drive, uint8_t samples);
sg_error sg_compile_clean(sg_program *p, const sg_learner *s, uint8_t samples);
sg_error sg_compile_recovery(sg_program *p, const sg_session *s, unsigned first);
sg_error sg_accept(sg_session *s, unsigned first, const sg_step *trace);
sg_error sg_rebuild(sg_session *s);
sg_error sg_tape_add(sg_tape *tape, const sg_program *p, const sg_step *trace);
void sg_sha_start(sg_sha *c);
void sg_sha_add(sg_sha *c, const void *data, size_t n);
sg_digest sg_sha_end(sg_sha *c);
sg_error sg_read(sg_runtime *rt, uint8_t physical, sg_order order, const uint8_t *x,
                 uint8_t *out, size_t count);
sg_error sg_fixed(uint8_t physical, sg_order order, const uint8_t *x, uint8_t *out,
                  size_t count);
sg_error sg_gate(sg_runtime *rt, uint16_t *state, unsigned *answer);

sg_error sg_cl_open(sg_runtime *rt);
void sg_cl_close(sg_cl *cl);
sg_error sg_cl_run(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                   const sg_plane *launches, unsigned lanes, sg_step *trace);
sg_error sg_aie_open(sg_runtime *rt);
void sg_aie_close(sg_aie *aie);
sg_error sg_aie_run(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                    sg_step *trace, sg_stats *stats);
void sg_aie_weights(uint8_t packet[SG_PACKET], bool cut);
sg_error sg_aie_model(void *user, const uint8_t packet[SG_PACKET], uint8_t out[SG_TENSOR]);

#endif
