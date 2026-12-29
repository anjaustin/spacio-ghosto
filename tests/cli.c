#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include <fcntl.h>
#include <spawn.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Every command, option and exit code, run the way a user runs them. The
 * expected text is written here with the C library, from sessions that this
 * program keeps in memory. Nothing is compared with an earlier output of
 * `sg` except the demo. */

extern char **environ;
enum { E = SG_LOG_ENTRY, LOGGED = 4, TEXT = 65536 };
static const char *exe;
static char dir[1024], state[1100], path[1100], head[1200], put_out[1100], put_err[1100];
static char out[TEXT], err[TEXT], want[TEXT];
static int code_, streams; /* the exit code; how run() connects the output */
static unsigned runs;
enum { APART, TOGETHER, LOST, BROKEN, BOTH_BROKEN }; /* a pipe nobody reads */

static void slurp(const char *name, char *to) {
    FILE *f = fopen(name, "r");
    CHECK(f);
    size_t n = fread(to, 1, TEXT-1, f);
    to[n] = 0;
    CHECK(!ferror(f) && feof(f) && !fclose(f));
}

static void run(const char *first, ...) {
    char *argv[16] = {(char *)exe};
    int n = 1, status;
    va_list args;
    va_start(args, first);
    for (const char *a = first; a; a = va_arg(args, const char *)) { CHECK(n < 15); argv[n++] = (char *)a; }
    va_end(args);
    const int make = O_WRONLY|O_CREAT|O_TRUNC|O_APPEND;
    posix_spawn_file_actions_t to;
    CHECK(!posix_spawn_file_actions_init(&to));
    int pipe_[2] = {-1, -1};
    if (streams == BROKEN || streams == BOTH_BROKEN) {
        /* Its reading end is closed before the program starts. */
        CHECK(!pipe(pipe_) && !close(pipe_[0]));
        CHECK(!posix_spawn_file_actions_adddup2(&to, pipe_[1], 1));
    } else {
        /* Writing to a descriptor opened for reading fails. */
        CHECK(!posix_spawn_file_actions_addopen(&to, 1, streams == LOST ? "/dev/null" : put_out,
                                                streams == LOST ? O_RDONLY : make, 0600));
    }
    if (streams == TOGETHER || streams == BOTH_BROKEN) CHECK(!posix_spawn_file_actions_adddup2(&to, 1, 2));
    else CHECK(!posix_spawn_file_actions_addopen(&to, 2, put_err, make, 0600));
    /* Every other run finds no standard input, so files may open as 0. */
    if (runs%2) CHECK(!posix_spawn_file_actions_addclose(&to, 0));
    pid_t pid;
    CHECK(!posix_spawn(&pid, exe, &to, NULL, argv, environ));
    posix_spawn_file_actions_destroy(&to);
    if (pipe_[1] >= 0) CHECK(!close(pipe_[1]));
    /* A program ended by a signal fails here, a closed pipe included. */
    CHECK(waitpid(pid, &status, 0) == pid && WIFEXITED(status));
    code_ = WEXITSTATUS(status);
    *out = *err = 0;
    if (streams == APART || streams == TOGETHER) slurp(put_out, out);
    if (streams != TOGETHER && streams != BOTH_BROKEN) slurp(put_err, err);
    ++runs;
}
#define SG(...) run(__VA_ARGS__, (const char *)NULL)

static void expect(int line, int status, const char *text, const char *message) {
    char start[200];
    snprintf(start, sizeof start, "sg: %s: %s\n", sg_backend_name(HOST), message ? message : "");
    bool same_message = message ? !strncmp(err, start, strlen(start)) : !*err;
    if (code_ == status && !strcmp(out, text) && same_message) return;
    fprintf(stderr, "cli.c:%d: exit %d, expected %d\n--- output\n%s--- expected\n%s--- messages\n%s",
            line, code_, status, out, text, err);
    exit(1);
}
#define PRINTS(text) expect(__LINE__, 0, text, NULL)
#define FAILS(text, message) expect(__LINE__, 1, text, message)

static size_t add(size_t at, const char *f, ...) {
    va_list args;
    va_start(args, f);
    int n = vsnprintf(want+at, sizeof want-at, f, args);
    va_end(args);
    CHECK(n >= 0 && at+(size_t)n < sizeof want);
    return at+(size_t)n;
}

static size_t add_state(size_t at, const sg_session *s) {
    static const char *const names[] = {"hold", "ready", "conflict"};
    at = add(at, "rounds=%u order=%s status=%s candidates=0x%02x", s->rounds,
             s->order ? "high" : "low", names[s->status], s->candidates);
    for (unsigned i = 0; i < 8; ++i)
        if (s->status == SG_READY && s->candidates == 1u << i) at = add(at, " pin=%u", i);
    return add(at, "\n");
}

static size_t add_activity(size_t at, const sg_stats *m) {
    return add(at, "ticks=%" PRIu64 " idle=%" PRIu64 " visits=%" PRIu64 " footprint=%" PRIu64
               " scheduled=%" PRIu64 " fired=%" PRIu64 " frames=%" PRIu64 "\n", m->ticks, m->idle,
               m->visits, m->footprint, m->scheduled, m->fired, m->frames);
}

static void hex(char to[65], const sg_digest *d) {
    for (unsigned i = 0; i < 32; ++i) snprintf(to+2*i, 3, "%02x", d->b[i]);
}

static size_t add_entry(size_t at, const sg_entry *e) {
    char when[32], hash[65];
    time_t seconds = (time_t)(e->time_ns/1000000000);
    CHECK(strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%SZ", gmtime(&seconds)));
    hex(hash, &e->hash);
    at = add(at, "entry=%" PRIu64 " epoch=%" PRIu32 " added=%u clock=%s backend=%s hash=%s\n  ",
             e->seq, e->epoch, e->count, when, sg_backend_name(e->backend), hash);
    return add_state(at, &e->state);
}

static const char *report(const sg_log_info *i) {
    char hash[65];
    hex(hash, &i->head);
    size_t at = add(0, "verified=%" PRIu64 " epochs=%" PRIu64 " witnessed=%s foreign=%" PRIu64
                    " clock_reversals=%" PRIu64 " torn_bytes=%u head=%s", i->entries, i->epochs,
                    i->witnessed ? "yes" : "no", i->foreign, i->clock_reversals, i->torn, hash);
    if (i->anchor != SG_LOG_HEAD) at = add(at, " anchor=%" PRIu64, i->anchor);
    add(at, "\n");
    return want;
}

/* Twelve digits for a source that copies one pin, and the same for the API.
 * `noise` flips one sample of one triplet, which the majority corrects. */
static sg_round source(unsigned order, unsigned pin, unsigned noise, char text[13]) {
    static const unsigned shown[2][4] = {{0xaa,0xcc,0xf0,0x69}, {0xf0,0xcc,0xaa,0x69}};
    sg_round r = {{0}};
    for (unsigned k = 0; k < 12; ++k) {
        unsigned one = (shown[order][k/3] >> pin & 1) ^ (k == noise);
        r.samples[k/3] |= one << (k%3);
        text[k] = one ? '1' : '0';
    }
    text[12] = 0;
    return r;
}

static const char *const orders[] = {"low", "high"};
static const sg_backend backends[] = {HOST, SG_SCALAR, SG_AIE_MODEL};

static void forget(void) {
    char lock[1200];
    snprintf(lock, sizeof lock, "%s.lock", state);
    CHECK(!unlink(state) && !unlink(lock));
}

static void files(void) {
    for (unsigned order = 0; order < 2; ++order) for (unsigned pin = 0; pin < 8; ++pin) {
        sg_backend backend = backends[pin%3];
        char a[13], b[13];
        sg_round r[] = {source(order, pin, pin, a), source(order, pin, 11-pin, b)};
        sg_runtime *rt;
        sg_session s;
        sg_stats m;
        OK(sg_open(&rt, backend));
        sg_start(&s, order);
        OK(sg_observe(rt, &s, r, 1, &m));
        SG("--backend", sg_backend_name(backend), "--order", orders[order], "observe", state, a);
        add_activity(add_state(0, &s), &m);
        PRINTS(want);
        SG("ask", state, "0", "0xfF");
        PRINTS("0 defer\n255 defer\n");
        OK(sg_observe(rt, &s, r+1, 1, &m));
        CHECK(s.status == SG_READY && s.candidates == 1u << pin);
        SG("--order", orders[order], "--backend", sg_backend_name(backend), "observe", state, b);
        add_activity(add_state(0, &s), &m);
        PRINTS(want);
        SG("status", state);
        add_state(0, &s);
        PRINTS(want);
        size_t at = 0;
        for (unsigned x = 0; x < 256; ++x) at = add(at, "%u %u\n", x, x >> pin & 1);
        SG("--backend", sg_backend_name(backend), "ask", state, "all");
        PRINTS(want);
        SG("--order", orders[order], "observe", state, a);
        FAILS("", "session sealed");
        sg_close(rt);
        forget();
    }
    /* Two rounds that no pin explains. */
    SG("observe", state, "000000000000", "000000000000");
    CHECK(!code_ && strstr(out, "rounds=2 order=low status=conflict candidates=0x00\nticks="));
    SG("ask", state, "7");
    PRINTS("7 reject\n");
    SG("observe", state, "000000000111");
    FAILS("", "session sealed");
    int fd = open(state, O_WRONLY);
    CHECK(fd >= 0 && pwrite(fd, "X", 1, 30) == 1 && !close(fd));
    SG("status", state);
    FAILS("", "invalid saved state");
    forget();
    SG("status", state);
    FAILS("", "storage error");
    puts("files: 16 sources, 3 executors; every answer, status, count and message");
}

static const sg_log here = {.path = path};

static void logs(void) {
    static char all[TEXT];
    sg_entry e[LOGGED];
    sg_session s = {0};
    sg_stats m;
    sg_runtime *rt;
    size_t shown = 0;
    static const struct { const char *command; unsigned order, pin, count; sg_backend backend; } plan[LOGGED] = {
        {"record", 0, 3, 1, HOST}, {"record", 0, 3, 2, SG_SCALAR}, {"renew", 1, 6, 1, SG_AIE_MODEL},
        {"renew", 0, 1, 2, HOST}};
    for (unsigned i = 0; i < LOGGED; ++i) {
        char a[13], b[13];
        sg_round r[] = {source(plan[i].order, plan[i].pin, i, a), source(plan[i].order, plan[i].pin, 99, b)};
        if (i != 1) sg_start(&s, plan[i].order);
        OK(sg_open(&rt, plan[i].backend));
        OK(sg_observe(rt, &s, r, plan[i].count, &m));
        sg_close(rt);
        time_t before = time(NULL);
        run("--backend", sg_backend_name(plan[i].backend), "--order", orders[plan[i].order],
            plan[i].command, path, a, plan[i].count == 2 ? b : NULL, (const char *)NULL);
        time_t after = time(NULL);
        OK(sg_log_load(&here, SG_LOG_HEAD, e+i));
        CHECK(same(&e[i].state, &s) && e[i].seq == i && e[i].backend == plan[i].backend);
        CHECK(e[i].epoch == (i < 2 ? 0 : i-1) && e[i].count == plan[i].count);
        CHECK(e[i].time_ns/1000000000 >= (uint64_t)before && e[i].time_ns/1000000000 <= (uint64_t)after);
        size_t at = add_entry(0, e+i);
        memcpy(all+shown, want, at+1);
        shown += at;
        add_activity(at, &m);
        PRINTS(want);
    }
    SG("history", path);
    PRINTS(all);
    SG("status", path);
    add_state(0, &e[LOGGED-1].state);
    PRINTS(want);
    unsigned digits = 0;
    for (unsigned i = 0; i < LOGGED; ++i) {
        char at[2] = {(char)('0'+i), 0}, hash[65];
        SG("--at", at, "status", path);
        add_state(0, &e[i].state);
        PRINTS(want);
        SG("--at", at, "ask", path, "8", "0x42");
        const char *const words[] = {"reject", "0", "1", "defer"};
        unsigned c = e[i].state.candidates;
        add(0, "8 %s\n66 %s\n", words[oracle(c, 8)], words[oracle(c, 0x42)]);
        PRINTS(want);
        sg_log_info info;
        hex(hash, &e[i].hash);
        for (unsigned k = 0; k < 64; ++k) digits |= 1u << (hash[k] <= '9' ? hash[k]-'0' : hash[k]-'a'+10);
        OK(sg_log_verify(NULL, &here, &e[i].hash, NULL, NULL, &info));
        CHECK(info.anchor == i && info.entries == LOGGED);
        SG("verify", path, hash);
        PRINTS(report(&info));
        SG("--backend", sg_backend_name(backends[i%3]), "replay", path, hash);
        PRINTS(report(&info));
        OK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info));
        SG(i & 1 ? "verify" : "replay", path);
        PRINTS(report(&info));
        /* A well-formed hash that the log does not contain. */
        hash[2*i] = hash[2*i] == 'c' ? 'd' : 'c';
        SG("verify", path, hash);
        FAILS(report(&info), "invalid saved state");
    }
    CHECK(digits == 0xffff); /* so every hexadecimal digit has been read */
    printf("logs: %u entries recorded, listed, asked at each entry, verified and replayed\n", LOGGED);
}

static size_t fetch(const char *name, uint8_t *to, size_t most) {
    int fd = open(name, O_RDONLY);
    CHECK(fd >= 0);
    ssize_t n = read(fd, to, most);
    CHECK(n >= 0 && !close(fd));
    return (size_t)n;
}
static void store(const char *name, const uint8_t *data, size_t n) {
    int fd = open(name, O_WRONLY|O_CREAT|O_TRUNC, 0600);
    CHECK(fd >= 0 && write(fd, data, n) == (ssize_t)n && !close(fd));
}

/* Uses the log that logs() left. */
static void damage(void) {
    static const char missing[] = "history does not match its witness";
    uint8_t log[LOGGED*E], bad[LOGGED*E], witness[256], now[256];
    char first[512], again[TEXT];
    CHECK(fetch(path, log, sizeof log) == sizeof log);
    size_t n = fetch(head, witness, sizeof witness);
    sg_log_info info;
    sg_entry e;
    OK(sg_log_load(&here, 0, &e));
    add_entry(0, &e);
    CHECK(snprintf(first, sizeof first, "%s", want) < (int)sizeof first);

    memcpy(bad, log, sizeof bad);
    bad[E+14] ^= 1;
    store(path, bad, sizeof bad);
    CHECK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info) == SG_CORRUPT && info.entries == 1);
    SG("verify", path);
    FAILS(report(&info), "invalid saved state");
    SG("replay", path);
    FAILS(want, "invalid saved state");
    SG("history", path);
    FAILS(first, "invalid saved state");
    /* Results come before messages when both go to the same place. */
    streams = TOGETHER;
    SG("verify", path);
    snprintf(again, sizeof again, "%ssg: %s: invalid saved state\n", report(&info), sg_backend_name(HOST));
    CHECK(code_ == 1 && !strcmp(out, again));
    streams = APART;

    /* A consistent forgery. Only running the circuit exposes it. */
    memcpy(bad, log, sizeof bad);
    bad[E+72] ^= 1;
    rehash(bad, 1, LOGGED);
    store(path, bad, sizeof bad);
    CHECK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info) == SG_WITNESS && !info.witnessed);
    SG("verify", path);
    FAILS(report(&info), missing);
    CHECK(strstr(err, "run: sg adopt LOG\n"));
    SG("adopt", path);
    CHECK(code_ == 1 && strstr(err, missing) && fetch(head, now, sizeof now) == n && !memcmp(now, witness, n));
    CHECK(!unlink(head));
    SG("status", path);
    FAILS("", missing);
    SG("adopt", path);
    info.witnessed = true;
    PRINTS(report(&info));
    SG("verify", path);
    PRINTS(want);
    SG("adopt", path); /* changes nothing */
    PRINTS(want);
    SG("replay", path);
    CHECK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info) == SG_OK);
    CHECK(code_ == 1 && !strncmp(out, "verified=1 ", 11) && strstr(err, "inconsistent computation"));
    store(path, log, sizeof log);
    store(head, witness, n);
    puts("damage: verify, replay, history and adopt report it and exit 1");
}

/* A change made only at the position given with --at, and its repeat refused. */
static void positions(void) {
    static const char stale[] = "not at the expected position",
                      hint[] = "earlier attempt may have landed: status shows where the file is";
    char a[13], b[13], other[1200], other_head[1300];
    source(0, 2, 0, a);
    source(0, 2, 7, b);
    SG("--at", "1", "observe", state, a);
    FAILS("", stale);
    CHECK(strstr(err, hint) && access(state, F_OK));
    SG("--at", "0", "observe", state, a);
    CHECK(!code_ && strstr(out, "rounds=1 "));
    SG("--at", "0", "observe", state, a);
    FAILS("", stale);
    SG("--order", "high", "--at", "0", "observe", state, a);
    FAILS("", stale);
    SG("status", state);
    CHECK(!code_ && strstr(out, "rounds=1 "));
    SG("--at", "1", "observe", state, b);
    CHECK(!code_ && strstr(out, "rounds=2 order=low status=ready candidates=0x04 pin=2"));
    forget();
    snprintf(other, sizeof other, "%s/other", dir);
    snprintf(other_head, sizeof other_head, "%s.head", other);
    SG("--at", "1", "record", other, a);
    FAILS("", stale);
    CHECK(access(other, F_OK) && access(other_head, F_OK)); /* nothing changed, so nothing is there */
    SG("status", other);
    FAILS("", "storage error");
    char none[1200];
    snprintf(none, sizeof none, "%s/none", dir);
    CHECK(!setenv("SG_WITNESS", none, 1)); /* a directory that is not there */
    SG("record", other, a);
    FAILS("", "storage error");
    CHECK(access(other, F_OK) && !unsetenv("SG_WITNESS"));
    SG("--at", "0", "record", other, a);
    CHECK(!code_ && !strncmp(out, "entry=0 ", 8));
    SG("--at", "0", "record", other, a);
    FAILS("", stale);
    SG("--order", "high", "--at", "0", "record", other, a);
    FAILS("", stale);
    SG("--at", "1", "renew", other, b);
    CHECK(!code_ && !strncmp(out, "entry=1 epoch=1 ", 16));
    SG("--at", "1", "renew", other, b);
    FAILS("", stale);
    SG("verify", other);
    CHECK(!code_ && !strncmp(out, "verified=2 ", 11));
    CHECK(!unlink(other) && !unlink(other_head));
    puts("positions: observe, record and renew at a given position; each repeat refused");
}

/* A change was saved but its report could not be written: exit 3. */
static void lost_reports(void) {
    static const char said[] = "sg: the change was saved, but its report could not be written\n";
    char a[13], b[13], lost[1200], lost_head[1300];
    source(1, 6, 1, a);
    source(1, 6, 4, b);
    for (int way = LOST; way <= BROKEN; ++way) {
        streams = way;
        SG("--order", "high", "observe", state, way == LOST ? a : b);
        CHECK(code_ == 3 && !strcmp(err, said));
        SG("status", state);
        CHECK(code_ == 1 && !*err);
        streams = APART;
        SG("status", state);
        CHECK(!code_ && strstr(out, way == LOST ? "rounds=1 " : "rounds=2 order=high status=ready"));
    }
    forget();
    snprintf(lost, sizeof lost, "%s/lost", dir);
    snprintf(lost_head, sizeof lost_head, "%s.head", lost);
    streams = BROKEN;
    SG("record", lost, a);
    CHECK(code_ == 3 && !strcmp(err, said));
    streams = APART;
    SG("verify", lost);
    CHECK(!code_ && !strncmp(out, "verified=1 ", 11));
    CHECK(!unlink(lost_head));
    streams = LOST;
    SG("adopt", lost);
    CHECK(code_ == 3 && !strcmp(err, said));
    streams = APART;
    SG("verify", lost);
    CHECK(!code_ && strstr(out, " witnessed=yes "));
    CHECK(!unlink(lost) && !unlink(lost_head));
    /* Both streams go down the same pipe (2>&1). Even the warning fails. */
    streams = BOTH_BROKEN;
    SG("observe", state, a);
    CHECK(code_ == 3);
    SG("record", lost, a);
    CHECK(code_ == 3);
    SG("renew", lost, b);
    CHECK(code_ == 3);
    CHECK(!unlink(lost_head));
    SG("adopt", lost);
    CHECK(code_ == 3);
    SG("--at", "0", "observe", state, a);
    CHECK(code_ == 1);
    SG("--at", "bad", "observe", state, a);
    CHECK(code_ == 2);
    streams = APART;
    SG("status", state);
    CHECK(!code_ && strstr(out, "rounds=1 "));
    SG("verify", lost);
    CHECK(!code_ && strstr(out, "verified=2 epochs=2 witnessed=yes "));
    forget();
    CHECK(!unlink(lost) && !unlink(lost_head));
    puts("lost reports: exit 3 after saving, including when stdout and stderr share a broken pipe");
}

static void refusals(void) {
    char a[13], upper[65], short_[64];
    source(0, 3, 99, a);
    memset(upper, 'A', 64);
    memset(short_, 'a', 63);
    upper[64] = short_[63] = 0;
    const char *const bad[][8] = {
        {"nonsense"}, {"status"}, {"status", path, path}, {"history"}, {"history", path, path}, {"adopt"},
        {"verify"}, {"verify", path, upper}, {"verify", path, short_}, {"verify", path, short_, "x"},
        {"replay"}, {"ask", path}, {"ask", path, "256"}, {"ask", path, "-1"}, {"ask", path, "0xg"},
        {"ask", path, ""}, {"ask", path, "1 "}, {"ask", path, "1", "all"}, {"observe", state},
        {"observe", state, "11111100011"}, {"observe", state, "1111110001111"},
        {"observe", state, "11111100011x"}, {"observe", state, a, a, a, a}, {"record", state},
        {"record", state, "2"}, {"renew", state, a, "x"}, {"--order", "other", "demo"}, {"--order"},
        {"--backend", "other", "demo"}, {"--backend", "aie-device", "demo"}, {"--other", "x", "demo"},
        {"--at", "x", "status", path}, {"--at", "-1", "status", path}, {"--at", "4", "status", path},
        {"--at", "18446744073709551615", "status", path}, {"--order", "low", "record", path, "x"},
        /* A position where none is taken, which would seem to limit what is checked. */
        {"--at", "1", "verify", path}, {"--at", "1", "replay", path}, {"--at", "1", "history", path},
        {"--at", "1", "adopt", path}, {"--at", "0", "demo"}, {"--at", "0"},
        {"demo", path}
    };
    unsigned n = sizeof bad/sizeof *bad;
    for (unsigned i = 0; i < n; ++i) {
        const char *const *v = bad[i];
        run(v[0], v[1], v[2], v[3], v[4], v[5], v[6], (const char *)NULL);
        if (code_ != 2 || *out || !strstr(err, "sg [--backend neon|scalar|opencl|aie-model]")) {
            fprintf(stderr, "cli.c: refusal %u (%s): exit %d\n%s%s", i, v[0], code_, out, err);
            exit(1);
        }
    }
    CHECK(access(state, F_OK)); /* none of them left a file */
    SG("--order", "high", "record", path, a);
    CHECK(code_ == 1 || code_ == 2);
    SG("verify", path);
    CHECK(!code_ && !strncmp(out, "verified=4 ", 11));
#ifndef __aarch64__
    SG("--backend", "neon", "status", path);
    CHECK(code_ == 1 && strstr(err, "sg: neon: backend unavailable"));
#endif
    /* Success means that the results arrived. */
    streams = LOST;
    SG("status", path);
    CHECK(code_ == 1);
    SG("demo");
    CHECK(code_ == 1);
    streams = APART;
    printf("refusals: %u malformed commands exit 2 and change nothing; lost output exits 1\n", n);
}

static void demo(void) {
    static const char text[] =
        "00: 43 -> 283, answer=0\n00: 283 -> 139, answer=1\n"
        "00: 139 -> 187, answer=1\n00: 187 -> 43, answer=0\n"
        "Trusted triplets, queries between lessons:\n"
        "lesson 1: 32 definite, 224 deferred, 198 teaching visits\n"
        "lesson 2: 128 definite, 128 deferred, 173 teaching visits\n"
        "lesson 3: 256 definite, 0 deferred, 162 teaching visits\n"
        "lesson 4: 256 definite, 0 deferred, 156 teaching visits\n"
        "One bad calibration, new session:\n"
        "rounds=1 order=low status=hold candidates=0xff\n"
        "ticks=136 idle=20 visits=713 footprint=74 scheduled=624 fired=231 frames=0\n"
        "256 deferred\n"
        "rounds=2 order=low status=hold candidates=0x09\n"
        "ticks=240 idle=71 visits=905 footprint=96 scheduled=640 fired=239 frames=0\n"
        "256 deferred\n"
        "rounds=3 order=low status=ready candidates=0x01 pin=0\n"
        "ticks=240 idle=46 visits=926 footprint=117 scheduled=648 fired=246 frames=0\n"
        "256/256 correct after recovery\n"
        "Instrumented read 0xaa: 0, ticks=22 idle=8 visits=33 footprint=22 scheduled=56 fired=6 frames=0\n";
    const char *name = sg_backend_name(HOST);
    add(0, "backend=%s device=%s\n%s", name, name, text);
    SG("demo");
    PRINTS(want);
    run(NULL, (const char *)NULL);
    PRINTS(want);
    add(0, "backend=scalar device=scalar\n%s", text);
    SG("--backend", "scalar", "demo");
    PRINTS(want);
    SG("--backend", "scalar");
    PRINTS(want);
    puts("demo: complete text, with and without its name");
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    exe = argv[1];
    CHECK(snprintf(dir, sizeof dir, "%s.cli.XXXXXX", exe) < (int)sizeof dir && mkdtemp(dir));
    snprintf(state, sizeof state, "%s/state", dir);
    snprintf(path, sizeof path, "%s/log", dir);
    snprintf(head, sizeof head, "%s.head", path);
    snprintf(put_out, sizeof put_out, "%s/out", dir);
    snprintf(put_err, sizeof put_err, "%s/err", dir);
    CHECK(!unsetenv("SG_WITNESS"));
    demo();
    files();
    logs();
    damage();
    positions();
    lost_reports();
    refusals();
    CHECK(!unlink(path) && !unlink(head) && !unlink(put_out) && !unlink(put_err) && !rmdir(dir));
    printf("command line: %u processes\n", runs);
    return 0;
}
