#include "internal.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <time.h>

static void status(const sg_session *s) {
    static const char *const states[] = {"hold", "ready", "conflict"};
    printf("rounds=%u order=%s status=%s candidates=0x%02x", s->rounds,
           s->order == SG_HIGH_FIRST ? "high" : "low", states[s->status], s->candidates);
    if (s->status == SG_READY) printf(" pin=%u", __builtin_ctz(s->candidates));
    putchar('\n');
}

static void activity(const sg_stats *m) {
    printf("ticks=%" PRIu64 " idle=%" PRIu64 " visits=%" PRIu64 " footprint=%" PRIu64
           " scheduled=%" PRIu64 " fired=%" PRIu64 " frames=%" PRIu64 "\n",
           m->ticks, m->idle, m->visits, m->footprint, m->scheduled, m->fired, m->frames);
}

static sg_error demo(sg_runtime *rt, sg_order order) {
    uint16_t state = 43;
    printf("backend=%s device=%s\n", sg_backend_name(rt->backend), sg_device_name(rt));
    for (unsigned i = 0; i < 4; ++i) {
        unsigned a, before = state;
        TRY(sg_gate(rt, &state, 0, 0, &a));
        printf("00: %u -> %u, answer=%u\n", before, state, a);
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
    puts("Trusted triplets, queries between lessons:");
    for (unsigned h = 0; h < 4; ++h) {
        TRY(sg_teach(rt, &learner, sample[1].samples[h], &m));
        TRY(sg_predict(rt, &learner, x, y, 256));
        unsigned defer = 0;
        for (unsigned i = 0; i < 256; ++i) {
            if (y[i] == SG_DEFER) ++defer;
            else if (y[i] != SG_NO+(i & 1)) return SG_MISMATCH;
        }
        printf("lesson %u: %u definite, %u deferred, %" PRIu64 " teaching visits\n",
               h+1, 256-defer, defer, m.visits);
    }
    puts("One bad calibration, new session:");
    for (unsigned j = 0; j < 3; ++j) {
        TRY(sg_observe(rt, &s, sample+j, 1, &m));
        status(&s);
        activity(&m);
        TRY(sg_query(rt, &s, x, y, sizeof x));
        for (unsigned i = 0; i < 256; ++i)
            if (y[i] != (j < 2 ? SG_DEFER : SG_NO+(i & 1))) return SG_MISMATCH;
        puts(j < 2 ? "256 deferred" : "256/256 correct after recovery");
    }
    sg_step trace[SG_PROBE_TICKS];
    sg_answer answer;
    TRY(sg_probe(rt, &s, 0xaa, &answer, trace, &m));
    if (answer != y[0xaa]) return SG_MISMATCH;
    printf("Instrumented read 0xaa: %u, ", answer == SG_YES);
    activity(&m);
    return SG_OK;
}

static sg_error parse(int argc, char **argv, sg_round rounds[3]) {
    if (argc < 1 || argc > 3) return SG_INVALID;
    for (int j = 0; j < argc; ++j) {
        if (strlen(argv[j]) != 12 || strspn(argv[j], "01") != 12) return SG_INVALID;
        for (unsigned k = 0; k < 12; ++k)
            rounds[j].samples[k/3] |= (argv[j][k]-'0') << (k%3);
    }
    return SG_OK;
}

static sg_error observe(sg_runtime *rt, sg_order order, int argc, char **argv) {
    sg_round rounds[3] = {0};
    TRY(parse(argc-1, argv+1, rounds));
    sg_session s;
    sg_stats m;
    TRY(sg_update(rt, argv[0], order, rounds, argc-1, &s, &m));
    status(&s);
    activity(&m);
    return SG_OK;
}

static void hex(const sg_digest *d) { for (unsigned i = 0; i < 32; ++i) printf("%02x", d->b[i]); }

static void describe(const sg_entry *e) {
    char when[32] = "unknown";
    time_t t = (time_t)(e->time_ns/1000000000);
    struct tm *utc = e->time_ns ? gmtime(&t) : NULL;
    if (utc) strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%SZ", utc);
    printf("entry=%" PRIu64 " epoch=%" PRIu32 " added=%u clock=%s backend=%s hash=",
           e->seq, e->epoch, e->count, when, sg_backend_name(e->backend));
    hex(&e->hash);
    printf("\n  ");
    status(&e->state);
}

/* SG_WITNESS names a directory that holds the witness of every log. */
static const sg_log *log_at(const char *path) {
    static char name[4096];
    static sg_log log;
    const char *dir = getenv("SG_WITNESS"), *cut = strrchr(path, '/');
    log = (sg_log){.path = path};
    if (dir && *dir) {
        int n = snprintf(name, sizeof name, "%s/%s.head", dir, cut ? cut+1 : path);
        log.witness = n < (int)sizeof name ? name : "";
    }
    return &log;
}

static uint64_t wall_clock(void *user) {
    struct timespec now;
    (void)user;
    return timespec_get(&now, TIME_UTC) && now.tv_sec > 0 ?
           (uint64_t)now.tv_sec*1000000000+(uint64_t)now.tv_nsec : 0;
}

static sg_error record(sg_runtime *rt, sg_order order, bool renew, int argc, char **argv) {
    sg_round rounds[3] = {0};
    TRY(parse(argc-1, argv+1, rounds));
    sg_entry e;
    sg_stats m;
    TRY(sg_log_append(rt, log_at(argv[0]), order, renew, rounds, argc-1, wall_clock, NULL, &e, &m));
    describe(&e);
    activity(&m);
    return SG_OK;
}

static void show(void *user, const sg_entry *e) { (void)user; describe(e); }

static sg_error history(const char *path) {
    sg_log_info info;
    return sg_log_verify(NULL, log_at(path), NULL, show, NULL, &info);
}

static void report(const sg_log_info *info) {
    printf("verified=%" PRIu64 " epochs=%" PRIu64 " witnessed=%s foreign=%" PRIu64
           " clock_reversals=%" PRIu64 " torn_bytes=%u head=", info->entries, info->epochs,
           info->witnessed ? "yes" : "no", info->foreign, info->clock_reversals, info->torn);
    hex(&info->head);
    if (info->anchor != SG_LOG_HEAD) printf(" anchor=%" PRIu64, info->anchor);
    putchar('\n');
}

static sg_error adopt(const char *path) {
    sg_log_info info;
    sg_error rc = sg_log_adopt(log_at(path), &info);
    report(&info);
    return rc;
}

static sg_error verify(sg_runtime *rt, int argc, char **argv) {
    if (argc < 1 || argc > 2) return SG_INVALID;
    sg_digest anchor;
    if (argc == 2) {
        if (strlen(argv[1]) != 64 || strspn(argv[1], "0123456789abcdef") != 64) return SG_INVALID;
        for (unsigned i = 0; i < 32; ++i) {
            char byte[3] = {argv[1][2*i], argv[1][2*i+1], 0};
            anchor.b[i] = (uint8_t)strtoul(byte, NULL, 16);
        }
    }
    sg_log_info info;
    sg_error rc = sg_log_verify(rt, log_at(argv[0]), argc == 2 ? &anchor : NULL, NULL, NULL, &info);
    report(&info);
    return rc;
}

/* A state file, or a log at its head or at any earlier entry. */
static sg_error load(const char *path, uint64_t at, sg_session *s) {
    sg_error rc = at == SG_LOG_HEAD ? sg_load(path, s) : SG_CORRUPT;
    if (rc != SG_CORRUPT) return rc;
    sg_entry e;
    TRY(sg_log_load(log_at(path), at, &e));
    *s = e.state;
    return SG_OK;
}

static bool number(const char *arg, unsigned long long max, unsigned long long *out) {
    char *end;
    errno = 0;
    *out = strtoull(arg, &end, !strncmp(arg, "0x", 2) ? 16 : 10);
    return !errno && !*end && *out <= max && *arg >= '0' && *arg <= '9';
}

static sg_error ask(sg_runtime *rt, uint64_t at, int argc, char **argv) {
    if (argc < 2 || argc > 257) return SG_INVALID;
    sg_session s;
    TRY(load(argv[0], at, &s));
    uint8_t x[256], y[256];
    int n = argc-1;
    if (n == 1 && !strcmp(argv[1], "all")) {
        n = 256;
        for (int i = 0; i < n; ++i) x[i] = i;
    } else {
        for (int i = 0; i < n; ++i) {
            unsigned long long v;
            if (!number(argv[i+1], 255, &v)) return SG_INVALID;
            x[i] = v;
        }
    }
    TRY(sg_query(rt, &s, x, y, n));
    static const char *const answers[] = {"reject","0","1","defer"};
    for (int i = 0; i < n; ++i) printf("%u %s\n", x[i], answers[y[i]]);
    return SG_OK;
}

static int usage(void) {
    fprintf(stderr, "sg [--backend neon|scalar|opencl|aie-model] [--order low|high] [--at ENTRY]\n"
                    "   demo | observe FILE 12BITS [12BITS ...] | status FILE | ask FILE BYTE...|all\n"
                    "   record|renew LOG 12BITS [12BITS ...] | history LOG | adopt LOG\n"
                    "   verify LOG [HASH] | replay LOG [HASH]\n"
                    "   status and ask also read a LOG, at its head or at --at ENTRY\n");
    return 2;
}

int main(int argc, char **argv) {
#ifdef __aarch64__
    sg_backend backend = SG_NEON;
#else
    sg_backend backend = SG_SCALAR;
#endif
    sg_order order = SG_LOW_FIRST;
    uint64_t at = SG_LOG_HEAD;
    ++argv; --argc;
    while (argc >= 2 && !strncmp(*argv, "--", 2)) {
        if (!strcmp(*argv, "--order")) {
            if (!strcmp(argv[1], "high")) order = SG_HIGH_FIRST;
            else if (!strcmp(argv[1], "low")) order = SG_LOW_FIRST;
            else return usage();
        } else if (!strcmp(*argv, "--backend")) {
            for (backend = SG_SCALAR; backend < SG_AIE_DEVICE; ++backend)
                if (!strcmp(argv[1], sg_backend_name(backend))) break;
            if (backend == SG_AIE_DEVICE) return usage();
        } else if (!strcmp(*argv, "--at")) {
            unsigned long long v;
            if (!number(argv[1], SG_LOG_HEAD-1, &v)) return usage();
            at = v;
        } else return usage();
        argc -= 2; argv += 2;
    }
    sg_runtime *rt = NULL;
    sg_error rc = sg_open(&rt, backend);
    if (!rc) {
        if (!argc || (argc == 1 && !strcmp(*argv, "demo"))) rc = demo(rt, order);
        else if (!strcmp(*argv, "observe")) rc = observe(rt, order, argc-1, argv+1);
        else if (!strcmp(*argv, "ask")) rc = ask(rt, at, argc-1, argv+1);
        else if (!strcmp(*argv, "record")) rc = record(rt, order, false, argc-1, argv+1);
        else if (!strcmp(*argv, "renew")) rc = record(rt, order, true, argc-1, argv+1);
        else if (argc == 2 && !strcmp(*argv, "history")) rc = history(argv[1]);
        else if (argc == 2 && !strcmp(*argv, "adopt")) rc = adopt(argv[1]);
        else if (!strcmp(*argv, "verify")) rc = verify(NULL, argc-1, argv+1);
        else if (!strcmp(*argv, "replay")) rc = verify(rt, argc-1, argv+1);
        else if (argc == 2 && !strcmp(*argv, "status")) {
            sg_session s;
            rc = load(argv[1], at, &s);
            if (!rc) status(&s);
        } else rc = SG_INVALID;
        if (backend == SG_OPENCL) {
            uint64_t n, ns;
            if (!sg_cl_profile(rt, &n, &ns))
                fprintf(stderr, "%s: dispatches=%" PRIu64 " kernel_ns=%" PRIu64 "\n",
                        sg_device_name(rt), n, ns);
        }
    }
    sg_close(rt);
    if (!rc) return ferror(stdout) ? 1 : 0;
    fprintf(stderr, "sg: %s: %s\n", sg_backend_name(backend), sg_error_text(rc));
    if (rc == SG_WITNESS)
        fprintf(stderr, "The witness is LOG.head, or in the SG_WITNESS directory. If it was never "
                        "there,\nand you trust the log as it stands, run: sg adopt LOG\n");
    return rc == SG_INVALID ? usage() : 1;
}
