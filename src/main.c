#include "internal.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>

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

static sg_error observe(sg_runtime *rt, sg_order order, int argc, char **argv) {
    if (argc < 2 || argc > 4) return SG_INVALID;
    sg_round rounds[3] = {0};
    for (int j = 1; j < argc; ++j) {
        if (strlen(argv[j]) != 12 || strspn(argv[j], "01") != 12) return SG_INVALID;
        for (unsigned k = 0; k < 12; ++k)
            rounds[j-1].samples[k/3] |= (argv[j][k]-'0') << (k%3);
    }
    sg_session s;
    sg_stats m;
    TRY(sg_update(rt, argv[0], order, rounds, argc-1, &s, &m));
    status(&s);
    activity(&m);
    return SG_OK;
}

static sg_error ask(sg_runtime *rt, int argc, char **argv) {
    if (argc < 2 || argc > 257) return SG_INVALID;
    sg_session s;
    TRY(sg_load(argv[0], &s));
    uint8_t x[256], y[256];
    int n = argc-1;
    if (n == 1 && !strcmp(argv[1], "all")) {
        n = 256;
        for (int i = 0; i < n; ++i) x[i] = i;
    } else {
        for (int i = 0; i < n; ++i) {
            char *end, *arg = argv[i+1];
            errno = 0;
            unsigned long v = strtoul(arg, &end, !strncmp(arg, "0x", 2) ? 16 : 10);
            if (errno || !*arg || *end || v > 255 || *arg < '0' || *arg > '9') return SG_INVALID;
            x[i] = v;
        }
    }
    TRY(sg_query(rt, &s, x, y, n));
    static const char *const answers[] = {"reject","0","1","defer"};
    for (int i = 0; i < n; ++i) printf("%u %s\n", x[i], answers[y[i]]);
    return SG_OK;
}

static int usage(void) {
    fprintf(stderr, "sg [--backend neon|scalar|opencl|aie-model] [--order low|high]\n"
                    "   demo | observe FILE 12BITS [12BITS ...] | status FILE | ask FILE BYTE...|all\n");
    return 2;
}

int main(int argc, char **argv) {
#ifdef __aarch64__
    sg_backend backend = SG_NEON;
#else
    sg_backend backend = SG_SCALAR;
#endif
    sg_order order = SG_LOW_FIRST;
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
        } else return usage();
        argc -= 2; argv += 2;
    }
    sg_runtime *rt = NULL;
    sg_error rc = sg_open(&rt, backend);
    if (!rc) {
        if (!argc || (argc == 1 && !strcmp(*argv, "demo"))) rc = demo(rt, order);
        else if (!strcmp(*argv, "observe")) rc = observe(rt, order, argc-1, argv+1);
        else if (!strcmp(*argv, "ask")) rc = ask(rt, argc-1, argv+1);
        else if (argc == 2 && !strcmp(*argv, "status")) {
            sg_session s;
            rc = sg_load(argv[1], &s);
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
    return rc == SG_INVALID ? usage() : 1;
}
