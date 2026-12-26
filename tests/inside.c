#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include "system.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

/* Calls between the library's own modules fail in turn. The builders, the
 * executor and the rebuilding of a session are compiled here under other
 * names, so that
 * the library's own objects reach them through a counter. Nothing outside
 * can make these calls fail: the compiler emits circuits that fit, and a
 * decoded entry always rebuilds. Each failure must still be reported, and
 * change nothing. */
#define INJECTED SG_LIMIT
static unsigned calls, at;
static sg_error hurt(sg_error rc) { return ++calls == at ? INJECTED : rc; }

#define sg_grid real_grid
#define sg_drive real_drive
#define sg_wire real_wire
#define sg_freeze real_freeze
#define sg_record real_record
#define sg_execute real_execute
#include "../src/program.c"
#undef sg_grid
#undef sg_drive
#undef sg_wire
#undef sg_freeze
#undef sg_record
#undef sg_execute
sg_error sg_grid(sg_program *p, unsigned w, unsigned h) { return hurt(real_grid(p, w, h)); }
sg_error sg_drive(sg_program *p, unsigned t, unsigned i) { return hurt(real_drive(p, t, i)); }
sg_error sg_wire(sg_program *p, unsigned t, unsigned i, unsigned later, unsigned dest) {
    return hurt(real_wire(p, t, i, later, dest));
}
sg_error sg_record(sg_program *p, unsigned i) { return hurt(real_record(p, i)); }
sg_error sg_freeze(sg_program *p, unsigned from, unsigned first, unsigned count) {
    return hurt(real_freeze(p, from, first, count));
}
sg_error sg_execute(sg_runtime *rt, const sg_program *p, const sg_plane *initial, sg_step *trace,
                    size_t capacity, sg_stats *stats) {
    return hurt(real_execute(rt, p, initial, trace, capacity, stats));
}
#define sg_rebuild real_rebuild /* its own module checks with the real one */
#include "../src/session.c"
#undef sg_rebuild
sg_error sg_rebuild(sg_session *s) { return hurt(real_rebuild(s)); }

/* Layouts as history.c and aie.c write them, for forging. */
enum { ROUNDS = 5, EPOCH = 20, SEQ = 24, BODY = 104 };                        /* an entry */
enum { PENDING = 4, TURN = 8, ENTRIES = 16, HEAD = 24, NEXT = 56, SEAL = 88, SLOT = SEAL+32 };
enum { MIX = 2*SG_PIXELS, FILTERS = MIX+16 };                                 /* a packet */

static sg_runtime *rt;
static const sg_round r[] = {{{7,7,0,7}}, {{0,0,0,7}}, {{0,0,0,7}}};
static sg_session sessions[4], early[3]; /* after 0 to 3 rounds; two agreeing rounds */
static sg_learner learners[2][5]; /* keeping records, working switches only */
static unsigned kind;
static uint8_t x[4] = {0, 0x55, 0xaa, 0xff}, y[4], answers[4];
static char dir[1024], path[1100];
static sg_log here = {path, NULL};
static unsigned step; /* which round or lesson */

static bool same_learner(const sg_learner *a, const sg_learner *b) {
    return a->lessons == b->lessons && a->order == b->order && a->retention == b->retention &&
           !memcmp(&a->field, &b->field, sizeof a->field);
}
static sg_error gate(void) {
    uint16_t state = 43;
    unsigned answer = 2;
    sg_error rc = sg_gate(rt, &state, &answer);
    CHECK(rc ? state == 43 && answer == 2 : state == 283 && answer == 0);
    return rc;
}
static sg_error lesson(void) {
    sg_learner l = learners[kind][step%4];
    sg_error rc = sg_teach(rt, &l, r[1].samples[step%4], NULL);
    CHECK(same_learner(&l, learners[kind]+step%4+(rc ? 0 : 1)));
    return rc;
}
static sg_error lessons(void) {
    kind = step/4;
    return lesson();
}
static sg_error predict(void) {
    memset(y, 0, sizeof y);
    sg_error rc = sg_predict(rt, learners[0]+4, x, y, sizeof x);
    CHECK(rc || !memcmp(y, answers, sizeof y));
    return rc;
}
static sg_error observe(void) {
    sg_session s = sessions[step];
    sg_error rc = sg_observe(rt, &s, r+step, 1, NULL);
    CHECK(same(&s, sessions+step+(rc ? 0 : 1)));
    return rc;
}
static sg_error install(void) {
    sg_session s = early[1];
    sg_error rc = sg_observe(rt, &s, r+1, 1, NULL);
    CHECK(same(&s, early+(rc ? 1 : 2)));
    return rc;
}
static sg_error query(void) {
    memset(y, 0, sizeof y);
    sg_error rc = sg_query(rt, sessions+3, x, y, sizeof x);
    CHECK(rc || !memcmp(y, answers, sizeof y));
    return rc;
}
static sg_error probe(void) {
    static sg_step trace[SG_PROBE_TICKS];
    sg_answer answer = SG_REJECT;
    sg_error rc = sg_probe(rt, sessions+3, 0xaa, &answer, trace, NULL);
    CHECK(rc || answer == answers[2]);
    return rc;
}
static sg_error replay_all(void) {
    sg_log_info info;
    sg_error rc = sg_log_verify(rt, &here, NULL, NULL, NULL, &info);
    CHECK(rc || (info.entries == 3 && info.witnessed && !info.foreign));
    return rc;
}

/* Each call the operation makes fails in turn; returns how many. */
static unsigned sweep(sg_error (*operation)(void)) {
    for (at = 1; ; ++at) {
        calls = 0;
        sg_error rc = operation();
        if (calls < at) {
            OK(rc);
            at = 0;
            return calls;
        }
        CHECK(rc == INJECTED);
    }
}

static uint32_t crc32(const uint8_t *p, size_t n) { /* the reflected 0x04c11db7 of zlib */
    uint32_t c = UINT32_MAX;
    for (size_t i = 0; i < n; ++i)
        for (unsigned b = 0, v = p[i]; b < 8; ++b, v >>= 1)
            c = (c >> 1) ^ (((c ^ v) & 1) ? 0xedb88320u : 0);
    return ~c;
}
static size_t slurp(const char *name, uint8_t *data, size_t room) {
    int fd = open(name, O_RDONLY);
    CHECK(fd >= 0);
    ssize_t n = read(fd, data, room);
    CHECK(n >= 0 && (size_t)n < room && !close(fd));
    return (size_t)n;
}
static void spill(const char *name, const uint8_t *data, size_t n) {
    int fd = open(name, O_WRONLY|O_TRUNC);
    CHECK(fd >= 0 && write(fd, data, n) == (ssize_t)n && !close(fd));
}
static void put_le(uint8_t *p, uint64_t v, unsigned n) {
    for (unsigned i = 0; i < n; ++i) p[i] = (uint8_t)(v >> (8*i));
}
/* A witness with one record, sealed as the library seals its own. */
static void testify(uint64_t entries, const uint8_t *head, bool pending, const uint8_t *next) {
    uint8_t both[2*SLOT] = {0}, *w = both+SLOT; /* the first record goes in the second slot */
    memcpy(w, "SGW1", 4);
    w[PENDING] = pending;
    put_le(w+TURN, 1, 8);
    put_le(w+ENTRIES, entries, 8);
    memcpy(w+HEAD, head, 32);
    memcpy(w+NEXT, next, 32);
    sg_sha h;
    sg_sha_start(&h);
    sg_sha_add(&h, w, SEAL);
    sg_digest seal = sg_sha_end(&h);
    memcpy(w+SEAL, &seal, 32);
    char name[1200];
    snprintf(name, sizeof name, "%s.head", path);
    int fd = open(name, O_WRONLY|O_CREAT|O_TRUNC, 0600);
    CHECK(fd >= 0 && write(fd, both, sizeof both) == (ssize_t)sizeof both && !close(fd));
}
static void fresh_log(unsigned n, bool renew) {
    char head[1200];
    snprintf(head, sizeof head, "%s.head", path);
    unlink(path);
    unlink(head);
    for (unsigned i = 0; i < n; ++i)
        OK(sg_log_append(rt, &here, SG_LOG_HEAD, SG_LOW_FIRST, renew && i, r+(renew ? 0 : i), 1, NULL, NULL,
                         &(sg_entry){0}, NULL));
}

/* Consistent forgeries that only reading the rules exposes. */
static unsigned forgeries(void) {
    uint8_t log[7*SG_LOG_ENTRY], again[7*SG_LOG_ENTRY];
    sg_log_info info;
    /* The last epoch a log can number, then one more. */
    fresh_log(2, true);
    size_t n = slurp(path, log, sizeof log);
    CHECK(n == 2*SG_LOG_ENTRY && log[ROUNDS] == 1 && log[SG_LOG_ENTRY+ROUNDS] == 1);
    put_le(log+EPOCH, UINT32_MAX-1, 4);
    put_le(log+SG_LOG_ENTRY+EPOCH, UINT32_MAX, 4);
    rehash(log, 0, 2);
    spill(path, log, n);
    static const uint8_t none[32];
    testify(2, log+SG_LOG_ENTRY+BODY, false, none);
    sg_entry e;
    OK(sg_log_load(&here, SG_LOG_HEAD, &e));
    CHECK(e.epoch == UINT32_MAX);
    CHECK(sg_log_append(rt, &here, SG_LOG_HEAD, SG_LOW_FIRST, true, r, 1, NULL, NULL, &e, NULL) == SG_LIMIT);
    CHECK(slurp(path, again, sizeof again) == n && !memcmp(log, again, n));
    /* A pending witness that names another history, one entry behind or level. */
    for (unsigned k = 0; k < 2; ++k) {
        fresh_log(3-k, false);
        uint8_t head[32], next[32];
        memset(head, 0x55, sizeof head);
        memset(next, 0xaa, sizeof next);
        testify(2, head, true, next);
        n = slurp(path, log, sizeof log);
        CHECK(sg_log_verify(NULL, &here, NULL, NULL, NULL, &info) == SG_WITNESS && !info.witnessed);
        CHECK(sg_log_append(rt, &here, SG_LOG_HEAD, SG_LOW_FIRST, false, r+2, 1, NULL, NULL, &e, NULL) == SG_WITNESS);
        CHECK(slurp(path, again, sizeof again) == n && !memcmp(log, again, n));
    }
    /* An epoch without a beginning in reach, under a witness that vouches for it:
     * the last entry again and again. An append must not go on from it. */
    fresh_log(2, false);
    CHECK(slurp(path, log, sizeof log) == 2*SG_LOG_ENTRY);
    for (unsigned i = 2; i < 6; ++i) {
        memcpy(log+i*SG_LOG_ENTRY, log+SG_LOG_ENTRY, SG_LOG_ENTRY);
        put_le(log+i*SG_LOG_ENTRY+SEQ, i, 8);
    }
    rehash(log, 2, 6);
    n = 6*SG_LOG_ENTRY;
    spill(path, log, n);
    testify(6, log+5*SG_LOG_ENTRY+BODY, false, none);
    CHECK(sg_log_append(rt, &here, SG_LOG_HEAD, SG_LOW_FIRST, true, r, 1, NULL, NULL, &e, NULL) == SG_CORRUPT);
    CHECK(slurp(path, again, sizeof again) == n && !memcmp(log, again, n));
    /* A state file whose checksum was made to fit a decision it does not hold. */
    char state[1200];
    snprintf(state, sizeof state, "%s/state", dir);
    sg_session s;
    OK(sg_update(rt, state, SG_LOG_HEAD, SG_LOW_FIRST, r, 3, &s, NULL));
    n = slurp(state, log, sizeof log);
    CHECK(n == 76 && log[7] == s.candidates);
    log[7] ^= 1;
    uint32_t sum = crc32(log, 72);
    for (unsigned j = 0; j < 4; ++j) log[72+j] = (uint8_t)(sum >> (8*j));
    spill(state, log, n);
    CHECK(sg_load(state, &s) == SG_CORRUPT);
    char lock[1300];
    snprintf(lock, sizeof lock, "%s.lock", state);
    CHECK(!unlink(state) && !unlink(lock));
    return 5;
}

/* The audit's counts against a count of every site of every tick, on traces
 * that pass it: random ones, and ones with every site visited, protected or
 * written in a tick. Returns the number of traces. */
static uint64_t rng = 0x9e3779b97f4a7c15u;
static uint64_t next64(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static sg_plane random_plane(unsigned density) { /* each site set with chance 1 in 2^density */
    sg_plane x;
    for (unsigned k = 0; k < SG_WORDS; ++k) {
        x.w[k] = next64();
        for (unsigned d = 1; d < density; ++d) x.w[k] &= next64();
    }
    return x;
}
static unsigned recount(void) {
    sg_program *p = sg_program_new(SG_TICKS);
    static sg_step trace[SG_TICKS];
    sg_plane full;
    memset(&full, 255, sizeof full);
    CHECK(p);
    unsigned traces = 0;
    for (unsigned round = 0; round < 96; ++round, ++traces) {
        unsigned ticks = 1 + (round * 97) % SG_TICKS, kind = round % 3;
        sg_reset(p, ticks);
        sg_plane initial = round % 6 == 1 ? full : random_plane(1 + round % 4), old = initial;
        p->records = kind == 0 ? (sg_plane){{0}} : kind == 1 ? full : random_plane(2);
        sg_stats want = {0};
        sg_plane touched = {{0}};
        for (unsigned t = 0; t < ticks; ++t) {
            unsigned pick = (unsigned)(next64() % 4);
            sg_plane a = pick == 0 ? full : random_plane(1 + pick);
            p->hold[t] = pick == 0 ? (sg_plane){{0}} : pick == 1 && kind == 0 ? full : random_plane(3);
            for (unsigned k = 0; k < SG_WORDS; ++k) a.w[k] &= ~(p->hold[t].w[k] | (old.w[k] & p->records.w[k]));
            uint64_t any = 0;
            for (unsigned i = 0; i < SG_SITES; ++i) {
                want.visits += has(&a, i);
                want.protected_site_ticks += has(&p->hold[t], i);
                want.written_record_ticks += has(&old, i) & has(&p->records, i);
                if (has(&a, i)) put(&touched, i);
                any |= has(&a, i);
            }
            want.idle += !any;
            trace[t].active = a;
            for (unsigned k = 0; k < SG_WORDS; ++k) old.w[k] ^= a.w[k];
            trace[t].bits = old;
            trace[t].pending = (sg_plane){{0}};
        }
        p->wires = (unsigned)(next64() % SG_WIRES);
        for (unsigned k = 1; k <= p->wires; ++k) {
            unsigned tick = (unsigned)(next64() % ticks), src = (unsigned)(next64() % SG_SITES);
            p->links[k] = (sg_link){(uint16_t)tick, (uint16_t)src, (uint16_t)(tick+1), 0, 0, 0};
            want.fired += has(&trace[tick].active, src);
        }
        for (unsigned i = 0; i < SG_SITES; ++i) want.footprint += has(&touched, i);
        want.ticks = ticks;
        want.scheduled = p->wires;
        sg_stats got = {0};
        OK(sg_audit(p, &initial, trace, &got));
        CHECK(!memcmp(&got, &want, sizeof got));
        /* A failed audit adds nothing. */
        if (ticks > 1) {
            trace[ticks-1].bits.w[0] ^= 1;
            sg_stats none = {0};
            CHECK(sg_audit(p, &initial, trace, &none) == SG_MISMATCH);
            CHECK(!memcmp(&none, &(sg_stats){0}, sizeof none));
        }
    }
    sg_program_free(p);
    return traces;
}

/* Requests that only the library's own code could make. */
static unsigned inward(void) {
    sg_program *p = sg_program_new(2);
    sg_plane zero = {{0}};
    static sg_step trace[SG_TICKS];
    CHECK(p && !p->sites);
    CHECK(sg_check_start(NULL, &zero) == SG_INVALID && sg_check_start(p, NULL) == SG_INVALID);
    CHECK(sg_check_start(p, &zero) == SG_INVALID);
    OK(sg_grid(p, 1, 2));
    p->ticks = 0;
    CHECK(sg_check_start(p, &zero) == SG_INVALID);
    p->ticks = SG_TICKS+1;
    CHECK(sg_check_start(p, &zero) == SG_INVALID);
    p->ticks = 2;
    OK(sg_check_start(p, &zero));
    OK(sg_execute(rt, p, &zero, trace, SG_TICKS, NULL));
    /* Every number of sites, and every single site set: refused exactly when it lies outside. */
    for (unsigned n = 1; n <= SG_SITES; ++n) {
        sg_reset(p, 2);
        OK(sg_grid(p, 1, n));
        sg_plane all = {{0}};
        for (unsigned i = 0; i < SG_SITES; ++i) {
            sg_plane one = {{0}};
            put(&one, i);
            CHECK(sg_check_start(p, &one) == (i < n ? SG_OK : SG_INVALID));
            if (i < n) put(&all, i);
        }
        OK(sg_check_start(p, &all));
    }
    sg_program_free(p);
    sg_session s = sessions[1];
    CHECK(sg_compile_recovery(&rt->program, &s, 1) == SG_INVALID);
    s.rounds = 4;
    CHECK(sg_compile_recovery(&rt->program, &s, 0) == SG_INVALID);
    s = sessions[1];
    s.order = SG_HIGH_FIRST+1;
    CHECK(sg_compile_recovery(&rt->program, &s, 0) == SG_INVALID);
    uint16_t state = 43;
    unsigned answer;
    CHECK(sg_gate(NULL, &state, &answer) == SG_INVALID && sg_gate(rt, NULL, &answer) == SG_INVALID);
    CHECK(sg_gate(rt, &state, NULL) == SG_INVALID && state == 43);
    /* The model of the accelerator: inputs it refuses, and the ceiling of its
     * quantized filters. One weight of 127 gives 32*127, which is held at
     * 127; a weight of 1 then gives (127+8)/16 = 8 on channel 0. */
    static uint8_t packet[SG_PACKET], out[SG_TENSOR];
    for (unsigned i = 0; i < SG_PIXELS; ++i) packet[SG_PIXELS+i] = 32;
    packet[MIX+1] = 127;
    packet[FILTERS+4] = 1;
    OK(sg_aie_model(NULL, packet, out));
    for (unsigned i = 0; i < SG_TENSOR; ++i) CHECK(out[i] == (i%16 ? 0 : 8));
    /* The same through the last of the eight filters, which the library leaves unused. */
    packet[MIX+1] = packet[FILTERS+4] = 0;
    packet[MIX+15] = 127;
    packet[FILTERS+9*7+4] = 1;
    OK(sg_aie_model(NULL, packet, out));
    for (unsigned i = 0; i < SG_TENSOR; ++i) CHECK(out[i] == (i%16 ? 0 : 8));
    /* Held at 127 and no other value: nine times 128 would give 72. */
    packet[FILTERS+9*7+4] = 9;
    OK(sg_aie_model(NULL, packet, out));
    for (unsigned i = 0; i < SG_TENSOR; ++i) CHECK(out[i] == (i%16 ? 0 : 71));
    packet[FILTERS+9*7+4] = 127;
    OK(sg_aie_model(NULL, packet, out));
    for (unsigned i = 0; i < SG_TENSOR; ++i) CHECK(out[i] == (i%16 ? 0 : 127));
    packet[7] = 1;
    CHECK(sg_aie_model(NULL, packet, out) == SG_INVALID);
    packet[7] = 4;
    packet[SG_PIXELS+7] = 31;
    CHECK(sg_aie_model(NULL, packet, out) == SG_INVALID);
    return 15;
}

int main(int argc, char **argv) {
    (void)argc;
    CHECK(snprintf(dir, sizeof dir, "%s.inside.XXXXXX", argv[0]) < (int)sizeof dir && mkdtemp(dir));
    snprintf(path, sizeof path, "%s/log", dir);
    OK(sg_open(&rt, SG_SCALAR)); /* every query compiles its reader here */
    sg_start(sessions, SG_LOW_FIRST);
    for (unsigned j = 0; j < 3; ++j) {
        sessions[j+1] = sessions[j];
        OK(sg_observe(rt, sessions+j+1, r+j, 1, NULL));
    }
    sg_start(early, SG_LOW_FIRST);
    early[1] = early[2] = early[0];
    OK(sg_observe(rt, early+1, r+1, 1, NULL));
    early[2] = early[1];
    OK(sg_observe(rt, early+2, r+1, 1, NULL));
    CHECK(early[1].status == SG_HOLD && early[2].status == SG_READY); /* installs early */
    for (unsigned k = 0; k < 2; ++k) {
        OK(sg_clean_start(learners[k], SG_LOW_FIRST, k ? SG_WORKING_ONLY : SG_KEEP_RECORDS));
        for (unsigned h = 0; h < 4; ++h) {
            learners[k][h+1] = learners[k][h];
            OK(sg_teach(rt, learners[k]+h+1, r[1].samples[h], NULL));
        }
    }
    OK(sg_query(rt, sessions+3, x, answers, sizeof x));
    fresh_log(3, false);

    unsigned failures = 0, operations = 0;
    struct { sg_error (*run)(void); unsigned steps; } plan[] = {
        {gate, 1}, {lessons, 8}, {predict, 1}, {observe, 3}, {install, 1}, {query, 1}, {probe, 1},
        {replay_all, 1},
    };
    for (unsigned i = 0; i < sizeof plan/sizeof *plan; ++i)
        for (step = 0; step < plan[i].steps; ++step, ++operations) failures += sweep(plan[i].run);
    printf("inside: %u calls between modules failed in turn under %u operations, each reported "
           "and nothing changed\n", failures, operations);
    unsigned f = forgeries(), w = inward();
    printf("inside: %u consistent forgeries refused, %u requests only the library could make\n", f, w);
    printf("inside: the audit's counts equal a count of every site in %u traces\n", recount());

    sg_close(rt);
    char head[1200];
    snprintf(head, sizeof head, "%s.head", path);
    CHECK(!unlink(path) && !unlink(head) && !rmdir(dir));
    return 0;
}
