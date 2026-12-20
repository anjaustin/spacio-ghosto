#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

/* SGL1: fixed-size entries, little-endian, appended and never rewritten.
 * An entry stores its inputs, the decision they led to and two digests.
 * Its hash covers the preceding hash, so no back pointer is stored. The
 * field and every tick are recomputed. An epoch has at most three rounds,
 * therefore any state needs at most the WINDOW entries ending there. */
enum { ORDER = 4, ROUNDS, COUNT, STATUS, CANDIDATES, REPORTS, BACKEND = 12, ZERO,
       RAW = 14, EPOCH = 20, SEQ = 24, TIME = 32, CIRCUIT = 40, TRACE = 72,
       BODY = 104, WINDOW = 4 };
_Static_assert(SG_LOG_ENTRY == BODY+sizeof(sg_digest), "log entry layout");

static void put_le(uint8_t *p, uint64_t v, unsigned n) {
    for (unsigned i = 0; i < n; ++i) p[i] = (uint8_t)(v >> (8*i));
}
static uint64_t get_le(const uint8_t *p, unsigned n) {
    uint64_t v = 0;
    for (unsigned i = 0; i < n; ++i) v |= (uint64_t)p[i] << (8*i);
    return v;
}

static void words(sg_sha *h, const uint64_t *w, unsigned n) {
    uint8_t buf[sizeof(sg_step)];
    for (unsigned i = 0; i < n; ++i) put_le(buf+8*i, w[i], 8);
    sg_sha_add(h, buf, 8*n);
}

/* Called after the audit of every circuit an observation runs. Covers the
 * exact program, then all three planes at every tick. */
sg_error sg_tape_add(sg_tape *tape, const sg_program *p, const sg_step *trace) {
    words(&tape->circuit, (uint64_t[]){p->ticks, p->sites, p->grids, p->wires}, 4);
    for (unsigned i = 0; i < p->grids; ++i)
        words(&tape->circuit, (uint64_t[]){p->rect[i].offset, p->rect[i].width, p->rect[i].height}, 3);
    words(&tape->circuit, p->records.w, SG_WORDS);
    for (unsigned t = 0; t < p->ticks; ++t) {
        words(&tape->circuit, p->drive[t].w, SG_WORDS);
        words(&tape->circuit, p->hold[t].w, SG_WORDS);
    }
    for (unsigned i = 1; i <= p->wires; ++i) {
        const sg_link *l = &p->links[i];
        words(&tape->circuit, (uint64_t[]){l->tick | (uint64_t)l->src << 16 |
                                           (uint64_t)l->later << 32 | (uint64_t)l->dest << 48}, 1);
    }
    for (unsigned t = 0; t < p->ticks; ++t) {
        words(&tape->trace, trace[t].active.w, SG_WORDS);
        words(&tape->trace, trace[t].bits.w, SG_WORDS);
        words(&tape->trace, trace[t].pending.w, SG_WORDS);
    }
    if (tape->copy) {
        if (tape->capacity-tape->ticks < p->ticks) return SG_LIMIT;
        memcpy(tape->copy+tape->ticks, trace, p->ticks*sizeof(*trace));
    }
    tape->ticks += p->ticks;
    return SG_OK;
}

static sg_error run(sg_runtime *rt, sg_tape *tape, sg_session *s, const sg_round *rounds,
                    size_t count, sg_digest *circuit, sg_digest *trace, sg_stats *stats) {
    sg_sha_start(&tape->circuit);
    sg_sha_start(&tape->trace);
    rt->tape = tape;
    sg_error rc = sg_observe(rt, s, rounds, count, stats);
    rt->tape = NULL;
    *circuit = sg_sha_end(&tape->circuit);
    *trace = sg_sha_end(&tape->trace);
    return rc;
}

/* Run one entry again from the state before it. */
static sg_error replay(sg_runtime *rt, const sg_entry *e, sg_tape *tape) {
    sg_session s = {.order = e->state.order, .rounds = e->state.rounds-e->count};
    memcpy(s.raw, e->state.raw, s.rounds*sizeof(*s.raw));
    TRY(sg_rebuild(&s));
    sg_digest circuit, trace;
    TRY(run(rt, tape, &s, e->state.raw+s.rounds, e->count, &circuit, &trace, NULL));
    if (memcmp(&circuit, &e->circuit, sizeof circuit)) return SG_FOREIGN;
    return memcmp(&trace, &e->trace, sizeof trace) ? SG_MISMATCH : SG_OK;
}

static sg_digest chain(const sg_digest *prev, const uint8_t *buf) {
    sg_sha h;
    sg_sha_start(&h);
    sg_sha_add(&h, prev, sizeof *prev);
    sg_sha_add(&h, buf, BODY);
    return sg_sha_end(&h);
}

static void encode(sg_entry *e, const sg_digest *prev, uint8_t buf[SG_LOG_ENTRY]) {
    const sg_session *s = &e->state;
    memset(buf, 0, SG_LOG_ENTRY);
    memcpy(buf, "SGL1", 4);
    buf[ORDER] = s->order;
    buf[ROUNDS] = s->rounds;
    buf[COUNT] = e->count;
    buf[STATUS] = s->status;
    buf[CANDIDATES] = s->candidates;
    memcpy(buf+REPORTS, s->reports, 3);
    buf[BACKEND] = e->backend;
    for (unsigned j = 0; j < e->count; ++j) {
        const uint8_t *v = s->raw[s->rounds-e->count+j].samples;
        put_le(buf+RAW+2*j, v[0] | v[1] << 3 | v[2] << 6 | v[3] << 9, 2);
    }
    put_le(buf+EPOCH, e->epoch, 4);
    put_le(buf+SEQ, e->seq, 8);
    put_le(buf+TIME, e->time_ns, 8);
    memcpy(buf+CIRCUIT, &e->circuit, 32);
    memcpy(buf+TRACE, &e->trace, 32);
    e->hash = chain(prev, buf);
    memcpy(buf+BODY, &e->hash, 32);
}

/* On entry `e` holds the preceding entry. The recorded decision must be
 * the one its raw rounds produce; it is never taken on trust. */
static sg_error decode(const uint8_t *buf, uint64_t seq, sg_entry *e) {
    sg_digest hash = chain(&e->hash, buf);
    unsigned order = buf[ORDER], rounds = buf[ROUNDS], count = buf[COUNT];
    uint64_t epoch = get_le(buf+EPOCH, 4);
    if (memcmp(&hash, buf+BODY, sizeof hash) || memcmp(buf, "SGL1", 4) || buf[ZERO] ||
        get_le(buf+SEQ, 8) != seq || buf[BACKEND] > SG_AIE_DEVICE || order > SG_HIGH_FIRST ||
        !count || count > 3 || rounds > 3 || rounds < count) return SG_CORRUPT;
    if (rounds == count) {
        if (epoch != (seq ? (uint64_t)e->epoch+1 : 0)) return SG_CORRUPT;
        sg_start(&e->state, order);
    } else if (!seq || epoch != e->epoch || order != e->state.order ||
               e->state.status != SG_HOLD || e->state.rounds+count != rounds) return SG_CORRUPT;
    for (unsigned j = 0; j < 3; ++j) {
        unsigned v = (unsigned)get_le(buf+RAW+2*j, 2);
        if (v > (j < count ? 4095 : 0)) return SG_CORRUPT;
        for (unsigned h = 0; j < count && h < 4; ++h)
            e->state.raw[rounds-count+j].samples[h] = (v >> (3*h)) & 7;
    }
    e->state.rounds = rounds;
    TRY(sg_rebuild(&e->state));
    if (e->state.status != buf[STATUS] || e->state.candidates != buf[CANDIDATES] ||
        memcmp(e->state.reports, buf+REPORTS, 3)) return SG_CORRUPT;
    e->seq = seq;
    e->time_ns = get_le(buf+TIME, 8);
    e->epoch = (uint32_t)epoch;
    e->count = count;
    e->backend = buf[BACKEND];
    memcpy(&e->circuit, buf+CIRCUIT, 32);
    memcpy(&e->trace, buf+TRACE, 32);
    e->hash = hash;
    return SG_OK;
}

/* Constant work at any history length. Checks each entry of the epoch up
 * to `seq` against its predecessor's hash. Checking all of them in turn
 * checks the entire chain. */
static sg_error read_entry(int fd, uint64_t seq, sg_entry *out) {
    uint8_t buf[WINDOW*SG_LOG_ENTRY];
    unsigned last = seq < WINDOW ? (unsigned)seq : WINDOW-1, i = last;
    uint64_t first = seq-last;
    size_t size = (last+1)*SG_LOG_ENTRY;
    if (pread(fd, buf, size, (off_t)(first*SG_LOG_ENTRY)) != (ssize_t)size) return SG_IO;
    while (i && buf[i*SG_LOG_ENTRY+ROUNDS] != buf[i*SG_LOG_ENTRY+COUNT]) --i;
    if (!i && first) return SG_CORRUPT;
    sg_entry e = {0};
    if (i) {
        const uint8_t *prev = buf+(i-1)*SG_LOG_ENTRY;
        memcpy(&e.hash, prev+BODY, sizeof e.hash);
        e.epoch = (uint32_t)get_le(prev+EPOCH, 4);
    }
    for (; i <= last; ++i) TRY(decode(buf+i*SG_LOG_ENTRY, first+i, &e));
    *out = e;
    return SG_OK;
}

static int lock(int fd, int how) {
    int rc;
    do rc = flock(fd, how); while (rc && errno == EINTR);
    return rc;
}

/* A partial tail is an append that never reported success. Anything that
 * does not begin like an entry is someone else's file: leave it alone.
 * Readers release the lock at once, since whole entries never change. */
static sg_error open_log(const char *path, bool write, int *out, uint64_t *entries, unsigned *torn) {
    int fd = open(path, (write ? O_RDWR|O_CREAT : O_RDONLY)|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC, 0600);
    if (fd < 0) return SG_IO;
    struct stat info;
    sg_error rc = SG_IO;
    if (!fstat(fd, &info) && S_ISREG(info.st_mode) && !lock(fd, write ? LOCK_EX : LOCK_SH) &&
        !fstat(fd, &info)) {
        *entries = (uint64_t)info.st_size/SG_LOG_ENTRY;
        *torn = (unsigned)(info.st_size%SG_LOG_ENTRY);
        uint8_t head[4];
        size_t n = *torn < 4 ? *torn : 4;
        if (pread(fd, head, n, info.st_size-*torn) == (ssize_t)n)
            rc = memcmp(head, "SGL1", n) || (!write && !*entries) ? SG_CORRUPT : SG_OK;
        if (!write) lock(fd, LOCK_UN);
    }
    if (rc) close(fd);
    else *out = fd;
    return rc;
}

static int settle(int fd) {
#ifdef F_FULLFSYNC /* On Darwin fsync alone leaves data in the drive's cache. */
    if (!fcntl(fd, F_FULLFSYNC)) return 0;
#endif
    return fsync(fd);
}

static int settle_parent(const char *path) {
    const char *cut = strrchr(path, '/');
    char *dir = cut ? strndup(path, cut == path ? 1 : (size_t)(cut-path)) : strdup(".");
    int fd = dir ? open(dir, O_RDONLY|O_CLOEXEC) : -1;
    free(dir);
    if (fd < 0) return -1;
    int rc = fsync(fd);
    close(fd);
    return rc;
}

static sg_error append(sg_runtime *rt, int fd, uint64_t n, const char *path, sg_order order,
                       bool renew, const sg_round *rounds, size_t count, sg_clock clock,
                       void *user, sg_entry *e, sg_stats *stats) {
    if (n) TRY(read_entry(fd, n-1, e));
    sg_digest prev = e->hash;
    if (!n || renew) {
        if (e->epoch == UINT32_MAX) return SG_LIMIT;
        if (n) ++e->epoch;
        sg_start(&e->state, order);
    } else if (e->state.order != order) return SG_INVALID;
    TRY(run(rt, &(sg_tape){0}, &e->state, rounds, count, &e->circuit, &e->trace, stats));
    e->seq = n;
    e->time_ns = clock ? clock(user) : 0;
    e->count = (uint8_t)count;
    e->backend = (uint8_t)rt->backend;
    uint8_t buf[SG_LOG_ENTRY];
    encode(e, &prev, buf);
    off_t end = (off_t)(n*SG_LOG_ENTRY);
    if (!n && settle_parent(path)) return SG_IO;
    /* Also covers any shorter fragment left by an interrupted append. */
    if (pwrite(fd, buf, sizeof buf, end) == (ssize_t)sizeof buf && !settle(fd)) return SG_OK;
    /* Withdraw it: a caller told of failure may submit the evidence again. */
    (void)!ftruncate(fd, end);
    return SG_IO;
}

sg_error sg_log_append(sg_runtime *rt, const char *path, sg_order order, bool renew,
                       const sg_round *rounds, size_t count, sg_clock clock, void *user,
                       sg_entry *out, sg_stats *stats) {
    if (!rt || !path || !*path || (unsigned)order > SG_HIGH_FIRST || !rounds || !count ||
        count > 3 || !out) return SG_INVALID;
    for (size_t j = 0; j < count; ++j)
        for (unsigned h = 0; h < 4; ++h) if (rounds[j].samples[h] > 7) return SG_INVALID;
    int fd;
    uint64_t n;
    unsigned torn;
    TRY(open_log(path, true, &fd, &n, &torn));
    sg_entry e = {0};
    sg_stats measured;
    sg_error rc = append(rt, fd, n, path, order, renew, rounds, count, clock, user, &e, &measured);
    close(fd);
    if (rc) return rc;
    *out = e;
    if (stats) *stats = measured;
    return SG_OK;
}

static sg_error open_read(const char *path, int *fd, uint64_t *entries, unsigned *torn) {
    return path && *path ? open_log(path, false, fd, entries, torn) : SG_INVALID;
}

sg_error sg_log_load(const char *path, uint64_t seq, sg_entry *out) {
    int fd;
    uint64_t n;
    unsigned torn;
    if (!out) return SG_INVALID;
    TRY(open_read(path, &fd, &n, &torn));
    if (seq == SG_LOG_HEAD) seq = n-1;
    sg_error rc = seq < n ? read_entry(fd, seq, out) : SG_INVALID;
    close(fd);
    return rc;
}

sg_error sg_log_replay(sg_runtime *rt, const char *path, uint64_t seq, sg_step *trace,
                       size_t capacity, unsigned *ticks) {
    if (!rt || !trace || !ticks) return SG_INVALID;
    sg_entry e;
    TRY(sg_log_load(path, seq, &e));
    sg_tape tape = {.copy = trace, .capacity = capacity};
    TRY(replay(rt, &e, &tape));
    *ticks = tape.ticks;
    return SG_OK;
}

sg_error sg_log_verify(sg_runtime *rt, const char *path, const sg_digest *anchor,
                       sg_log_info *info) {
    int fd;
    uint64_t n, clock = 0;
    if (!info) return SG_INVALID;
    *info = (sg_log_info){.anchor = SG_LOG_HEAD};
    TRY(open_read(path, &fd, &n, &info->torn));
    sg_error rc = SG_OK;
    while (info->entries < n) {
        sg_entry e;
        rc = read_entry(fd, info->entries, &e);
        if (!rc && rt) rc = replay(rt, &e, &(sg_tape){0});
        if (rc) break;
        ++info->entries;
        info->epochs = (uint64_t)e.epoch+1;
        info->head = e.hash;
        if (anchor && !memcmp(anchor, &e.hash, sizeof e.hash)) info->anchor = e.seq;
        if (e.time_ns && e.time_ns < clock) ++info->clock_reversals;
        if (e.time_ns) clock = e.time_ns;
    }
    close(fd);
    return !rc && anchor && info->anchor == SG_LOG_HEAD ? SG_CORRUPT : rc;
}
