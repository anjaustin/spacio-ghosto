#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;
enum { E = SG_LOG_ENTRY, LONG = 48, MOST = 8 };
static char dir[1024], path[1040], other[1040], held[1060], lent[1060];
static const sg_log here = {.path = path}, there = {.path = other};
static sg_runtime *scalar, *host;

static uint64_t tick(void *user) { return *(uint64_t *)user; }

static void hashes(void) {
    static const struct { const char *text; unsigned repeat; const char *digest; } known[] = {
        {"", 1, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"abc", 1, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 1,
         "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
        {"a", 1000000, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"}
    };
    for (unsigned k = 0; k < 4; ++k) {
        sg_sha h;
        sg_sha_start(&h);
        for (unsigned i = 0; i < known[k].repeat; ++i)
            sg_sha_add(&h, known[k].text, strlen(known[k].text));
        sg_digest d = sg_sha_end(&h);
        char hex[65];
        for (unsigned i = 0; i < 32; ++i) snprintf(hex+2*i, 3, "%02x", d.b[i]);
        CHECK(!strcmp(hex, known[k].digest));
    }
    /* Every length across the padding boundary, split at every position. */
    uint8_t data[130];
    for (unsigned i = 0; i < sizeof data; ++i) data[i] = (uint8_t)(17*i+3);
    for (unsigned n = 0; n <= sizeof data; ++n) {
        sg_sha whole;
        sg_sha_start(&whole);
        sg_sha_add(&whole, data, n);
        sg_digest want = sg_sha_end(&whole);
        for (unsigned cut = 0; cut <= n; ++cut) {
            sg_sha h;
            sg_sha_start(&h);
            sg_sha_add(&h, data, cut);
            sg_sha_add(&h, data+cut, n-cut);
            sg_digest got = sg_sha_end(&h);
            CHECK(!memcmp(&got, &want, sizeof got));
        }
    }
}

/* Favor words that name a pin, so sessions hold, finish early and conflict. */
static unsigned report_word(unsigned v) {
    static const uint8_t pick[] = {8, 8, 8, 8, 8, 8, 1, 0};
    return pick[v & 7];
}

static void store(const char *name, const uint8_t *data, size_t n) {
    int fd = open(name, O_WRONLY|O_CREAT|O_TRUNC, 0600);
    CHECK(fd >= 0 && write(fd, data, n) == (ssize_t)n && !close(fd));
}
static size_t fetch(const char *name, uint8_t *data, size_t most) {
    int fd = open(name, O_RDONLY);
    CHECK(fd >= 0);
    ssize_t n = read(fd, data, most);
    CHECK(n >= 0 && !close(fd));
    return (size_t)n;
}

static void lend(void) {
    uint8_t w[512];
    size_t n = fetch(held, w, sizeof w);
    store(lent, w, n);
}

/* Record a long mixed history beside plain in-memory sessions. Afterwards
 * recover every state, and every tick on three executors, from the file. */
static void reconstruct(void) {
    static sg_session states[LONG];
    static sg_step traces[LONG][SG_TICKS], again[SG_TICKS];
    static unsigned ticks[LONG];
    sg_runtime *model;
    OK(sg_open(&model, SG_AIE_MODEL));
    sg_session s;
    uint32_t seed = 1;
    unsigned epochs = 0, early = 0;
    uint64_t total = 0;
    sg_entry e = {0};
    for (unsigned i = 0; i < LONG; ++i) {
        seed = seed*1664525u+1013904223u;
        bool renew = !i || s.status != SG_HOLD || !(seed >> 16 & 15);
        sg_order order = renew ? seed >> 20 & 1 : s.order;
        if (renew) { sg_start(&s, order); ++epochs; }
        unsigned count = 1+(seed >> 24)%(3-s.rounds);
        sg_round r[3];
        for (unsigned j = 0; j < count; ++j) {
            r[j] = code(report_word(seed >> (4*j+5)));
            r[j].samples[seed >> (j+9) & 3] ^= 1u << (seed >> (j+13))%3; /* minority bit */
        }
        /* The expected trace comes from direct execution of the same call. */
        sg_session before = s;
        sg_stats m, n;
        OK(sg_observe(scalar, &s, r, count, &m));
        bool split = s.rounds == 2 && s.status == SG_READY;
        ticks[i] = (unsigned)m.ticks;
        if (split) {
            OK(sg_compile_recovery(&scalar->program, &s, before.rounds));
            OK(sg_execute(scalar, &scalar->program, &before.field, traces[i], SG_TICKS, NULL));
            memcpy(traces[i]+ticks[i]-3, scalar->trace, 3*sizeof(sg_step));
            ++early;
        } else memcpy(traces[i], scalar->trace, ticks[i]*sizeof(sg_step));
        OK(sg_log_append(i & 1 ? scalar : host, &here, SG_LOG_HEAD, order, renew, r, count, tick, &(uint64_t){1000+i},
                         &e, &n));
        CHECK(e.seq == i && e.epoch+1 == epochs && e.count == count && e.time_ns == 1000+i);
        CHECK(same(&e.state, &s) && !memcmp(&m, &n, sizeof m));
        /* The trace digest, from its definition: 18 little-endian words a tick. */
        sg_sha h;
        sg_sha_start(&h);
        for (unsigned t = 0; t < ticks[i]; ++t) {
            const sg_plane *planes[] = {&traces[i][t].active, &traces[i][t].bits, &traces[i][t].pending};
            for (unsigned k = 0; k < 3*8*SG_WORDS; ++k) {
                uint8_t byte = (uint8_t)(planes[k/48]->w[k%48/8] >> (8*(k%8)));
                sg_sha_add(&h, &byte, 1);
            }
        }
        sg_digest want = sg_sha_end(&h);
        CHECK(!memcmp(&want, &e.trace, 32));
        states[i] = s;
        total += ticks[i];
    }
    CHECK(early > 2 && epochs > 10);
    sg_runtime *all[] = {scalar, host, model};
    for (unsigned i = 0; i < LONG; ++i) {
        sg_entry past;
        OK(sg_log_load(&here, i, &past));
        CHECK(past.seq == i && same(&past.state, &states[i]));
        for (unsigned k = 0; k < 3; ++k) {
            unsigned n = 0;
            OK(sg_log_replay(all[k], &here, i, again, SG_TICKS, &n));
            CHECK(n == ticks[i] && !memcmp(again, traces[i], n*sizeof(sg_step)));
            CHECK(sg_log_replay(all[k], &here, i, again, n-1, &n) == SG_LIMIT);
        }
        sg_log_info info;
        OK(sg_log_verify(NULL, &here, &past.hash, NULL, NULL, &info));
        CHECK(info.entries == LONG && info.anchor == i && info.epochs == epochs);
        CHECK(!info.clock_reversals && !info.torn && !memcmp(&info.head, &e.hash, 32));
    }
    sg_log_info info;
    for (unsigned k = 0; k < 3; ++k) OK(sg_log_verify(all[k], &here, NULL, NULL, NULL, &info));
    sg_entry out;
    CHECK(sg_log_load(&here, LONG, &out) == SG_INVALID);
    struct stat st;
    CHECK(!stat(path, &st) && st.st_size == LONG*E);
    CHECK(!unlink(path) && !unlink(held));
    sg_close(model);
    printf("history: %u entries in %u epochs, every state and all %" PRIu64
           " ticks recovered on 3 executors from %u bytes\n", LONG, epochs, total, LONG*E);
}

/* Fixed inputs give a fixed head. If this changes, so did the format or a
 * compiled circuit, and logs already written can no longer be replayed. */
static void pinned(void) {
    sg_round r[] = {code(11), code(8), code(8)};
    sg_entry e;
    OK(sg_log_append(scalar, &here, SG_LOG_HEAD, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    OK(sg_log_append(scalar, &here, SG_LOG_HEAD, SG_LOW_FIRST, false, r+1, 2, NULL, NULL, &e, NULL));
    OK(sg_log_append(scalar, &here, SG_LOG_HEAD, SG_HIGH_FIRST, true, r+1, 2, NULL, NULL, &e, NULL));
    char hex[65];
    for (unsigned i = 0; i < 32; ++i) snprintf(hex+2*i, 3, "%02x", e.hash.b[i]);
    if (strcmp(hex, "2134996157c7c3f736f1225e7366df8d06cf2aae61f4b736ce89c0899172ec66")) { fprintf(stderr, "log head changed: %s\n", hex); exit(1); }
    fixed_file(path, "0109040fba9fda9c9418d9f5a454fc6b6583a4c3f43c5d665d613f5ad9277cd6");
    fixed_file(held, "f630c95172eceee47aa4fea858510459ebad43e4546ff0f2709fa609877edfa7");
    CHECK(!unlink(path) && !unlink(held));
}

/* Five entries: hold, hold, ready | hold, ready. */
static unsigned sample(uint8_t log[MOST*E]) {
    sg_round r[] = {code(11), code(8), code(8), code(8), code(8)};
    sg_entry e;
    for (unsigned i = 0; i < 5; ++i)
        OK(sg_log_append(host, &here, SG_LOG_HEAD, SG_LOW_FIRST, i == 3, r+i, 1, tick, &(uint64_t){100-i}, &e, NULL));
    CHECK(e.state.status == SG_READY && e.state.rounds == 2 && e.epoch == 1);
    CHECK(fetch(path, log, MOST*E) == 5*E);
    return 5;
}

static void tamper(void) {
    static uint8_t log[MOST*E], bad[MOST*E];
    unsigned n = sample(log);
    sg_log_info info;
    sg_entry e;
    OK(sg_log_verify(host, &here, NULL, NULL, NULL, &info));
    CHECK(info.clock_reversals == 4);
    sg_digest head = info.head;
    CHECK(info.witnessed && !info.foreign);
    lend();
    for (unsigned i = 0; i < 8*n*E; ++i) {
        memcpy(bad, log, n*E);
        bad[i/8] ^= 1u << (i%8);
        store(other, bad, n*E);
        CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_CORRUPT && info.entries == i/(8*E));
    }
    /* Remove, duplicate or exchange whole entries. */
    for (unsigned i = 0; i+1 < n; ++i) {
        memcpy(bad, log, i*E);
        memcpy(bad+i*E, log+(i+1)*E, (n-i-1)*E);
        store(other, bad, (n-1)*E);
        CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_CORRUPT);
        memcpy(bad, log, n*E);
        memcpy(bad+(i+1)*E, log+i*E, E);
        store(other, bad, n*E);
        CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_CORRUPT);
    }
    /* Forgeries with valid hashes: the decision is recomputed, the circuit
     * and trace are run again. Chain checking alone cannot see the latter. */
    static const struct { unsigned at; sg_error chain, replay; } forged[] = {
        {5, SG_CORRUPT, SG_CORRUPT}, {7, SG_CORRUPT, SG_CORRUPT}, {8, SG_CORRUPT, SG_CORRUPT},
        {9, SG_CORRUPT, SG_CORRUPT}, {10, SG_CORRUPT, SG_CORRUPT}, {11, SG_CORRUPT, SG_CORRUPT}, {13, SG_CORRUPT, SG_CORRUPT}, {20, SG_CORRUPT, SG_CORRUPT},
        {24, SG_CORRUPT, SG_CORRUPT}, {32, SG_WITNESS, SG_WITNESS}, {12, SG_WITNESS, SG_WITNESS},
        {40, SG_WITNESS, SG_WITNESS}, {72, SG_WITNESS, SG_MISMATCH}
    };
    for (unsigned i = 0; i < n; ++i) for (unsigned k = 0; k < sizeof forged/sizeof *forged; ++k) {
        memcpy(bad, log, n*E);
        bad[i*E+forged[k].at] ^= 1;
        rehash(bad, i, n);
        store(other, bad, n*E);
        CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == forged[k].chain);
        CHECK(sg_log_verify(host, &there, NULL, NULL, NULL, &info) == forged[k].replay);
        CHECK(info.entries == (forged[k].replay == SG_WITNESS ? n : i) && !info.witnessed);
    }
    /* Minority evidence changed, entry consistently rerun. Rollback too. Both
     * are valid histories. Only a head kept elsewhere tells them apart: the
     * true witness refuses them, one that was itself replaced cannot. */
    sg_round r = code(8);
    r.samples[0] ^= 1;
    store(other, log, (n-1)*E);
    CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_WITNESS);
    CHECK(sg_log_load(&there, SG_LOG_HEAD, &e) == SG_WITNESS && sg_log_load(&there, 0, &e) == SG_WITNESS);
    CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_WITNESS);
    CHECK(sg_log_adopt(&there, &info) == SG_WITNESS && !unlink(lent));
    CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_WITNESS);
    OK(sg_log_adopt(&there, &info));
    CHECK(info.witnessed && info.entries == n-1);
    OK(sg_log_verify(host, &there, NULL, NULL, NULL, &info));
    CHECK(sg_log_verify(host, &there, &head, NULL, NULL, &info) == SG_CORRUPT && info.anchor == SG_LOG_HEAD);
    OK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, false, &r, 1, tick, &(uint64_t){96}, &e, NULL));
    OK(sg_log_verify(host, &there, NULL, NULL, NULL, &info));
    CHECK(sg_log_verify(host, &there, &head, NULL, NULL, &info) == SG_CORRUPT);
    OK(sg_log_verify(host, &here, &head, NULL, NULL, &info));
    CHECK(info.anchor == n-1);
    /* A genuine copy without its witness is accepted on the hash alone. */
    store(other, log, n*E);
    CHECK(!unlink(lent) && sg_log_load(&there, 0, &e) == SG_WITNESS);
    OK(sg_log_verify(NULL, &there, &head, NULL, NULL, &info));
    CHECK(!info.witnessed);
    /* A log from another build stays authentic. It is counted, not refused. */
    memcpy(bad, log, n*E);
    bad[2*E+40] ^= 1;
    rehash(bad, 2, n);
    store(other, bad, n*E);
    OK(sg_log_adopt(&there, &info));
    OK(sg_log_verify(host, &there, NULL, NULL, NULL, &info));
    CHECK(info.foreign == 1 && info.witnessed && info.entries == n);
    static sg_step trace[SG_TICKS];
    unsigned ticks;
    CHECK(sg_log_replay(host, &there, 2, trace, SG_TICKS, &ticks) == SG_FOREIGN);
    /* Without its witness only a hash speaks for it, and that does not cover running it. */
    sg_digest copied = info.head;
    CHECK(!unlink(lent));
    CHECK(sg_log_verify(host, &there, &copied, NULL, NULL, &info) == SG_FOREIGN);
    CHECK(info.foreign == 1 && !info.witnessed && info.anchor == n-1);
    OK(sg_log_verify(NULL, &there, &copied, NULL, NULL, &info));
    CHECK(!unlink(other) && !unlink(path) && !unlink(held));
    printf("tamper: %u bit flips, reordering, forged decisions, circuits and traces; "
           "anchored rollback and rewrite\n", 8*n*E);
}

/* An entry as an attacker would write it: the decision that follows from the
 * rounds, under any counts, epoch and order. `rehash` then completes it. */
static void compose(uint8_t *log, unsigned at, unsigned epoch, unsigned rounds, unsigned count) {
    sg_session s;
    sg_start(&s, SG_LOW_FIRST);
    s.rounds = rounds;
    for (unsigned j = 0; j < rounds; ++j) s.raw[j] = code(8);
    OK(sg_rebuild(&s));
    uint8_t *e = memset(log+at*E, 0, E);
    memcpy(e, "SGL1", 4);
    e[4] = s.order;
    e[5] = rounds;
    e[6] = count;
    e[7] = s.status;
    e[8] = s.candidates;
    memcpy(e+9, s.reports, 3);
    for (unsigned j = 0; j < count; ++j) { e[14+2*j] = 0; e[15+2*j] = 14; } /* 0, 0, 0, 7 */
    e[20] = epoch;
    e[24] = at;
}

/* Entries that break one rule each and are consistent in everything else. */
static void forgeries(void) {
    static uint8_t log[MOST*E], bad[MOST*E];
    sg_log_info info;
    sg_entry e;
    /* Hold after one round, then ready after two; a whole epoch; the start of one. */
    compose(log, 0, 0, 1, 1);
    compose(log, 1, 0, 2, 1);
    compose(log, 2, 1, 3, 3);
    compose(log, 3, 2, 1, 1);
    rehash(log, 0, 4);
    store(other, log, 4*E);
    OK(sg_log_adopt(&there, &info));
    OK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info));
    CHECK(info.entries == 4 && info.epochs == 3);
    static const struct { uint8_t entry, at, value; } rule[] = {
        {1, 0, 's'}, {1, 1, 's'}, {1, 2, 's'}, {1, 3, '2'}, /* the four letters */
        {1, 12, 5}, {3, 12, 255},  /* no such executor */
        {3, 4, 2}, {1, 4, 1},      /* no such order; another one within an epoch */
        {3, 6, 0}, {2, 6, 4},      /* no rounds, too many */
        {3, 15, 16+14}, {3, 16, 1}, {3, 19, 128} /* evidence beyond the rounds */
    };
    for (unsigned k = 0; k < sizeof rule/sizeof *rule; ++k) {
        memcpy(bad, log, 4*E);
        bad[rule[k].entry*E+rule[k].at] = rule[k].value;
        rehash(bad, rule[k].entry, 4);
        store(other, bad, 4*E);
        CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_CORRUPT);
        CHECK(info.entries == rule[k].entry);
    }
    for (unsigned k = 0; k < 5; ++k) {
        memcpy(bad, log, 4*E);
        unsigned at = 3;
        if (k == 0) compose(bad, 3, 2, 0, 0);           /* an entry without any round */
        if (k == 1) compose(bad, at = 2, 0, 3, 1);      /* a third report after the decision */
        if (k == 2) compose(bad, at = 0, 0, 2, 1);      /* a history without a beginning */
        if (k == 3) { compose(bad, at = 2, 1, 3, 3); bad[2*E+5] = bad[2*E+6] = 4; }
        if (k == 4) {                                   /* two reports on hold, then two more */
            sg_session s = {.rounds = 2, .raw = {code(11), code(8)}};
            OK(sg_rebuild(&s));
            CHECK(s.status == SG_HOLD);
            compose(bad, 2, 1, 2, 2);
            memcpy(bad+2*E+9, s.reports, 3);
            bad[2*E+7] = s.status;
            bad[2*E+8] = s.candidates;
            bad[2*E+14] = 63;
            compose(bad, 3, 1, 2, 2);
            bad[3*E+5] = 4;
        }
        rehash(bad, at < 2 ? at : 2, 4);
        store(other, bad, 4*E);
        CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_CORRUPT && info.entries == at);
    }
    /* An epoch has no more than three entries, so its first is always near. */
    for (unsigned i = 0; i < 6; ++i) compose(bad, i, 0, i ? 2 : 1, 1);
    rehash(bad, 0, 6);
    store(other, bad, 6*E);
    for (unsigned i = 4; i < 6; ++i) CHECK(sg_log_load(&there, i, &e) == SG_CORRUPT);
    /* Damage after the entry that is read: the head no longer vouches for it. */
    store(other, log, 4*E);
    OK(sg_log_load(&there, 0, &e));
    for (unsigned i = E; i < 4*E; ++i) {
        memcpy(bad, log, 4*E);
        bad[i] ^= 1;
        store(other, bad, 4*E);
        CHECK(sg_log_load(&there, 0, &e) == SG_CORRUPT);
    }
    /* Something that is not a file in the place of the witness. */
    store(other, log, 4*E);
    CHECK(!unlink(lent) && !mkdir(lent, 0700));
    CHECK(sg_log_verify(NULL, &there, NULL, NULL, NULL, &info) == SG_CORRUPT && info.entries == 4);
    CHECK(!rmdir(lent) && !unlink(other));
    printf("forgeries: %u entries with valid hashes that break one rule, damage after the one read\n",
           (unsigned)(sizeof rule/sizeof *rule)+7);
}

static void refusals(void) {
    static uint8_t log[MOST*E], now[MOST*E];
    unsigned n = sample(log);
    sg_entry e, kept;
    sg_round r = code(8), bad = {{0,8,0,0}};
    OK(sg_log_load(&here, SG_LOG_HEAD, &kept));
    e = kept;
    CHECK(sg_log_append(host, &here, SG_LOG_HEAD, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_SEALED);
    CHECK(sg_log_append(host, &here, SG_LOG_HEAD, SG_HIGH_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_INVALID);
    CHECK(sg_log_append(host, &here, SG_LOG_HEAD, SG_LOW_FIRST, true, &bad, 1, NULL, NULL, &e, NULL) == SG_INVALID);
    CHECK(sg_log_append(host, &here, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 4, NULL, NULL, &e, NULL) == SG_INVALID);
    sg_runtime *none;
    OK(sg_open(&none, SG_AIE_DEVICE));
    CHECK(sg_log_append(none, &here, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_UNAVAILABLE);
    CHECK(!none->tape);
    sg_close(none);
    CHECK(!memcmp(&e, &kept, sizeof e));
    CHECK(fetch(path, now, sizeof now) == n*E && !memcmp(now, log, n*E));
    /* A bad argument must not even create a file, and is found before a stale position. */
    for (unsigned h = 0; h < 4; ++h) {
        bad = r;
        bad.samples[h] = 8;
        CHECK(sg_log_append(host, &there, h, SG_LOW_FIRST, false, &bad, 1, NULL, NULL, &e, NULL) == SG_INVALID);
        CHECK(access(other, F_OK) && sg_log_load(&there, 0, &e) == SG_IO);
    }

    /* Never touch a file that is not a log, whatever its length. */
    sg_session s;
    CHECK(access(other, F_OK));
    OK(sg_update(host, other, SG_LOG_HEAD, SG_LOW_FIRST, &r, 1, &s, NULL));
    for (unsigned size = 76; size <= 3*E; size += size == 76 ? E-76 : 34) {
        memset(now, 'x', sizeof now);
        if (size != 76) store(other, now, size);
        size_t had = fetch(other, log, sizeof log);
        CHECK(had == size && sg_log_load(&there, SG_LOG_HEAD, &e) == SG_CORRUPT);
        CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_CORRUPT);
        CHECK(fetch(other, now, sizeof now) == had && !memcmp(now, log, had));
    }
    /* A device could take every entry and keep none. */
    CHECK(sg_log_append(host, &(sg_log){"/dev/null", lent}, SG_LOG_HEAD, SG_LOW_FIRST, false, &r, 1, NULL, NULL,
                        &e, NULL) == SG_IO && access(lent, F_OK));
    for (unsigned at = 0; at < 4; ++at) { /* all four letters count */
        memcpy(now, "SGL1", 4);
        now[at] ^= 3;
        store(other, now, 40);
        CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_CORRUPT);
        CHECK(fetch(other, log, sizeof log) == 40 && !memcmp(now, log, 40));
    }
    CHECK(sg_update(host, path, SG_LOG_HEAD, SG_LOW_FIRST, &r, 1, &s, NULL) == SG_CORRUPT);
    CHECK(!unlink(other) && !symlink("log", other));
    CHECK(sg_log_load(&there, 0, &e) == SG_IO);
    CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_IO);
    char name[1060];
    snprintf(name, sizeof name, "%s.lock", path);
    CHECK(!unlink(name) && !unlink(path) && !unlink(held));
    snprintf(name, sizeof name, "%s.lock", other);
    CHECK(!unlink(name) && !unlink(other));
    puts("refusals: sealed, order, samples, device, foreign files, links");
}

static sg_error check(sg_log_info *info) {
    sg_entry e;
    sg_error a = sg_log_load(&there, SG_LOG_HEAD, &e), b = sg_log_load(&there, 0, &e);
    sg_error c = sg_log_verify(NULL, &there, NULL, NULL, NULL, info);
    CHECK(a == b && b == c);
    return c;
}

static void reseal(uint8_t *slot) {
    sg_sha h;
    sg_sha_start(&h);
    sg_sha_add(&h, slot, 88);
    sg_digest sum = sg_sha_end(&h);
    memcpy(slot+88, &sum, 32);
}

/* Every state an interrupted append can leave is accepted and the next
 * append proceeds. The same bytes without that interruption are refused. */
static void witnessing(void) {
    enum { SLOT = 120 };
    static uint8_t log[MOST*E], now[MOST*E], done[2*SLOT], open_[2*SLOT], w[512];
    unsigned n = sample(log);
    sg_log_info info;
    sg_entry e;
    sg_round r = code(8);
    CHECK(fetch(held, done, sizeof done) == sizeof done);
    /* The commit is in slot 0. Without it the intent in slot 1 is current. */
    CHECK(done[8] == 2*n && done[SLOT+8] == 2*n-1 && !done[4] && done[SLOT+4]);
    memcpy(open_, done, sizeof open_);
    memset(open_, 0, SLOT);
    memcpy(now, log, n*E);
    /* A valid entry nobody committed: same epoch rules, correct hashes. */
    memcpy(now+n*E, log+(n-2)*E, E);
    now[n*E+20] = 2;
    now[n*E+24] = n;
    rehash(now, n, n+1);
    static uint8_t rival[MOST*E];
    memcpy(rival, log, n*E);
    rival[(n-1)*E+32] ^= 1;
    rehash(rival, n-1, n);
    for (unsigned interrupted = 0; interrupted < 2; ++interrupted) {
        sg_error maybe = interrupted ? SG_OK : SG_WITNESS;
        store(lent, interrupted ? open_ : done, sizeof done);
        store(other, log, n*E);
        OK(check(&info));
        for (unsigned cut = 1; cut < E; ++cut) {
            store(other, log, (n-1)*E+cut);
            CHECK(check(&info) == maybe && info.torn == cut && info.entries == n-1);
            store(other, now, n*E+cut);
            CHECK(check(&info) == SG_WITNESS);
        }
        store(other, log, (n-1)*E);
        CHECK(check(&info) == maybe);
        store(other, log, (n-2)*E);
        CHECK(check(&info) == SG_WITNESS);
        store(other, now, (n+1)*E);
        CHECK(check(&info) == SG_WITNESS && info.entries == n+1);
        store(other, rival, n*E);
        CHECK(check(&info) == SG_WITNESS && info.entries == n);
        CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_WITNESS);
        CHECK(fetch(other, w, 0) == 0 && fetch(lent, w, sizeof w) == sizeof done);
        CHECK(!memcmp(w, interrupted ? open_ : done, sizeof done));
    }
    /* Bytes that begin no entry are excused only after the log the witness
     * names, not after another of the same length. */
    store(lent, open_, sizeof open_);
    memcpy(rival, log, (n-1)*E);
    memset(rival+(n-1)*E, 'x', 9);
    store(other, rival, (n-1)*E+9);
    CHECK(check(&info) == SG_OK && info.torn == 9 && info.entries == n-1);
    rival[(n-2)*E+32] ^= 1;
    rehash(rival, n-2, n-1);
    store(other, rival, (n-1)*E+9);
    CHECK(check(&info) == SG_CORRUPT);
    for (unsigned cut = 0; cut <= E; cut += 17) { /* ends with the entry landed */
        store(lent, open_, sizeof open_);
        store(other, log, (n-1)*E+cut);
        OK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL));
        OK(check(&info));
        CHECK(!info.torn && info.entries == n+(cut == E));
        CHECK(fetch(lent, w, sizeof w) == sizeof done && !(w[8] > w[SLOT+8] ? w[4] : w[SLOT+4]));
    }
    /* Some file systems keep the length an interrupted append gained through
     * a power cut, but not its data, which reads as zeros. */
    static uint8_t zeroed[MOST*E];
    for (unsigned kept = 0; kept < E; kept += 8) {
        memcpy(zeroed, log, n*E);
        memset(zeroed+(n-1)*E+kept, 0, E-kept);
        store(lent, done, sizeof done);
        store(other, zeroed, n*E);
        CHECK(check(&info) == SG_CORRUPT);
        store(lent, open_, sizeof open_);
        CHECK(check(&info) == SG_OK && info.torn == E && info.entries == n-1 && info.witnessed);
        OK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL));
        OK(check(&info));
        CHECK(!info.torn && info.entries == n);
    }
    for (unsigned at = 0; at < 32; at += 31) { /* an entry whose own hash fails at one end is torn too */
        memcpy(zeroed, log, n*E);
        zeroed[n*E-32+at] ^= 1;
        store(lent, open_, sizeof open_);
        store(other, zeroed, n*E);
        CHECK(check(&info) == SG_OK && info.torn == E && info.entries == n-1);
    }
    memcpy(zeroed, log, n*E);
    memset(zeroed+(n-1)*E, 0, E);
    for (unsigned at = 0; at < 32; ++at) { /* but only after the head the witness names */
        memcpy(w, open_, sizeof open_);
        w[SLOT+24+at] ^= 1;
        reseal(w+SLOT);
        store(lent, w, sizeof open_);
        store(other, zeroed, n*E);
        CHECK(check(&info) == SG_CORRUPT);
    }
    /* Damage to one slot never locks out an intact log. A witness that is
     * empty, foreign, or a link is refused and left as it was. */
    store(other, log, n*E);
    for (unsigned i = 0; i < 8*sizeof done; ++i) {
        memcpy(w, done, sizeof done);
        w[i/8] ^= 1u << (i%8);
        store(lent, w, sizeof done);
        OK(check(&info));
    }
    store(lent, w, 0);
    CHECK(check(&info) == SG_WITNESS);
    memset(w, 'x', 300);
    for (unsigned size = 1; size <= 300; size += 23) {
        store(lent, w, size);
        CHECK(check(&info) == SG_CORRUPT && sg_log_adopt(&there, &info) == SG_CORRUPT);
        CHECK(!unlink(other));
        CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_CORRUPT);
        uint8_t same_[512];
        CHECK(access(other, F_OK) && fetch(lent, same_, sizeof same_) == size && !memcmp(same_, w, size));
        store(other, log, n*E);
    }
    /* A first record that was never completed is as good as none, whether the
     * file is short or already has its full length. One more byte, or other
     * content after the blank slot, makes it someone else's file. */
    memset(w, 0, sizeof w);
    for (unsigned cut = 0; cut <= SLOT; ++cut) {
        memcpy(w+SLOT, done+SLOT, cut);
        store(lent, w, SLOT+cut);
        CHECK(check(&info) == (cut < SLOT ? SG_WITNESS : SG_OK));
        if (cut && cut < 4) continue;
        store(lent, w, 2*SLOT);
        CHECK(check(&info) == (cut < SLOT ? SG_WITNESS : SG_OK));
    }
    memset(w, 0, sizeof w);
    store(lent, w, 2*SLOT+1);
    CHECK(check(&info) == SG_CORRUPT);
    /* A valid first slot at the wrong file length must be left alone. */
    {
        uint8_t copy[4*SLOT] = {0}, after[sizeof copy+1];
        memcpy(copy, done, sizeof done);
        for (unsigned size = SLOT; size <= sizeof copy; ++size) {
            if (size == sizeof done) continue;
            store(lent, copy, size);
            CHECK(check(&info) == SG_CORRUPT && sg_log_adopt(&there, &info) == SG_CORRUPT);
            CHECK(sg_log_load(&there, SG_LOG_HEAD, &e) == SG_CORRUPT);
            CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_CORRUPT);
            CHECK(fetch(lent, after, sizeof after) == size && !memcmp(after, copy, size));
            CHECK(fetch(other, now, sizeof now) == n*E && !memcmp(now, log, n*E));
        }
        store(lent, done, sizeof done);
        OK(check(&info));
    }
    for (unsigned at = 0; at < SLOT+4; at += 41) {
        w[at] = 'x';
        for (unsigned size = SLOT+4; size <= 2*SLOT; size += 29) {
            store(lent, w, size);
            CHECK(check(&info) == SG_CORRUPT);
        }
        w[at] = 0;
    }
    for (unsigned at = 0; at < 4; ++at) { /* begun like a record, but for one letter */
        memcpy(w+SLOT, "SGW1", 4);
        w[SLOT+at] ^= 3;
        store(lent, w, 2*SLOT);
        CHECK(check(&info) == SG_CORRUPT);
    }
    /* Numbers count in full: a record may be numbered 2^56, but one numbered 0
     * is none, whatever its hash. */
    for (unsigned at = 0; at < 3; ++at) {
        memcpy(w, done, sizeof done);
        memset(w+SLOT, 0, SLOT);
        if (at != 1) memset(w+8, 0, 8);
        if (at < 2) w[at ? 23 : 15] = 1; /* the highest byte of its turn, or of the entries */
        reseal(w);
        store(lent, w, 2*SLOT);
        CHECK(check(&info) == (at == 0 ? SG_OK : at == 1 ? SG_WITNESS : SG_CORRUPT));
        if (at) continue;
        OK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL));
        OK(check(&info));
        CHECK(info.entries == n+1);
        CHECK(fetch(lent, w, sizeof w) == sizeof done && w[15] == 1 && w[SLOT+15] == 1); /* and goes on from there */
        store(other, log, n*E);
    }
    CHECK(!unlink(lent) && !symlink("log.head", lent) && check(&info) == SG_IO && !unlink(lent));
    /* A deleted log cannot be restarted under its old witness. */
    store(lent, done, sizeof done);
    CHECK(!unlink(other));
    CHECK(sg_log_append(host, &there, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_WITNESS);
    CHECK(access(other, F_OK));
    /* A witness in another place is the only one consulted. */
    sg_log moved = {path, lent};
    OK(sg_log_load(&moved, SG_LOG_HEAD, &e));
    OK(sg_log_append(host, &moved, SG_LOG_HEAD, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL));
    OK(sg_log_load(&moved, SG_LOG_HEAD, &e));
    CHECK(sg_log_load(&here, SG_LOG_HEAD, &e) == SG_WITNESS);
    CHECK(!unlink(lent) && !unlink(path) && !unlink(held));
    puts("witness: every interrupted append accepted, its look-alikes refused, damage and relocation");
}

/* A first append that is refused leaves no log, nor a witness, and one that
 * could not go on leaves no log. A file that was there stays. */
static void beginnings(void) {
    static uint8_t log[MOST*E], now[MOST*E];
    sg_round r = code(8);
    sg_entry e;
    sg_log_info info;
    CHECK(sg_log_append(host, &here, 5, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_STALE);
    CHECK(access(path, F_OK) && access(held, F_OK));
    sg_runtime *none;
    OK(sg_open(&none, SG_AIE_DEVICE));
    CHECK(sg_log_append(none, &here, 0, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_UNAVAILABLE);
    CHECK(access(path, F_OK) && access(held, F_OK));
    sg_close(none);
    char nowhere[1100], spelled[1100];
    snprintf(nowhere, sizeof nowhere, "%s/none/log.head", dir);
    snprintf(spelled, sizeof spelled, "%s/./log", dir);
    CHECK(sg_log_append(host, &(sg_log){path, nowhere}, 0, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_IO);
    CHECK(access(path, F_OK));
    /* The log as its own witness, by its name, another spelling and a second link. */
    const char *const same_file[] = {path, spelled, other};
    for (unsigned i = 0; i < 2; ++i) {
        CHECK(sg_log_append(host, &(sg_log){path, same_file[i]}, SG_LOG_HEAD, SG_LOW_FIRST, false, &r, 1, NULL,
                            NULL, &e, NULL) == SG_INVALID);
        CHECK(access(path, F_OK));
    }
    OK(sg_log_append(host, &here, 0, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL));
    size_t n = fetch(path, log, sizeof log);
    CHECK(!link(path, other));
    for (unsigned i = 0; i < 3; ++i) {
        const sg_log one = {path, same_file[i]};
        CHECK(sg_log_append(host, &one, SG_LOG_HEAD, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_INVALID);
        CHECK(sg_log_load(&one, SG_LOG_HEAD, &e) == SG_INVALID && sg_log_adopt(&one, &info) == SG_INVALID);
        CHECK(sg_log_verify(NULL, &one, NULL, NULL, NULL, &info) == SG_INVALID);
        CHECK(fetch(path, now, sizeof now) == n && !memcmp(log, now, n));
    }
    CHECK(!unlink(other) && !unlink(path) && !unlink(held));
    /* An interruption can leave an empty log. Only an append takes it for one. */
    store(path, log, 0);
    CHECK(sg_log_load(&here, SG_LOG_HEAD, &e) == SG_CORRUPT);
    CHECK(sg_log_append(host, &here, 1, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_STALE);
    CHECK(fetch(path, now, sizeof now) == 0 && access(held, F_OK));
    OK(sg_log_append(host, &here, 0, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL));
    OK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info));
    CHECK(info.witnessed && info.entries == 1 && !unlink(path) && !unlink(held));
    /* Only a time before the last known one is a reversal. */
    const uint64_t times[] = {5, 5, 0, 4, 4, 5};
    for (unsigned i = 0; i < 6; ++i)
        OK(sg_log_append(host, &here, i, SG_LOW_FIRST, true, &r, 1, tick, &(uint64_t){times[i]}, &e, NULL));
    OK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info));
    CHECK(info.entries == 6 && info.clock_reversals == 1 && !unlink(path) && !unlink(held));
    puts("beginnings: a refused first append leaves nothing; a log is never its own witness");
}

static void relative_names(void) {
    int back = open(".", O_RDONLY);
    CHECK(back >= 0 && !chdir(dir) && !mkdir("w", 0700));
    /* No directory prefix, then distinct prefixes of equal length. */
    const sg_log logs[] = {{"log", NULL}, {"./log", "w/head"}};
    sg_round r = code(8);
    sg_entry e;
    sg_log_info info;
    OK(sg_log_append(host, logs, 0, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL));
    CHECK(!rename("log.head", "w/head"));
    OK(sg_log_append(host, logs+1, 1, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL));
    OK(sg_log_verify(host, logs+1, NULL, NULL, NULL, &info));
    CHECK(info.entries == 2 && info.witnessed);
    /* Remove read permission first on the witness directory, then the log's.
     * Darwin can still flush each through a search-only descriptor. */
    unsigned entries = 2;
    if (geteuid()) {
        for (unsigned i = 0; i < 2; ++i) {
            const char *name = i ? "." : "w";
            CHECK(!chmod(name, 0300));
            sg_error rc = sg_log_append(host, logs+1, entries, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL);
            int fd = open(name, O_RDONLY|O_DIRECTORY);
            CHECK(fd >= 0 ? !close(fd) : errno == EACCES);
            CHECK(!chmod(name, 0700));
            bool accessible = fd >= 0;
#if defined(__APPLE__) && defined(O_SEARCH)
            accessible = true;
#endif
            CHECK(rc == (accessible ? SG_OK : SG_IO));
            entries += accessible;
            OK(sg_log_verify(host, logs+1, NULL, NULL, NULL, &info));
            CHECK(info.entries == entries && info.witnessed);
        }
    }
    OK(sg_log_verify(host, logs+1, NULL, NULL, NULL, &info));
    CHECK(info.entries == entries && info.witnessed);
    CHECK(!unlink("log") && !unlink("w/head") && !rmdir("w"));
    CHECK(!fchdir(back) && !close(back));
}

/* Twice: the witness beside the log, then in the SG_WITNESS directory. Half of
 * the writers name a position the log never reaches. Those that find no log
 * yet make one and take it away again, under the others. */
static void processes(const char *exe) {
    char apart[1060], file[1080];
    snprintf(apart, sizeof apart, "%s/apart", dir);
    snprintf(file, sizeof file, "%s/log.head", apart);
    CHECK(!mkdir(apart, 0700) && !unsetenv("SG_WITNESS"));
    for (unsigned place = 0; place < 2; ++place) {
        if (place) CHECK(!setenv("SG_WITNESS", apart, 1));
        pid_t pid[48];
        posix_spawn_file_actions_t quiet;
        CHECK(!posix_spawn_file_actions_init(&quiet));
        CHECK(!posix_spawn_file_actions_addopen(&quiet, 1, "/dev/null", O_WRONLY, 0));
        CHECK(!posix_spawn_file_actions_addopen(&quiet, 2, "/dev/null", O_WRONLY, 0));
        char *const args[] = {(char *)exe, "renew", path, "000000000111", NULL};
        char *const refused[] = {(char *)exe, "--at", "99", "renew", path, "000000000111", NULL};
        for (unsigned i = 0; i < 48; ++i)
            CHECK(!posix_spawn(pid+i, exe, &quiet, NULL, i & 1 ? args : refused, environ));
        posix_spawn_file_actions_destroy(&quiet);
        for (unsigned i = 0; i < 48; ++i) {
            int status;
            CHECK(waitpid(pid[i], &status, 0) == pid[i] && WIFEXITED(status) && WEXITSTATUS(status) == !(i & 1));
        }
        sg_log log = {path, place ? file : NULL};
        sg_log_info info;
        OK(sg_log_verify(scalar, &log, NULL, NULL, NULL, &info));
        CHECK(info.entries == 24 && info.epochs == 24 && info.witnessed && !info.clock_reversals);
        CHECK(!access(held, F_OK) == !place && !unlink(place ? file : held) && !unlink(path));
    }
    CHECK(!rmdir(apart));
    puts("processes: 24 concurrent writers among 24 refused, one unbroken chain, witness beside the log and apart");
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    CHECK(snprintf(dir, sizeof dir, "%s.history.XXXXXX", argv[1]) < (int)sizeof dir && mkdtemp(dir));
    snprintf(path, sizeof path, "%s/log", dir);
    snprintf(other, sizeof other, "%s/other", dir);
    snprintf(held, sizeof held, "%s.head", path);
    snprintf(lent, sizeof lent, "%s.head", other);
    OK(sg_open(&scalar, SG_SCALAR));
    OK(sg_open(&host, HOST));
    hashes();
    pinned();
    reconstruct();
    tamper();
    forgeries();
    refusals();
    witnessing();
    beginnings();
    relative_names();
    processes(argv[1]);
    sg_close(scalar);
    sg_close(host);
    CHECK(!rmdir(dir));
    return 0;
}
