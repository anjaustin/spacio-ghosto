#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include <fcntl.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;
enum { E = SG_LOG_ENTRY, LONG = 48, MOST = 8 };
static char dir[1024], path[1040], other[1040];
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

/* What an attacker who knows the format can do: restore every hash. */
static void rehash(uint8_t *log, unsigned from, unsigned entries) {
    sg_digest prev = {{0}};
    if (from) memcpy(&prev, log+from*E-32, 32);
    for (unsigned i = from; i < entries; ++i) {
        sg_sha h;
        sg_sha_start(&h);
        sg_sha_add(&h, &prev, 32);
        sg_sha_add(&h, log+i*E, E-32);
        prev = sg_sha_end(&h);
        memcpy(log+i*E+E-32, &prev, 32);
    }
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
        OK(sg_log_append(i & 1 ? scalar : host, path, order, renew, r, count, tick, &(uint64_t){1000+i},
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
        OK(sg_log_load(path, i, &past));
        CHECK(past.seq == i && same(&past.state, &states[i]));
        for (unsigned k = 0; k < 3; ++k) {
            unsigned n = 0;
            OK(sg_log_replay(all[k], path, i, again, SG_TICKS, &n));
            CHECK(n == ticks[i] && !memcmp(again, traces[i], n*sizeof(sg_step)));
            CHECK(sg_log_replay(all[k], path, i, again, n-1, &n) == SG_LIMIT);
        }
        sg_log_info info;
        OK(sg_log_verify(NULL, path, &past.hash, &info));
        CHECK(info.entries == LONG && info.anchor == i && info.epochs == epochs);
        CHECK(!info.clock_reversals && !info.torn && !memcmp(&info.head, &e.hash, 32));
    }
    sg_log_info info;
    for (unsigned k = 0; k < 3; ++k) OK(sg_log_verify(all[k], path, NULL, &info));
    sg_entry out;
    CHECK(sg_log_load(path, LONG, &out) == SG_INVALID);
    struct stat st;
    CHECK(!stat(path, &st) && st.st_size == LONG*E);
    CHECK(!unlink(path));
    sg_close(model);
    printf("history: %u entries in %u epochs, every state and all %" PRIu64
           " ticks recovered on 3 executors from %u bytes\n", LONG, epochs, total, LONG*E);
}

/* Fixed inputs give a fixed head. If this changes, so did the format or a
 * compiled circuit, and logs already written can no longer be replayed. */
static void pinned(void) {
    sg_round r[] = {code(11), code(8), code(8)};
    sg_entry e;
    OK(sg_log_append(scalar, path, SG_LOW_FIRST, false, r, 1, NULL, NULL, &e, NULL));
    OK(sg_log_append(scalar, path, SG_LOW_FIRST, false, r+1, 2, NULL, NULL, &e, NULL));
    OK(sg_log_append(scalar, path, SG_HIGH_FIRST, true, r+1, 2, NULL, NULL, &e, NULL));
    char hex[65];
    for (unsigned i = 0; i < 32; ++i) snprintf(hex+2*i, 3, "%02x", e.hash.b[i]);
    if (strcmp(hex, "2134996157c7c3f736f1225e7366df8d06cf2aae61f4b736ce89c0899172ec66")) { fprintf(stderr, "log head changed: %s\n", hex); exit(1); }
    CHECK(!unlink(path));
}

/* Five entries: hold, hold, ready | hold, ready. */
static unsigned sample(uint8_t log[MOST*E]) {
    sg_round r[] = {code(11), code(8), code(8), code(8), code(8)};
    sg_entry e;
    for (unsigned i = 0; i < 5; ++i)
        OK(sg_log_append(host, path, SG_LOW_FIRST, i == 3, r+i, 1, tick, &(uint64_t){100-i}, &e, NULL));
    CHECK(e.state.status == SG_READY && e.state.rounds == 2 && e.epoch == 1);
    CHECK(fetch(path, log, MOST*E) == 5*E);
    return 5;
}

static void tamper(void) {
    static uint8_t log[MOST*E], bad[MOST*E];
    unsigned n = sample(log);
    sg_log_info info;
    sg_entry e;
    OK(sg_log_verify(host, path, NULL, &info));
    CHECK(info.clock_reversals == 4);
    sg_digest head = info.head;
    for (unsigned i = 0; i < 8*n*E; ++i) {
        memcpy(bad, log, n*E);
        bad[i/8] ^= 1u << (i%8);
        store(other, bad, n*E);
        CHECK(sg_log_verify(NULL, other, NULL, &info) == SG_CORRUPT && info.entries == i/(8*E));
    }
    /* Remove, duplicate or exchange whole entries. */
    for (unsigned i = 0; i+1 < n; ++i) {
        memcpy(bad, log, i*E);
        memcpy(bad+i*E, log+(i+1)*E, (n-i-1)*E);
        store(other, bad, (n-1)*E);
        CHECK(sg_log_verify(NULL, other, NULL, &info) == SG_CORRUPT);
        memcpy(bad, log, n*E);
        memcpy(bad+(i+1)*E, log+i*E, E);
        store(other, bad, n*E);
        CHECK(sg_log_verify(NULL, other, NULL, &info) == SG_CORRUPT);
    }
    /* Forgeries with valid hashes: the decision is recomputed, the circuit
     * and trace are run again. Chain checking alone cannot see the latter. */
    static const struct { unsigned at; sg_error chain, replay; } forged[] = {
        {5, SG_CORRUPT, SG_CORRUPT}, {7, SG_CORRUPT, SG_CORRUPT}, {8, SG_CORRUPT, SG_CORRUPT},
        {9, SG_CORRUPT, SG_CORRUPT}, {13, SG_CORRUPT, SG_CORRUPT}, {20, SG_CORRUPT, SG_CORRUPT},
        {24, SG_CORRUPT, SG_CORRUPT}, {40, SG_OK, SG_FOREIGN}, {72, SG_OK, SG_MISMATCH}
    };
    for (unsigned i = 0; i < n; ++i) for (unsigned k = 0; k < sizeof forged/sizeof *forged; ++k) {
        memcpy(bad, log, n*E);
        bad[i*E+forged[k].at] ^= 1;
        rehash(bad, i, n);
        store(other, bad, n*E);
        CHECK(sg_log_verify(NULL, other, NULL, &info) == forged[k].chain);
        CHECK(sg_log_verify(host, other, NULL, &info) == forged[k].replay && info.entries == i);
    }
    /* Minority evidence changed, entry consistently rerun. Rollback too. Both
     * are valid histories. Only a head kept elsewhere tells them apart. */
    sg_round r = code(8);
    r.samples[0] ^= 1;
    store(other, log, (n-1)*E);
    OK(sg_log_verify(host, other, NULL, &info));
    CHECK(sg_log_verify(host, other, &head, &info) == SG_CORRUPT && info.anchor == SG_LOG_HEAD);
    OK(sg_log_append(host, other, SG_LOW_FIRST, false, &r, 1, tick, &(uint64_t){96}, &e, NULL));
    OK(sg_log_verify(host, other, NULL, &info));
    CHECK(sg_log_verify(host, other, &head, &info) == SG_CORRUPT);
    OK(sg_log_verify(host, path, &head, &info));
    CHECK(info.anchor == n-1 && !unlink(other) && !unlink(path));
    printf("tamper: %u bit flips, reordering, forged decisions, circuits and traces; "
           "anchored rollback and rewrite\n", 8*n*E);
}

static void refusals(void) {
    static uint8_t log[MOST*E], now[MOST*E];
    unsigned n = sample(log);
    sg_entry e, kept;
    sg_round r = code(8), bad = {{0,8,0,0}};
    OK(sg_log_load(path, SG_LOG_HEAD, &kept));
    e = kept;
    CHECK(sg_log_append(host, path, SG_LOW_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_SEALED);
    CHECK(sg_log_append(host, path, SG_HIGH_FIRST, false, &r, 1, NULL, NULL, &e, NULL) == SG_INVALID);
    CHECK(sg_log_append(host, path, SG_LOW_FIRST, true, &bad, 1, NULL, NULL, &e, NULL) == SG_INVALID);
    CHECK(sg_log_append(host, path, SG_LOW_FIRST, true, &r, 4, NULL, NULL, &e, NULL) == SG_INVALID);
    sg_runtime *none;
    OK(sg_open(&none, SG_AIE_DEVICE));
    CHECK(sg_log_append(none, path, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_UNAVAILABLE);
    CHECK(!none->tape);
    sg_close(none);
    CHECK(!memcmp(&e, &kept, sizeof e));
    CHECK(fetch(path, now, sizeof now) == n*E && !memcmp(now, log, n*E));
    /* A bad argument must not even create a file. */
    CHECK(sg_log_append(host, other, SG_LOW_FIRST, false, &bad, 1, NULL, NULL, &e, NULL) == SG_INVALID);
    CHECK(access(other, F_OK) && sg_log_load(other, 0, &e) == SG_IO);

    /* An append cut at any byte leaves the old head readable. The next
     * one replaces the fragment. A cut first entry holds no state. */
    for (unsigned cut = 1; cut < E; ++cut) {
        sg_log_info info;
        memcpy(now, log, n*E);
        memcpy(now+n*E, log, cut);
        store(other, now, n*E+cut);
        OK(sg_log_load(other, SG_LOG_HEAD, &e));
        CHECK(same(&e.state, &kept.state));
        OK(sg_log_verify(NULL, other, &kept.hash, &info));
        CHECK(info.torn == cut && info.entries == n);
        if (cut%27 == 1) {
            OK(sg_log_append(host, other, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL));
            OK(sg_log_verify(host, other, &kept.hash, &info));
            CHECK(!info.torn && info.entries == n+1);
        }
        store(other, log, cut);
        CHECK(sg_log_load(other, SG_LOG_HEAD, &e) == SG_CORRUPT);
    }
    /* Never touch a file that is not a log, whatever its length. */
    sg_session s;
    CHECK(!unlink(other));
    OK(sg_update(host, other, SG_LOW_FIRST, &r, 1, &s, NULL));
    for (unsigned size = 76; size <= 3*E; size += size == 76 ? E-76 : 34) {
        memset(now, 'x', sizeof now);
        if (size != 76) store(other, now, size);
        size_t had = fetch(other, log, sizeof log);
        CHECK(had == size && sg_log_load(other, SG_LOG_HEAD, &e) == SG_CORRUPT);
        CHECK(sg_log_append(host, other, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_CORRUPT);
        CHECK(fetch(other, now, sizeof now) == had && !memcmp(now, log, had));
    }
    CHECK(sg_update(host, path, SG_LOW_FIRST, &r, 1, &s, NULL) == SG_CORRUPT);
    CHECK(!unlink(other) && !symlink("log", other));
    CHECK(sg_log_load(other, 0, &e) == SG_IO);
    CHECK(sg_log_append(host, other, SG_LOW_FIRST, true, &r, 1, NULL, NULL, &e, NULL) == SG_IO);
    char name[1060];
    snprintf(name, sizeof name, "%s.lock", path);
    CHECK(!unlink(name) && !unlink(path));
    snprintf(name, sizeof name, "%s.lock", other);
    CHECK(!unlink(name) && !unlink(other));
    puts("refusals: sealed, order, samples, device, 135 torn tails, foreign files, links");
}

static void processes(const char *exe) {
    pid_t pid[24];
    posix_spawn_file_actions_t quiet;
    CHECK(!posix_spawn_file_actions_init(&quiet));
    CHECK(!posix_spawn_file_actions_addopen(&quiet, 1, "/dev/null", O_WRONLY, 0));
    char *const args[] = {(char *)exe, "renew", path, "000000000111", NULL};
    for (unsigned i = 0; i < 24; ++i) CHECK(!posix_spawn(pid+i, exe, &quiet, NULL, args, environ));
    posix_spawn_file_actions_destroy(&quiet);
    for (unsigned i = 0; i < 24; ++i) {
        int status;
        CHECK(waitpid(pid[i], &status, 0) == pid[i] && WIFEXITED(status) && !WEXITSTATUS(status));
    }
    sg_log_info info;
    OK(sg_log_verify(scalar, path, NULL, &info));
    CHECK(info.entries == 24 && info.epochs == 24 && !info.clock_reversals && !unlink(path));
    puts("processes: 24 concurrent writers, one unbroken chain");
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    CHECK(snprintf(dir, sizeof dir, "%s.history.XXXXXX", argv[1]) < (int)sizeof dir && mkdtemp(dir));
    snprintf(path, sizeof path, "%s/log", dir);
    snprintf(other, sizeof other, "%s/other", dir);
    OK(sg_open(&scalar, SG_SCALAR));
    OK(sg_open(&host, HOST));
    hashes();
    pinned();
    reconstruct();
    tamper();
    refusals();
    processes(argv[1]);
    sg_close(scalar);
    sg_close(host);
    CHECK(!rmdir(dir));
    return 0;
}
