#define _DEFAULT_SOURCE /* signal, by that name */
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include "system.h"
#include <inttypes.h>
#include <signal.h>

/* The functions here are not static. Tests compile this file into
 * themselves, and coverage tools count a static function once per copy. */
static char page[16384];
static sg_text out;
static const char *witnesses; /* the SG_WITNESS directory */
static bool saved; /* a change reached storage */

void status(const sg_session *s) {
    static const char *const states[] = {"hold", "ready", "conflict"};
    sg_print(&out, "rounds=%u order=%s status=%s candidates=0x%02x", s->rounds,
           s->order == SG_HIGH_FIRST ? "high" : "low", states[s->status], s->candidates);
    if (s->status == SG_READY) sg_print(&out, " pin=%u", __builtin_ctz(s->candidates));
    sg_print(&out, "\n");
}

void activity(const sg_stats *m) {
    sg_print(&out, "ticks=%" PRIu64 " idle=%" PRIu64 " visits=%" PRIu64 " footprint=%" PRIu64
           " scheduled=%" PRIu64 " fired=%" PRIu64 " frames=%" PRIu64 "\n",
           m->ticks, m->idle, m->visits, m->footprint, m->scheduled, m->fired, m->frames);
}

sg_error demo(sg_runtime *rt, sg_order order) {
    uint16_t state = 43;
    sg_print(&out, "backend=%s device=%s\n", sg_backend_name(rt->backend), sg_device_name(rt));
    for (unsigned i = 0; i < 4; ++i) {
        unsigned a, before = state;
        TRY(sg_gate(rt, &state, &a));
        sg_print(&out, "00: %u -> %u, answer=%u\n", before, state, a);
        if (a != (i == 1 || i == 2)) return SG_MISMATCH;
    }
    if (state != 43) return SG_MISMATCH;
    sg_round sample[] = {{{7,7,0,7}}, {{0,0,0,7}}, {{0,0,0,7}}};
    sg_session s;
    sg_stats m;
    sg_start(&s, order);
    uint8_t x[256], y[256];
    for (unsigned i = 0; i < 256; ++i) x[i] = i;
    sg_learner learner;
    TRY(sg_clean_start(&learner, order, SG_KEEP_RECORDS));
    sg_print(&out, "Trusted triplets, queries between lessons:\n");
    for (unsigned h = 0; h < 4; ++h) {
        TRY(sg_teach(rt, &learner, sample[1].samples[h], &m));
        TRY(sg_predict(rt, &learner, x, y, 256));
        unsigned defer = 0;
        for (unsigned i = 0; i < 256; ++i) {
            if (y[i] == SG_DEFER) ++defer;
            else if (y[i] != SG_NO+(i & 1)) return SG_MISMATCH;
        }
        sg_print(&out, "lesson %u: %u definite, %u deferred, %" PRIu64 " teaching visits\n",
               h+1, 256-defer, defer, m.visits);
    }
    sg_print(&out, "One bad calibration, new session:\n");
    for (unsigned j = 0; j < 3; ++j) {
        TRY(sg_observe(rt, &s, sample+j, 1, &m));
        status(&s);
        activity(&m);
        TRY(sg_query(rt, &s, x, y, sizeof x));
        for (unsigned i = 0; i < 256; ++i)
            if (y[i] != (j < 2 ? SG_DEFER : SG_NO+(i & 1))) return SG_MISMATCH;
        sg_print(&out, "%s\n", j < 2 ? "256 deferred" : "256/256 correct after recovery");
    }
    sg_step trace[SG_PROBE_TICKS];
    sg_answer answer;
    TRY(sg_probe(rt, &s, 0xaa, &answer, trace, &m));
    if (answer != y[0xaa]) return SG_MISMATCH;
    sg_print(&out, "Instrumented read 0xaa: %u, ", answer == SG_YES);
    activity(&m);
    return SG_OK;
}

sg_error parse(int argc, char **argv, sg_round rounds[3]) {
    if (argc < 1 || argc > 3) return SG_INVALID;
    for (int j = 0; j < argc; ++j) {
        if (sg_len(argv[j]) != 12) return SG_INVALID;
        for (unsigned k = 0; k < 12; ++k) {
            unsigned pulse = (unsigned)(argv[j][k]-'0');
            if (pulse > 1) return SG_INVALID;
            rounds[j].samples[k/3] |= pulse << (k%3);
        }
    }
    return SG_OK;
}

sg_error observe(sg_runtime *rt, uint64_t at, sg_order order, int argc, char **argv) {
    sg_round rounds[3] = {0};
    TRY(parse(argc-1, argv+1, rounds));
    sg_session s;
    sg_stats m;
    TRY(sg_update(rt, argv[0], at, order, rounds, argc-1, &s, &m));
    saved = true;
    status(&s);
    activity(&m);
    return SG_OK;
}

void hex(const sg_digest *d) { for (unsigned i = 0; i < 32; ++i) sg_print(&out, "%02x", d->b[i]); }

void describe(const sg_entry *e) {
    char when[SG_UTC] = "unknown";
    if (e->time_ns) sg_utc(when, e->time_ns/1000000000);
    sg_print(&out, "entry=%" PRIu64 " epoch=%" PRIu32 " added=%u clock=%s backend=%s hash=",
           e->seq, e->epoch, e->count, when, sg_backend_name(e->backend));
    hex(&e->hash);
    sg_print(&out, "\n  ");
    status(&e->state);
}

/* SG_WITNESS names a directory that holds the witness of every log. */
const sg_log *log_at(const char *path) {
    static char name[4096];
    static sg_log log;
    const char *cut = sg_last(path, '/');
    log = (sg_log){.path = path};
    if (witnesses && *witnesses) {
        size_t n = sg_format(name, sizeof name, "%s/%s.head", witnesses, cut ? cut+1 : path);
        log.witness = n < sizeof name ? name : "";
    }
    return &log;
}

uint64_t wall_clock(void *user) {
    struct timespec now;
    (void)user;
    return !sg_os.clock_gettime(CLOCK_REALTIME, &now) && now.tv_sec > 0 ?
           (uint64_t)now.tv_sec*1000000000+(uint64_t)now.tv_nsec : 0;
}

sg_error record(sg_runtime *rt, uint64_t at, sg_order order, bool renew, int argc, char **argv) {
    sg_round rounds[3] = {0};
    TRY(parse(argc-1, argv+1, rounds));
    sg_entry e;
    sg_stats m;
    TRY(sg_log_append(rt, log_at(argv[0]), at, order, renew, rounds, argc-1, wall_clock, NULL, &e,
                      &m));
    saved = true;
    describe(&e);
    activity(&m);
    return SG_OK;
}

void show(void *user, const sg_entry *e) { (void)user; describe(e); }

sg_error history(const char *path) {
    sg_log_info info;
    return sg_log_verify(NULL, log_at(path), NULL, show, NULL, &info);
}

void report(const sg_log_info *info) {
    sg_print(&out, "verified=%" PRIu64 " epochs=%" PRIu64 " witnessed=%s foreign=%" PRIu64
           " clock_reversals=%" PRIu64 " torn_bytes=%u head=", info->entries, info->epochs,
           info->witnessed ? "yes" : "no", info->foreign, info->clock_reversals, info->torn);
    hex(&info->head);
    if (info->anchor != SG_LOG_HEAD) sg_print(&out, " anchor=%" PRIu64, info->anchor);
    sg_print(&out, "\n");
}

sg_error adopt(const char *path) {
    sg_log_info info;
    sg_error rc = sg_log_adopt(log_at(path), &info);
    saved = !rc;
    report(&info);
    return rc;
}

sg_error verify(sg_runtime *rt, int argc, char **argv) {
    if (argc < 1 || argc > 2) return SG_INVALID;
    sg_digest anchor;
    if (argc == 2) {
        if (sg_len(argv[1]) != 64) return SG_INVALID;
        for (unsigned i = 0; i < 64; ++i) {
            char c = argv[1][i];
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return SG_INVALID;
            unsigned v = (unsigned)(c <= '9' ? c-'0' : c-'a'+10);
            anchor.b[i/2] = (uint8_t)(i%2 ? anchor.b[i/2] | v : v << 4);
        }
    }
    sg_log_info info;
    sg_error rc = sg_log_verify(rt, log_at(argv[0]), argc == 2 ? &anchor : NULL, NULL, NULL, &info);
    report(&info);
    return rc;
}

/* A state file, or a log at its head or at any earlier entry. */
sg_error load(const char *path, uint64_t at, sg_session *s) {
    sg_error rc = at == SG_LOG_HEAD ? sg_load(path, s) : SG_CORRUPT;
    if (rc != SG_CORRUPT) return rc;
    sg_entry e;
    TRY(sg_log_load(log_at(path), at, &e));
    *s = e.state;
    return SG_OK;
}

sg_error ask(sg_runtime *rt, uint64_t at, int argc, char **argv) {
    if (argc < 2 || argc > 257) return SG_INVALID;
    sg_session s;
    TRY(load(argv[0], at, &s));
    uint8_t x[256], y[256];
    int n = argc-1;
    if (n == 1 && sg_equal(argv[1], "all")) {
        n = 256;
        for (int i = 0; i < n; ++i) x[i] = i;
    } else {
        for (int i = 0; i < n; ++i) {
            uint64_t v;
            if (!sg_number(argv[i+1], 255, &v)) return SG_INVALID;
            x[i] = v;
        }
    }
    TRY(sg_query(rt, &s, x, y, n));
    static const char *const answers[] = {"reject","0","1","defer"};
    for (int i = 0; i < n; ++i) sg_print(&out, "%u %s\n", x[i], answers[y[i]]);
    return SG_OK;
}

int usage(void) {
    sg_warn("sg [--backend neon|scalar|opencl|aie-model] [--order low|high] [--at N]\n"
                    "   demo | observe FILE 12BITS [12BITS ...] | status FILE | ask FILE BYTE...|all\n"
                    "   record|renew LOG 12BITS [12BITS ...] | history LOG | adopt LOG\n"
                    "   verify LOG [HASH] | replay LOG [HASH]\n"
                    "   status and ask also read a LOG, at its head or at entry N\n"
                    "   observe, record and renew change only a file that holds N rounds or entries\n"
                    "   the other commands take no --at\n");
    return 2;
}

int sg_main(int argc, char **argv, char **envp) {
#ifdef __aarch64__
    sg_backend backend = SG_NEON;
#else
    sg_backend backend = SG_SCALAR;
#endif
    sg_order order = SG_LOW_FIRST;
    uint64_t at = SG_LOG_HEAD;
    out = (sg_text){.buf = page, .size = sizeof page, .fd = 1};
    saved = false;
    /* A closed pipe then fails a write, which is reported, instead of ending
     * the program after a change was saved. Put back for the tests, which
     * run this in their own process. */
    void (*broken)(int) = signal(SIGPIPE, SIG_IGN);
    for (; *envp && !witnesses; ++envp)
        if (sg_starts(*envp, "SG_WITNESS=")) witnesses = *envp+11;
    if (argc > 0) { ++argv; --argc; }
    while (argc >= 2 && sg_starts(*argv, "--")) {
        if (sg_equal(*argv, "--order")) {
            if (sg_equal(argv[1], "high")) order = SG_HIGH_FIRST;
            else if (sg_equal(argv[1], "low")) order = SG_LOW_FIRST;
            else return usage();
        } else if (sg_equal(*argv, "--backend")) {
            for (backend = SG_SCALAR; backend < SG_AIE_DEVICE; ++backend)
                if (sg_equal(argv[1], sg_backend_name(backend))) break;
            if (backend == SG_AIE_DEVICE) return usage();
        } else if (sg_equal(*argv, "--at")) {
            uint64_t v;
            if (!sg_number(argv[1], SG_LOG_HEAD-1, &v)) return usage();
            at = v;
        } else return usage();
        argc -= 2; argv += 2;
    }
    sg_runtime *rt = NULL;
    bool written = true;
    sg_error rc = sg_open(&rt, backend);
    if (!rc) {
        const char *command = argc ? *argv : "demo";
        if (sg_equal(command, "observe")) rc = observe(rt, at, order, argc-1, argv+1);
        else if (sg_equal(command, "ask")) rc = ask(rt, at, argc-1, argv+1);
        else if (sg_equal(command, "record")) rc = record(rt, at, order, false, argc-1, argv+1);
        else if (sg_equal(command, "renew")) rc = record(rt, at, order, true, argc-1, argv+1);
        else if (argc == 2 && sg_equal(command, "status")) {
            sg_session s;
            rc = load(argv[1], at, &s);
            if (!rc) status(&s);
        } else if (at != SG_LOG_HEAD) rc = SG_INVALID; /* the others take no position */
        else if (argc < 2 && sg_equal(command, "demo")) rc = demo(rt, order);
        else if (argc == 2 && sg_equal(command, "history")) rc = history(argv[1]);
        else if (argc == 2 && sg_equal(command, "adopt")) rc = adopt(argv[1]);
        else if (sg_equal(command, "verify")) rc = verify(NULL, argc-1, argv+1);
        else if (sg_equal(command, "replay")) rc = verify(rt, argc-1, argv+1);
        else rc = SG_INVALID;
        written = sg_flush(&out);
        if (backend == SG_OPENCL) {
            uint64_t n = 0, ns = 0;
            (void)sg_cl_profile(rt, &n, &ns); /* cannot fail on an open OpenCL runtime */
            sg_warn("%s: dispatches=%" PRIu64 " kernel_ns=%" PRIu64 "\n", sg_device_name(rt), n, ns);
        }
    }
    sg_close(rt);
    (void)signal(SIGPIPE, broken);
    if (!rc && !written && saved) {
        sg_warn("sg: the change was saved, but its report could not be written\n");
        return 3;
    }
    if (!rc) return written ? 0 : 1;
    sg_warn("sg: %s: %s\n", sg_backend_name(backend), sg_error_text(rc));
    if (rc == SG_WITNESS)
        sg_warn("The witness is LOG.head, or in the SG_WITNESS directory. If it was never "
                        "there,\nand you trust the log as it stands, run: sg adopt LOG\n");
    if (rc == SG_STALE)
        sg_warn("The file does not hold the number of rounds or entries given with --at. An\n"
                "earlier attempt may have landed: status shows where the file is.\n");
    return rc == SG_INVALID ? usage() : 1;
}

int main(int argc, char **argv, char **envp) { return sg_main(argc, argv, envp); }
