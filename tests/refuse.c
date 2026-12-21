#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

/* Every wrong result must be refused. The modules that judge an executor are
 * compiled here around one that runs the circuit correctly and then changes
 * a single bit of the trace they see. */
enum { ACTIVE, BITS, PENDING, PLANES };
static struct { unsigned run, tick, plane, site; } flaw; /* run 0 for none */
static unsigned runs;

static void flip(sg_step *s, unsigned which, unsigned site) {
    sg_plane *p = which == ACTIVE ? &s->active : which == BITS ? &s->bits : &s->pending;
    p->w[site/64] ^= bit(site);
}
static sg_error spoiled(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                        sg_step *trace, size_t capacity, sg_stats *stats) {
    sg_error rc = sg_execute(rt, p, initial, trace, capacity, stats);
    if (!rc && ++runs == flaw.run) flip(trace+flaw.tick, flaw.plane, flaw.site);
    return rc;
}
static void spoil(unsigned run, unsigned tick, unsigned which, unsigned site) {
    flaw.run = run;
    flaw.tick = tick;
    flaw.plane = which;
    flaw.site = site;
    runs = 0;
}

#define sg_execute spoiled
#include "../src/session.c"
#include "../src/learning.c"
#undef sg_execute
#include "../src/opencl.c"

/* The demo judges whole answers, so its wrong ones are made here. */
enum { NOTHING, GATE, STATE, LESSON, LATTER, FIRST, LAST, PROBE };
static unsigned wrong, calls, when;
static bool now(unsigned kind) { return wrong == kind && ++calls == when; }
static uint8_t other(uint8_t y) { return y == SG_YES ? SG_NO : SG_YES; }

static sg_error bad_gate(sg_runtime *rt, uint16_t *state, unsigned *y) {
    sg_error rc = sg_gate(rt, state, y);
    if (now(GATE)) *y ^= 1;
    if (now(STATE)) *state ^= 1;
    return rc;
}
static sg_error bad_predict(sg_runtime *rt, const sg_learner *s, const uint8_t *x, uint8_t *y, size_t n) {
    sg_error rc = sg_predict(rt, s, x, y, n);
    size_t i = 0;
    while (i+1 < n && y[i] == SG_DEFER) ++i;
    if (now(LESSON)) y[i] = other(y[i]);
    while (n > 1 && y[n-1] == SG_DEFER) --n;
    if (now(LATTER)) y[n-1] = other(y[n-1]);
    return rc;
}
static sg_error bad_query(sg_runtime *rt, const sg_session *s, const uint8_t *x, uint8_t *y, size_t n) {
    sg_error rc = sg_query(rt, s, x, y, n);
    if (now(FIRST)) y[0] = other(y[0]);
    if (now(LAST)) y[n-1] = other(y[n-1]);
    return rc;
}
static sg_error bad_probe(sg_runtime *rt, const sg_session *s, uint8_t x, sg_answer *y,
                          sg_step trace[SG_PROBE_TICKS], sg_stats *stats) {
    sg_error rc = sg_probe(rt, s, x, y, trace, stats);
    if (now(PROBE)) *y = other(*y);
    return rc;
}

#define sg_gate bad_gate
#define sg_predict bad_predict
#define sg_query bad_query
#define sg_probe bad_probe
#define main program_main /* the program calls sg_main */
#include "../src/main.c"
#undef main
#undef sg_probe
#undef sg_query
#undef sg_predict
#undef sg_gate

/* A state file as RUNTIME.md lays it out, written here and not by the
 * library, so that the two must agree. */
enum { DATA = 72, SIZE = DATA+4 };
static uint32_t crc(const uint8_t *buf) {
    uint32_t r = UINT32_MAX;
    for (unsigned i = 0; i < DATA; ++i) {
        r ^= buf[i];
        for (unsigned b = 0; b < 8; ++b) r = r >> 1 ^ (r & 1 ? 0xedb88320u : 0);
    }
    return ~r;
}
static void encode_state(const sg_session *s, uint8_t buf[SIZE]) {
    memcpy(buf, "SGS1", 4);
    buf[4] = s->order;
    buf[5] = s->rounds;
    buf[6] = s->status;
    buf[7] = s->candidates;
    for (unsigned j = 0; j < 3; ++j) memcpy(buf+8+4*j, s->raw[j].samples, 4);
    for (unsigned j = 0; j < 3; ++j) buf[20+j] = s->reports[j];
    buf[23] = 0;
    for (unsigned j = 0; j < 48; ++j) buf[24+j] = (uint8_t)(s->field.w[j/8] >> (8*(j%8)));
    uint32_t sum = crc(buf);
    for (unsigned j = 0; j < 4; ++j) buf[DATA+j] = (uint8_t)(sum >> (8*j));
}

static sg_runtime *rt;
static sg_round truth[3];

static sg_session observed(const sg_round *r, unsigned n) {
    sg_session s;
    sg_start(&s, SG_LOW_FIRST);
    spoil(0, 0, 0, 0);
    OK(sg_observe(rt, &s, r, n, NULL));
    return s;
}

/* Change each bit of a recovery trace in turn. Acceptance itself must refuse
 * the ones it is there to check. Any other may pass only if the session is
 * right all the same, or if the independent check of its field refuses it. */
static void recoveries(void) {
    sg_session want = observed(truth, 3), start;
    sg_start(&start, SG_LOW_FIRST);
    start.rounds = 3;
    memcpy(start.raw, truth, sizeof truth);
    OK(sg_compile_recovery(&rt->program, &start, 0));
    OK(sg_execute(rt, &rt->program, &start.field, rt->trace, SG_TICKS, NULL));
    unsigned refused = 0, vetoed = 0;
    for (unsigned t = 0; t < 616; ++t) for (unsigned k = 0; k < PLANES; ++k)
        for (unsigned i = 0; i < SG_SITES; ++i) {
            sg_session s = start;
            flip(rt->trace+t, k, i);
            sg_error rc = sg_accept(&s, 0, rt->trace);
            flip(rt->trace+t, k, i);
            CHECK(!rc || rc == SG_MISMATCH);
            /* The voter must be at rest when a vote ends, not at another tick. */
            for (unsigned j = 1; j < 3; ++j)
                if (k == BITS && i-SG_VOTER < 12 && t-sg_begin[j]-136 < 8*13 && (t-sg_begin[j]-136)%13 == 12) CHECK(rc);
            /* The switches that a bank leaves are read after its fourth vote. */
            for (unsigned j = 0; j < 3; ++j)
                if (k == BITS && t == sg_begin[j]+132 && i-j*SG_BANK < 40 && (i-j*SG_BANK)%5 < 2) CHECK(rc);
            if (rc) ++refused;
            else if (!same(&s, &want)) { CHECK(sg_validate(&s) == SG_CORRUPT); ++vetoed; }
        }
    /* A bank: 128 quiet ticks of 8 rails, 4 votes of 2 taps, and 4 readings
     * of 8 rails at its end. The two votes between banks: 8 taps and 8 x 12
     * switches at rest each, and after the last one 8 x 8 rails. */
    CHECK(refused == 3*(128*8+4*2+4*8) + 2*(8+8*12) + 8*8);
    /* All that remains is the field, less what was already checked in it. */
    CHECK(vetoed == SG_SITES-12);
    /* The same through the public call, which must then change nothing. */
    for (unsigned i = 0; i < SG_SITES; ++i) {
        sg_session s, before;
        sg_start(&s, SG_LOW_FIRST);
        before = s;
        spoil(1, 615, BITS, i);
        CHECK(sg_observe(rt, &s, truth, 3, NULL) == SG_MISMATCH && same(&s, &before));
    }
    /* An installation after two reports is a second circuit of 24 sites. */
    for (unsigned i = 0; i < 24; ++i) {
        sg_session s, before;
        sg_start(&s, SG_LOW_FIRST);
        before = s;
        spoil(2, 2, BITS, i);
        CHECK(sg_observe(rt, &s, truth+1, 2, NULL) == SG_MISMATCH && same(&s, &before));
    }
    printf("recovery: %u wrong bits refused, %u more by the check of the field, the rest harmless\n",
           refused, vetoed);
}

/* An instrumented read rests on two taps and the eight switches it restores. */
static void probes(void) {
    sg_session s = observed(truth, 3);
    for (unsigned x = 0; x < 256; x += 85) {
        unsigned refused = 0;
        sg_step trace[SG_PROBE_TICKS];
        sg_answer want, got;
        spoil(0, 0, 0, 0);
        OK(sg_probe(rt, &s, x, &want, trace, NULL));
        for (unsigned t = 0; t < SG_PROBE_TICKS; ++t) for (unsigned k = 0; k < PLANES; ++k)
            for (unsigned i = 0; i < SG_SITES; ++i) {
                spoil(1, t, k, i);
                sg_error rc = sg_probe(rt, &s, x, &got, trace, NULL);
                CHECK(rc == SG_MISMATCH || (!rc && got == want));
                refused += rc == SG_MISMATCH;
            }
        CHECK(refused == 2+8);
    }
}

/* A lesson rests on its two taps, the working switches and the records. */
static void lessons(void) {
    for (unsigned keep = 0; keep < 2; ++keep) {
        sg_learner before, want;
        uint8_t x = 1, y;
        spoil(0, 0, 0, 0);
        OK(sg_clean_start(&before, SG_LOW_FIRST, keep ? SG_KEEP_RECORDS : SG_WORKING_ONLY));
        OK(sg_teach(rt, &before, 7, NULL));
        want = before;
        OK(sg_teach(rt, &want, 1, NULL));
        unsigned refused = 0;
        for (unsigned t = 0; t < 34; ++t) for (unsigned k = 0; k < PLANES; ++k)
            for (unsigned i = 0; i < SG_SITES; ++i) {
                sg_learner s = before;
                spoil(1, t, k, i);
                sg_error rc = sg_teach(rt, &s, 1, NULL);
                if (rc) CHECK(rc == SG_MISMATCH && !memcmp(&s, &before, sizeof s));
                else CHECK(sg_rails(&s.field, 1) == sg_rails(&want.field, 1));
                refused += rc == SG_MISMATCH;
            }
        CHECK(refused == 2+8+8);
        /* Records and working switches that disagree are not used either. */
        for (unsigned i = 0; i < 16; ++i) {
            sg_learner s = want;
            s.field.w[0] ^= bit(5*(i/2)+i%2);
            spoil(0, 0, 0, 0);
            CHECK(sg_predict(rt, &s, &x, &y, 1) == (keep || i%2 == 0 ? SG_MISMATCH : SG_OK));
            CHECK(sg_teach(rt, &s, 1, NULL) == (keep || i%2 == 0 ? SG_MISMATCH : SG_OK));
        }
    }
    puts("reads and lessons: every wrong bit refused unless the answer is right");
}

/* A driver that returns prepared traces for two lanes. */
static sg_step served[2*SG_PROBE_TICKS];
static U stuck[2];
static Obj buffer(Obj context, L flags, size_t size, void *host, int *err) {
    (void)context; (void)size;
    *err = 0;
    return flags & 1 ? (Obj)served : flags & 2 ? (Obj)stuck : host;
}
static int argument(Obj k, U i, size_t n, const void *v) { (void)k; (void)i; (void)n; (void)v; return 0; }
static int launched(Obj q, Obj k, U d, const size_t *a, const size_t *n, const size_t *l, U w,
                    const Obj *e, Obj *event) {
    (void)q; (void)k; (void)d; (void)a; (void)n; (void)l; (void)w; (void)e; (void)event;
    return 0;
}
static int fetched(Obj q, Obj from, U b, size_t at, size_t n, void *to, U w, const Obj *e, Obj *event) {
    (void)q; (void)b; (void)w; (void)e; (void)event;
    memcpy(to, (uint8_t *)from+at, n);
    return 0;
}
static int timed(Obj e, U what, size_t n, void *to, size_t *size) {
    (void)e; (void)what; (void)size;
    memset(to, 0, n);
    return 0;
}
static int released(Obj o) { (void)o; return 0; }

/* What a GPU returns is checked against the circuit at every tick. */
static void readbacks(void) {
    static sg_step trace[2*SG_PROBE_TICKS];
    sg_session s = observed(truth, 3);
    sg_program *p = &rt->program;
    OK(sg_compile_probe(p, 0x5a));
    p->drive[1] = p->drive[0];
    OK(sg_execute(rt, p, &s.field, trace, SG_PROBE_TICKS, NULL));
    OK(check_readback(p, &s.field, NULL, trace));
    for (unsigned t = 0; t < SG_PROBE_TICKS; ++t) for (unsigned k = 0; k < PLANES; ++k)
        for (unsigned i = 0; i < SG_SITES; ++i) {
            flip(trace+t, k, i);
            if (k != PENDING) CHECK(sg_audit(p, &s.field, trace, NULL));
            if (k != BITS) CHECK(check_readback(p, &s.field, NULL, trace) == SG_MISMATCH);
            flip(trace+t, k, i);
        }
    /* One bad lane condemns the batch, whatever the lanes after it say. */
    static struct sg_cl driver;
    driver.CreateBuffer = buffer;
    driver.SetKernelArg = argument;
    driver.EnqueueNDRangeKernel = launched;
    driver.EnqueueReadBuffer = fetched;
    driver.GetEventProfilingInfo = timed;
    driver.ReleaseMemObject = driver.ReleaseEvent = released;
    rt->cl = &driver;
    sg_plane launches[] = {p->drive[0], p->drive[0]};
    for (unsigned bad = 0; bad < 4; ++bad) for (unsigned hit = 0; hit < 4; ++hit) {
        for (unsigned j = 0; j < 2; ++j) {
            memcpy(served+j*SG_PROBE_TICKS, trace, SG_PROBE_TICKS*sizeof *trace);
            if (bad >> j & 1) flip(served+j*SG_PROBE_TICKS+9, ACTIVE, 300);
            stuck[j] = hit >> j & 1;
        }
        static sg_step got[2*SG_PROBE_TICKS];
        sg_error want = hit & 1 ? SG_COLLISION : bad & 1 ? SG_MISMATCH :
                        hit & 2 ? SG_COLLISION : bad & 2 ? SG_MISMATCH : SG_OK;
        CHECK(sg_cl_run(rt, p, &s.field, launches, 2, got) == want);
    }
    rt->cl = NULL;
    /* A collision that the device did not report. */
    sg_plane blank = {{0}};
    sg_reset(p, 2);
    OK(sg_grid(p, 2, 2));
    OK(sg_drive(p, 0, 0));
    OK(sg_run_cpu(p, &blank, trace, false));
    OK(check_readback(p, &blank, NULL, trace));
    OK(sg_drive(p, 1, 2));
    CHECK(check_readback(p, &blank, NULL, trace) == SG_COLLISION);
    puts("GPU results: every wrong bit, a bad lane before a good one, an unreported collision");
}

/* The reply of an AIE device for one site, in all values from 0 to 2 of the
 * seven channels read. Only the true reply may pass. */
enum { CHANNELS = 7, REPLIES = 2187 };
static uint8_t reply[SG_TENSOR], (*pixel)[16];
static sg_error replay(void *user, const uint8_t *packet, uint8_t *to) {
    if (user) return sg_aie_model(NULL, packet, reply);
    memcpy(to, reply, sizeof reply);
    return SG_OK;
}
static void replies(void) {
    sg_runtime *device;
    OK(sg_open(&device, SG_AIE_DEVICE));
    unsigned accepted = 0;
    /* One or two ticks per frame, the site visited or not, its switch either way. */
    for (unsigned ticks = 1; ticks < 3; ++ticks) for (unsigned state = 0; state < 4; ++state) {
        sg_program *p = &rt->program;
        unsigned site = ticks-1; /* visited from below on the second tick */
        sg_plane initial = {{0}};
        if (state & 1) put(&initial, site);
        sg_reset(p, ticks);
        OK(sg_grid(p, 1, ticks));
        if (state & 2) OK(sg_drive(p, 0, 0));
        sg_step want[2], got[2];
        OK(sg_execute(rt, p, &initial, want, 2, NULL));
        OK(sg_attach_aie(device, replay, device));
        (void)sg_aie_run(device, p, &initial, got, NULL); /* only to learn the true reply */
        OK(sg_attach_aie(device, replay, NULL));
        pixel = (uint8_t (*)[16])reply+120*(89-site);
        uint8_t right[CHANNELS];
        memcpy(right, *pixel, CHANNELS);
        for (unsigned v = 0; v < REPLIES; ++v) {
            uint8_t *o = *pixel;
            for (unsigned c = 0, rest = v; c < CHANNELS; ++c, rest /= 3) o[c] = rest%3;
            /* A single tick leaves the second one's channels unread; its
             * visit, channel 0, must only agree with the sum in channel 4. */
            bool good = ticks == 2 ? !memcmp(o, right, CHANNELS) :
                        o[1] == right[1] && o[5] == right[5] && o[6] == right[6] &&
                        o[0] < 2 && o[4] == o[1]+o[0];
            sg_error rc = sg_aie_run(device, p, &initial, got, NULL);
            if (o[1] == right[1]) CHECK(rc == (good ? SG_OK : SG_MISMATCH));
            if (!rc) rc = sg_audit(p, &initial, got, NULL);
            CHECK(good ? !rc && !memcmp(got, want, ticks*sizeof *got) : rc == SG_MISMATCH);
            accepted += good;
        }
    }
    sg_close(device);
    CHECK(accepted == 4*(2*9)+4);
    printf("AIE replies: %u of %u accepted, all of them right\n", accepted, 8*REPLIES);
}

static void demos(void) {
    static const unsigned times[] = {1, 4, 4, 4, 4, 3, 3, 1};
    for (wrong = NOTHING; wrong <= PROBE; ++wrong) for (when = 1; when <= times[wrong]; ++when) {
        out = (sg_text){.buf = page, .size = sizeof page, .fd = -1};
        calls = 0;
        spoil(0, 0, 0, 0);
        CHECK(demo(rt, SG_LOW_FIRST) == (wrong == NOTHING ? SG_OK : SG_MISMATCH));
    }
    wrong = NOTHING;
    puts("demo: a wrong answer, state or lesson ends it with an error");
}

/* Every field of a session follows from its order and raw rounds. Each is
 * changed here alone, then again inside a file with a valid checksum. */
static void sessions(const char *path) {
    sg_session ready = observed(truth, 3), hold = observed(truth, 1), bad[32];
    unsigned n = 0;
    OK(sg_validate(&ready));
    OK(sg_validate(&hold));
#define BAD(from, change) do { CHECK(n < 32); bad[n] = from; bad[n].change; ++n; } while (0)
    BAD(ready, order = 2);
    BAD(ready, order = 255);
    BAD(ready, rounds = 4);
    BAD(ready, status = SG_HOLD);
    BAD(ready, status = SG_CONFLICT);
    BAD(ready, candidates ^= 128);
    for (unsigned j = 0; j < 3; ++j) BAD(ready, reports[j] ^= 1);
    for (unsigned h = 0; h < 4; ++h) {
        BAD(ready, raw[h%3].samples[h] |= 8); /* still the same majority */
        BAD(hold, raw[1+h%2].samples[h] = 1); /* a round that did not happen */
    }
#undef BAD
    enum { FIELD = 24 }; /* where the switches begin */
    uint8_t buf[SIZE], good[SIZE];
    sg_session s;
    encode_state(&ready, good);
    for (unsigned i = 0; i < n+5+SG_SITES; ++i) {
        if (i < n) {
            CHECK(sg_validate(bad+i) == SG_CORRUPT);
            encode_state(bad+i, buf);
        } else {
            memcpy(buf, good, SIZE);
            /* The four letters, the spare byte, then every switch. */
            if (i < n+5) buf[i < n+4 ? i-n : 23] ^= 1;
            else buf[FIELD+(i-n-5)/8] ^= (uint8_t)(1u << (i-n-5)%8);
            uint32_t sum = crc(buf);
            for (unsigned j = 0; j < 4; ++j) buf[DATA+j] = sum >> (8*j);
        }
        int fd = open(path, O_WRONLY|O_CREAT|O_TRUNC, 0600);
        CHECK(fd >= 0 && write(fd, buf, SIZE) == SIZE && !close(fd));
        s = hold;
        CHECK(sg_load(path, &s) == SG_CORRUPT && same(&s, &hold));
    }
    int fd = open(path, O_WRONLY|O_TRUNC);
    CHECK(fd >= 0 && write(fd, good, SIZE) == SIZE && !close(fd));
    OK(sg_load(path, &s));
    CHECK(same(&s, &ready) && !unlink(path));
    printf("state files: %u forgeries with valid checksums refused\n", n+5+SG_SITES);
}

int main(int argc, char **argv) {
    char path[1100];
    CHECK(argc == 1 && snprintf(path, sizeof path, "%s.state", argv[0]) < (int)sizeof path);
    truth[0] = code(11);
    truth[1] = truth[2] = code(8);
    OK(sg_open(&rt, HOST));
    recoveries();
    probes();
    lessons();
    readbacks();
    replies();
    demos();
    sessions(path);
    sg_close(rt);
    return 0;
}
