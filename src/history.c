#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include "system.h"
#include <errno.h>

/* SGL1: fixed-size entries, little-endian, appended and never rewritten.
 * An entry stores its inputs, the decision they led to and two digests.
 * Its hash covers the preceding hash, so no back pointer is stored. The
 * field and every tick are recomputed. An epoch has at most three rounds,
 * therefore any state needs at most the WINDOW entries ending there. */
enum { ORDER = 4, ROUNDS, COUNT, STATUS, CANDIDATES, REPORTS, BACKEND = 12, ZERO,
       RAW = 14, EPOCH = 20, SEQ = 24, TIME = 32, CIRCUIT = 40, TRACE = 72,
       BODY = 104, WINDOW = 4, CHUNK = 240 };
typedef char entry_layout[SG_LOG_ENTRY == BODY+sizeof(sg_digest) ? 1 : -1];

static void put_le(uint8_t *p, uint64_t v, unsigned n) {
    for (unsigned i = 0; i < n; ++i) p[i] = (uint8_t)(v >> (8*i));
}
static uint64_t get_le(const uint8_t *p, unsigned n) {
    uint64_t v = 0;
    for (unsigned i = 0; i < n; ++i) v |= (uint64_t)p[i] << (8*i);
    return v;
}

static void words(sg_sha *h, const uint64_t *w, unsigned n) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    sg_sha_add(h, w, 8*(size_t)n);
#else
    for (unsigned i = 0; i < n; ++i) {
        uint8_t buf[8];
        put_le(buf, w[i], 8);
        sg_sha_add(h, buf, 8);
    }
#endif
}

/* Digests cover planes of this many words. A larger plane needs a new format. */
typedef char plane_layout[SG_WORDS == 6 ? 1 : -1];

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
 * to `seq` against its predecessor's hash. */
static sg_error read_entry(int fd, uint64_t seq, sg_entry *out) {
    uint8_t buf[WINDOW*SG_LOG_ENTRY];
    unsigned last = seq < WINDOW ? (unsigned)seq : WINDOW-1, i = last;
    uint64_t first = seq-last;
    size_t size = (last+1)*SG_LOG_ENTRY;
    if (sg_os.pread(fd, buf, size, (off_t)(first*SG_LOG_ENTRY)) != (ssize_t)size) return SG_IO;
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

/* The witness holds the only head the log may have. Before an append it
 * names the next head too, so an interrupted append leaves one of two known
 * logs and a truncated or extended log is never mistaken for one. Writes
 * alternate between two slots, and an append flushes each of its own before
 * it succeeds: a torn write leaves the other intact. */
enum { PENDING = 4, TURN = 8, ENTRIES = 16, HEAD = 24, NEXT = 56, SEAL = 88, SLOT = SEAL+32 };
typedef struct {
    uint64_t turn, entries;
    sg_digest head, next;
    bool pending;
} witness;

enum access { READ, WRITE, CREATE };
typedef struct {
    int fd, held; /* the log and its witness, -1 if absent */
    bool created; /* there was no log before this call */
    uint64_t entries;
    unsigned torn;
    sg_digest head;
    witness w;
    sg_error agrees;
    char name[SG_PATH]; /* of the witness */
} store;

static bool witness_path(const sg_log *log, char name[SG_PATH]) {
    return sg_format(name, SG_PATH, "%s%s", log->witness ? log->witness : log->path,
                     log->witness ? "" : ".head") < SG_PATH;
}

static int open_file(const char *path, int how) {
    return sg_os.open(path, how|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC, 0600);
}

static sg_digest seal(const uint8_t *buf) {
    sg_sha h;
    sg_sha_start(&h);
    sg_sha_add(&h, buf, SEAL);
    return sg_sha_end(&h);
}

enum written { NOTHING, PART, WHOLE };
/* Writes the next record into the other slot. A write that stops in the
 * middle may still have put every byte that differed, so its outcome is
 * reported apart from a write that left nothing. */
static enum written put_witness(int fd, witness *w) {
    uint8_t buf[SLOT] = "SGW1";
    ++w->turn;
    buf[PENDING] = w->pending;
    put_le(buf+TURN, w->turn, 8);
    put_le(buf+ENTRIES, w->entries, 8);
    memcpy(buf+HEAD, &w->head, 32);
    memcpy(buf+NEXT, &w->next, 32);
    sg_digest sum = seal(buf);
    memcpy(buf+SEAL, &sum, 32);
    ssize_t n = sg_os.pwrite(fd, buf, sizeof buf, (off_t)(w->turn%2*SLOT));
    return n == (ssize_t)sizeof buf ? WHOLE : n > 0 ? PART : NOTHING;
}

static bool same_file(const struct stat *a, const struct stat *b) {
    return a->st_dev == b->st_dev && a->st_ino == b->st_ino;
}

/* No witness is SG_WITNESS, and so is one whose first record, always in the
 * second slot, was never completed. The log itself is SG_INVALID: each would
 * overwrite the other. Any other file is SG_CORRUPT. */
static sg_error get_witness(int fd, witness *w, const struct stat *log) {
    static const uint8_t blank[SLOT];
    uint8_t both[2*SLOT] = {0};
    struct stat info;
    if (sg_os.fstat(fd, &info)) return SG_IO;
    if (same_file(&info, log)) return SG_INVALID;
    if (!S_ISREG(info.st_mode)) return SG_CORRUPT;
    ssize_t n = sg_os.pread(fd, both, sizeof both, 0);
    /* Read under the log's lock, so anything short of its size is an error. */
    if (n != (info.st_size < (off_t)sizeof both ? info.st_size : (off_t)sizeof both)) return SG_IO;
    /* Only check whole slots. A missing last byte can be zero in the
     * initialized buffer and make an interrupted first record look valid. */
    for (unsigned i = 0; (i+1)*SLOT <= (size_t)n; ++i) {
        const uint8_t *buf = both+i*SLOT;
        sg_digest sum = seal(buf);
        uint64_t turn = get_le(buf+TURN, 8);
        if (memcmp(buf, "SGW1", 4) || memcmp(&sum, buf+SEAL, 32) || turn <= w->turn) continue;
        *w = (witness){.turn = turn, .entries = get_le(buf+ENTRIES, 8), .pending = buf[PENDING]};
        memcpy(&w->head, buf+HEAD, 32);
        memcpy(&w->next, buf+NEXT, 32);
    }
    /* Even the first complete record extends the file to the end of slot two. */
    if (w->turn) return info.st_size == (off_t)sizeof both ? SG_OK : SG_CORRUPT;
    const uint8_t *first = both+SLOT;
    size_t magic = n <= SLOT ? 0 : n < SLOT+4 ? (size_t)n-SLOT : 4;
    return info.st_size <= 2*SLOT && !memcmp(both, blank, SLOT) &&
           (!memcmp(first, "SGW1", magic) || !memcmp(first, blank, SLOT)) ? SG_WITNESS : SG_CORRUPT;
}

static bool agrees(const store *s) {
    const witness *w = &s->w;
    if (s->entries == w->entries && !memcmp(&s->head, &w->head, 32)) return !s->torn || w->pending;
    return w->pending && !s->torn && s->entries == w->entries+1 && !memcmp(&s->head, &w->next, 32);
}

/* Whether an open file is still the one of that name. Its link count does not
 * tell: on exFAT and FAT a removed file keeps it. */
static bool named(const char *path, const struct stat *info) {
    struct stat now;
    int fd = open_file(path, O_RDONLY);
    bool same = fd >= 0 && !sg_os.fstat(fd, &now) && same_file(&now, info);
    if (fd >= 0) sg_os.close(fd);
    return same;
}

/* Remove an empty log we created. The log is still locked, so no other
 * writer is using it. If it has lost its name, that may be another file's
 * by now. */
static void close_store(const sg_log *log, store *s) {
    struct stat info;
    if (s->created && !sg_os.fstat(s->fd, &info) && !info.st_size && named(log->path, &info))
        sg_os.unlink(log->path);
    if (s->held >= 0) sg_os.close(s->held);
    if (s->fd >= 0) sg_os.close(s->fd);
}

/* Opens the log and waits for its lock. CREATE makes one that is absent. An
 * empty log may have been removed meanwhile, as above. Then start over, since
 * what was opened is no longer the one of that name. The limit is for a file
 * system that never gives a file the same number twice. */
static bool open_log(const char *path, enum access how, store *s, struct stat *info) {
    int flags = how == READ ? O_RDONLY : O_RDWR;
    for (unsigned tries = 0; tries < 1000; ++tries) {
        s->fd = open_file(path, flags);
        bool absent = s->fd < 0 && errno == ENOENT && how == CREATE;
        if (absent) s->fd = open_file(path, flags|O_CREAT);
        if (s->fd < 0 || sg_os.fstat(s->fd, info) || !S_ISREG(info->st_mode) ||
            sg_lock(s->fd, how == READ ? LOCK_SH : LOCK_EX) || sg_os.fstat(s->fd, info)) return false;
        if (info->st_size || named(path, info)) {
            s->created = absent;
            return true;
        }
        sg_os.close(s->fd);
    }
    s->fd = -1;
    return false;
}

/* Whether the end of the log is an append the pending witness names, which
 * never completed. It may have left part of the entry, or, on some file
 * systems after a power cut, the length it gained with zeros. A whole entry
 * in that place whose own hash fails then counts as torn. One that holds
 * together is another writer's, and stays to be refused. */
static sg_error unfinished(store *s, bool *ours) {
    const witness *w = &s->w;
    *ours = false;
    if (!w->pending) return SG_OK;
    if (!s->torn && s->entries == w->entries+1 && memcmp(&s->head, &w->next, 32)) {
        uint8_t buf[32+SG_LOG_ENTRY] = {0}, *entry = buf+32;
        size_t n = w->entries ? sizeof buf : SG_LOG_ENTRY;
        off_t at = (off_t)(w->entries*SG_LOG_ENTRY);
        if (sg_os.pread(s->fd, buf+sizeof buf-n, n, at+SG_LOG_ENTRY-(off_t)n) != (ssize_t)n)
            return SG_IO;
        sg_digest hash = chain((const sg_digest *)buf, entry);
        if (memcmp(buf, &w->head, 32) || !memcmp(&hash, entry+BODY, 32)) return SG_OK;
        s->entries = w->entries;
        s->torn = SG_LOG_ENTRY;
        memcpy(&s->head, buf, 32);
    }
    *ours = s->entries == w->entries && !memcmp(&s->head, &w->head, 32);
    return SG_OK;
}

/* Anything that does not begin like an entry is someone else's file: leave
 * it alone. Log and witness are read under one lock. Readers then release
 * it, since whole entries never change. `agrees` is left to the caller so
 * that damage inside the log can be reported first. */
static sg_error open_store(const sg_log *log, enum access how, store *s) {
    *s = (store){.fd = -1, .held = -1};
    if (!log || !log->path || !*log->path || (log->witness && !*log->witness)) return SG_INVALID;
    if (!witness_path(log, s->name)) return SG_IO;
    struct stat info;
    sg_error rc = SG_IO;
    if (open_log(log->path, how, s, &info)) {
        s->entries = (uint64_t)info.st_size/SG_LOG_ENTRY;
        s->torn = (unsigned)(info.st_size%SG_LOG_ENTRY);
        off_t end = info.st_size-s->torn;
        uint8_t magic[4];
        size_t n = s->torn < 4 ? s->torn : 4;
        if (sg_os.pread(s->fd, magic, n, end) == (ssize_t)n &&
            (!s->entries || sg_os.pread(s->fd, &s->head, 32, end-32) == 32))
            rc = SG_OK;
        s->held = open_file(s->name, how == READ ? O_RDONLY : O_RDWR);
        s->agrees = s->held >= 0 ? get_witness(s->held, &s->w, &info) :
                    errno == ENOENT ? SG_WITNESS : SG_IO;
        if (s->agrees == SG_IO) rc = SG_IO; /* there, but unreadable: no judgement either way */
        bool ours = false;
        if (!rc && !s->agrees) rc = unfinished(s, &ours);
        if (!rc && ((memcmp(magic, "SGL1", n) && !ours) || (how != CREATE && !s->entries)))
            rc = SG_CORRUPT;
        if (!s->agrees && !agrees(s)) s->agrees = SG_WITNESS;
        /* A new log has nothing to witness yet. */
        if (s->agrees == SG_WITNESS && !s->w.turn && !s->entries && !s->torn) s->agrees = SG_OK;
        if (how == READ) sg_lock(s->fd, LOCK_UN);
    }
    if (rc) close_store(log, s);
    return rc;
}

/* Equal prefixes through the final slash need only one directory flush.
 * Different spellings of the same directory can cost a second flush. */
static size_t prefix(const char *path) {
    const char *cut = sg_last(path, '/');
    return cut ? (size_t)(cut-path)+1 : 0;
}

/* Make a witness state durable, or with NULL the one already there. Creates
 * the file if needed. A previous adoption may have left a visible witness
 * without flushing its name. A fresh copy may have two such names. */
static bool declare(const sg_log *log, store *s, const witness *w) {
    if (w) {
        uint64_t turn = s->w.turn;
        s->w = *w;
        s->w.turn = turn;
        if (s->held < 0) s->held = open_file(s->name, O_RDWR|O_CREAT|O_EXCL);
        if (s->held < 0 || put_witness(s->held, &s->w) != WHOLE) return false;
    }
    if (sg_settle(s->held) || sg_settle_name(s->name)) return false;
    size_t n = prefix(log->path);
    return (n == prefix(s->name) && !memcmp(log->path, s->name, n)) || !sg_settle_name(log->path);
}

static sg_error append(sg_runtime *rt, const sg_log *log, store *s, uint64_t at, sg_order order,
                       bool renew, const sg_round *rounds, size_t count, sg_clock clock,
                       void *user, sg_entry *e, sg_stats *stats) {
    uint64_t n = s->entries;
    if (n) TRY(read_entry(s->fd, n-1, e));
    TRY(s->agrees);
    if (at != SG_LOG_HEAD && at != n) return SG_STALE;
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
    /* The pending writer may have left either a new entry or a truncation
     * withdrawing it. Make the observed log durable before replacing the
     * intent. Preserve the newest witness slot before we overwrite its
     * fallback, even if the last writer's final flush failed. */
    if (s->w.pending && sg_settle(s->fd)) return SG_IO;
    if (s->w.turn && sg_settle(s->held)) return SG_IO;
    witness intent = {.entries = n, .head = prev, .next = e->hash, .pending = true};
    if (!declare(log, s, &intent)) return SG_IO;
    /* Also covers any shorter fragment left by an interrupted append. The
     * final record is flushed too: the intent it replaces would also accept
     * the log without this entry. Once that record is written the entry
     * stays, since the witness may already name it. */
    if (sg_os.pwrite(s->fd, buf, sizeof buf, end) == (ssize_t)sizeof buf && !sg_settle(s->fd)) {
        s->w = (witness){.turn = s->w.turn, .entries = n+1, .head = e->hash};
        enum written written = put_witness(s->held, &s->w);
        /* The record may have been written in part and still name the entry:
         * the bytes it did not reach may already have held the right ones.
         * Its seal then holds, and nothing may remove what it names. A part
         * that does not seal leaves the intent as the newest whole record,
         * which accepts the log with the entry as well. Either way the entry
         * stays, as after a failed flush; only a write that left no byte
         * allows withdrawing it. */
        if (written == WHOLE) return sg_settle(s->held) ? SG_IO : SG_OK;
        if (written == PART) return SG_IO;
    }
    /* Withdraw it, so that the log is as it was. */
    (void)!sg_os.ftruncate(s->fd, end);
    return SG_IO;
}

sg_error sg_log_append(sg_runtime *rt, const sg_log *log, uint64_t at, sg_order order,
                       bool renew, const sg_round *rounds, size_t count, sg_clock clock,
                       void *user, sg_entry *out, sg_stats *stats) {
    if (!rt || (unsigned)order > SG_HIGH_FIRST || !rounds || !count || count > 3 || !out)
        return SG_INVALID;
    for (size_t j = 0; j < count; ++j)
        for (unsigned h = 0; h < 4; ++h) if (rounds[j].samples[h] > 7) return SG_INVALID;
    store s;
    TRY(open_store(log, CREATE, &s));
    sg_entry e = {0};
    sg_stats measured;
    sg_error rc = append(rt, log, &s, at, order, renew, rounds, count, clock, user, &e, &measured);
    close_store(log, &s);
    if (rc) return rc;
    *out = e;
    if (stats) *stats = measured;
    return SG_OK;
}

/* Entries in order, CHUNK at a time. */
typedef struct {
    const store *s;
    uint64_t first, have;
    uint8_t buf[CHUNK*SG_LOG_ENTRY];
} cursor;
static const uint8_t *entry_at(cursor *c, uint64_t seq) {
    if (seq-c->first >= c->have) {
        uint64_t left = c->s->entries-seq;
        size_t size = (left < CHUNK ? left : CHUNK)*SG_LOG_ENTRY;
        c->have = 0;
        if (sg_os.pread(c->s->fd, c->buf, size, (off_t)(seq*SG_LOG_ENTRY)) != (ssize_t)size)
            return NULL;
        c->first = seq;
        c->have = size/SG_LOG_ENTRY;
    }
    return c->buf+(seq-c->first)*SG_LOG_ENTRY;
}

/* The witnessed head vouches for every entry whose hash leads to it. */
static sg_error load(const store *s, uint64_t seq, sg_entry *out) {
    if (seq == SG_LOG_HEAD) seq = s->entries-1;
    if (seq >= s->entries) return SG_INVALID;
    sg_entry e;
    TRY(read_entry(s->fd, seq, &e));
    sg_digest hash = e.hash;
    cursor c;
    c.s = s;
    c.first = c.have = 0;
    while (++seq < s->entries) {
        const uint8_t *buf = entry_at(&c, seq);
        if (!buf) return SG_IO;
        hash = chain(&hash, buf);
        if (memcmp(&hash, buf+BODY, sizeof hash)) return SG_CORRUPT;
    }
    if (memcmp(&hash, &s->head, sizeof hash)) return SG_CORRUPT;
    TRY(s->agrees);
    *out = e;
    return SG_OK;
}

sg_error sg_log_load(const sg_log *log, uint64_t seq, sg_entry *out) {
    if (!out) return SG_INVALID;
    store s;
    TRY(open_store(log, READ, &s));
    sg_error rc = load(&s, seq, out);
    close_store(log, &s);
    return rc;
}

sg_error sg_log_replay(sg_runtime *rt, const sg_log *log, uint64_t seq, sg_step *trace,
                       size_t capacity, unsigned *ticks) {
    if (!rt || !trace || !ticks) return SG_INVALID;
    sg_entry e;
    TRY(sg_log_load(log, seq, &e));
    sg_tape tape = {.copy = trace, .capacity = capacity};
    TRY(replay(rt, &e, &tape));
    *ticks = tape.ticks;
    return SG_OK;
}

static sg_error walk(sg_runtime *rt, const store *s, const sg_digest *anchor,
                     sg_log_visit visit, void *user, sg_log_info *info) {
    uint64_t clock = 0;
    sg_entry e = {0};
    cursor c;
    c.s = s;
    c.first = c.have = 0;
    info->torn = s->torn;
    while (info->entries < s->entries) {
        const uint8_t *buf = entry_at(&c, info->entries);
        if (!buf) return SG_IO;
        TRY(decode(buf, info->entries, &e));
        if (rt) {
            sg_error rc = replay(rt, &e, &(sg_tape){0});
            if (rc == SG_FOREIGN) ++info->foreign;
            else TRY(rc);
        }
        ++info->entries;
        info->epochs = (uint64_t)e.epoch+1;
        info->head = e.hash;
        if (anchor && !memcmp(anchor, &e.hash, sizeof e.hash)) info->anchor = e.seq;
        if (e.time_ns && e.time_ns < clock) ++info->clock_reversals;
        if (e.time_ns) clock = e.time_ns;
        if (visit) visit(user, &e);
    }
    return memcmp(&info->head, &s->head, 32) ? SG_CORRUPT : SG_OK;
}

sg_error sg_log_verify(sg_runtime *rt, const sg_log *log, const sg_digest *anchor,
                       sg_log_visit visit, void *user, sg_log_info *info) {
    if (!info) return SG_INVALID;
    *info = (sg_log_info){.anchor = SG_LOG_HEAD};
    store s;
    TRY(open_store(log, READ, &s));
    sg_error rc = walk(rt, &s, anchor, visit, user, info);
    info->witnessed = !rc && !s.agrees;
    if (!rc && anchor && info->anchor == SG_LOG_HEAD) rc = SG_CORRUPT;
    /* A copy may travel without its witness. A hash then speaks for it. */
    if (!rc && s.agrees && (!anchor || s.held >= 0)) rc = s.agrees;
    if (!rc && info->foreign && !info->witnessed) rc = SG_FOREIGN;
    close_store(log, &s);
    return rc;
}

sg_error sg_log_adopt(const sg_log *log, sg_log_info *info) {
    if (!info) return SG_INVALID;
    *info = (sg_log_info){.anchor = SG_LOG_HEAD};
    store s;
    TRY(open_store(log, WRITE, &s));
    sg_error rc = walk(NULL, &s, NULL, NULL, NULL, info);
    if (!rc && (!s.agrees || (s.agrees == SG_WITNESS && !s.w.turn))) {
        witness w = {.entries = s.entries, .head = s.head, .pending = s.torn != 0};
        /* The caller may have just copied this log. Settle its contents
         * before its witness can vouch for them. */
        if (sg_settle(s.fd) || !declare(log, &s, s.agrees ? &w : NULL)) rc = SG_IO;
    } else if (!rc) rc = s.agrees;
    info->witnessed = !rc;
    close_store(log, &s);
    return rc;
}
