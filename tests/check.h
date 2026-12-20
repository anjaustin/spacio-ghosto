#ifndef SG_CHECK_H
#define SG_CHECK_H
#include "internal.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); \
} } while (0)
#define OK(x) do { sg_error e_ = (x); if (e_) { \
    fprintf(stderr, "%s:%d: %s: %s\n", __FILE__, __LINE__, #x, sg_error_text(e_)); exit(1); \
} } while (0)

#ifdef __aarch64__
#define HOST SG_NEON
#else
#define HOST SG_SCALAR
#endif

static inline sg_round code(unsigned value) {
    sg_round r;
    for (unsigned h = 0; h < 4; ++h) r.samples[h] = (value >> h) & 1 ? 7 : 0;
    return r;
}

static inline unsigned oracle(unsigned allowed, unsigned x) {
    return 2*!!(allowed & x)+!!(allowed & ~x);
}

static inline int same(const sg_session *a, const sg_session *b) {
    return a->rounds == b->rounds && a->status == b->status && a->order == b->order &&
           a->candidates == b->candidates && !memcmp(a->raw, b->raw, sizeof a->raw) &&
           !memcmp(a->reports, b->reports, sizeof a->reports) &&
           !memcmp(&a->field, &b->field, sizeof a->field);
}
#endif
