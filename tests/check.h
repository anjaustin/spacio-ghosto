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

/* What an attacker who knows the format can do: restore every hash. */
static inline void rehash(uint8_t *log, unsigned from, unsigned entries) {
    sg_digest prev = {{0}};
    if (from) memcpy(&prev, log+from*SG_LOG_ENTRY-32, 32);
    for (unsigned i = from; i < entries; ++i) {
        sg_sha h;
        sg_sha_start(&h);
        sg_sha_add(&h, &prev, 32);
        sg_sha_add(&h, log+i*SG_LOG_ENTRY, SG_LOG_ENTRY-32);
        prev = sg_sha_end(&h);
        memcpy(log+i*SG_LOG_ENTRY+SG_LOG_ENTRY-32, &prev, 32);
    }
}

/* Fixed inputs give a fixed file. If this changes, so did its format, and
 * files already written can no longer be read. */
static inline void fixed_file(const char *path, const char *digest) {
    uint8_t data[4096];
    FILE *f = fopen(path, "rb");
    CHECK(f);
    size_t n = fread(data, 1, sizeof data, f);
    CHECK(n < sizeof data && !fclose(f));
    sg_sha h;
    sg_sha_start(&h);
    sg_sha_add(&h, data, n);
    sg_digest d = sg_sha_end(&h);
    char hex[65];
    for (unsigned i = 0; i < 32; ++i) snprintf(hex+2*i, 3, "%02x", d.b[i]);
    if (!strcmp(hex, digest)) return;
    fprintf(stderr, "the format of %s changed: %s\n", path, hex);
    exit(1);
}
#endif
