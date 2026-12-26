#define _DARWIN_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "check.h"
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;
static sg_runtime *scalar, *host;
static uint8_t questions[256];
static uint64_t compared;

static void compare(const sg_step *a, const sg_step *b, unsigned ticks) {
    for (unsigned t = 0; t < ticks; ++t) {
        if (memcmp(a+t, b+t, sizeof(*a))) {
            fprintf(stderr, "tick %u differs\n", t);
            exit(1);
        }
    }
    compared += ticks;
}

/* Score from logical pin numbers and the four public test patterns,
 * independently of the runtime's permutation and field extraction. */
static unsigned report(unsigned word, unsigned order) {
    static const unsigned patterns[][4] = {{170,204,240,105}, {240,204,170,105}};
    unsigned mask = 255;
    for (unsigned i = 0; i < 4; ++i)
        mask &= patterns[order][i] ^ (((word >> i) & 1) ? 0 : 255);
    return mask;
}

static void read_all(sg_runtime *rt, const sg_session *s, unsigned mask) {
    sg_session saved = *s;
    uint8_t result[256];
    OK(sg_query(rt, s, questions, result, 256));
    for (unsigned x = 0; x < 256; ++x)
        CHECK(result[x] == (s->status == SG_HOLD ? SG_DEFER : oracle(mask, x)));
    CHECK(same(&saved, s));
}

static void readers(sg_runtime *rt) {
    uint8_t a[256], b[256];
    for (unsigned order = 0; order < 2; ++order) {
        for (unsigned m = 0; m < 256; ++m) {
            uint8_t physical = sg_place(m, order);
            OK(sg_read(scalar, physical, order, questions, a, 256));
            /* Question 0 ends with a launch into all eight, and a second puts them back. */
            OK(sg_read(scalar, physical, order, questions, b, 1));
            CHECK(sg_rails(&scalar->trace[SG_QUERY_TICKS-1].bits, 1) == (uint8_t)~physical);
            OK(sg_read(rt, physical, order, questions, b, 256));
            for (unsigned x = 0; x < 256; ++x)
                CHECK(a[x] == oracle(m, x) && b[x] == a[x]);
        }
        for (unsigned n = 1; n < 130; ++n) {
            memcpy(a, questions, 256);
            OK(sg_read(rt, sg_place(0x91, order), order, a, a, n));
            for (unsigned x = 0; x < 256; ++x) CHECK(a[x] == (x < n ? oracle(0x91, x) : x));
        }
    }
    puts("reader: 2 placements x 256 subsets x 256 questions, in-place lengths 1..129");
}

static void raw(sg_runtime *rt) {
    for (unsigned order = 0; order < 2; ++order) {
        for (unsigned v = 0; v < 4096; ++v) {
            sg_round r;
            unsigned word = 0;
            for (unsigned h = 0; h < 4; ++h) {
                unsigned triplet = (v >> (3*h)) & 7;
                r.samples[h] = triplet;
                word |= ((0xe8u >> triplet) & 1) << h;
            }
            sg_session a, b;
            sg_start(&a, order);
            sg_start(&b, order);
            OK(sg_observe(scalar, &a, &r, 1, NULL));
            OK(sg_observe(rt, &b, &r, 1, NULL));
            compare(scalar->trace, rt->trace, 136);
            CHECK(same(&a, &b) && b.status == SG_HOLD);
            CHECK(sg_place(b.reports[0], order) == report(word, order));
        }
    }
    puts("raw triplets: 4096 histories x 2 placements");
}

static void clean(sg_runtime *rt) {
    uint64_t removed = 0;
    for (unsigned order = 0; order < 2; ++order) {
        for (unsigned value = 0; value < 4096; ++value) {
            sg_learner a, b;
            OK(sg_clean_start(&a, order, SG_KEEP_RECORDS));
            OK(sg_clean_start(&b, order, SG_WORKING_ONLY));
            unsigned allowed = 255;
            for (unsigned h = 0; h < 4; ++h) {
                uint8_t triplet = (value >> (3*h)) & 7;
                sg_stats x, y;
                OK(sg_teach(scalar, &a, triplet, &x));
                OK(sg_teach(rt, &b, triplet, &y));
                CHECK(x.ticks == 34 && x.scheduled == 156 && y.fired == x.fired);
                CHECK(!x.protected_site_ticks && y.protected_site_ticks == 8*34 && !y.written_record_ticks);
                unsigned pattern = sg_lesson_word(order, h);
                allowed &= ((0xe8 >> triplet) & 1) ? pattern : 255 ^ pattern;
                CHECK(sg_place(255 ^ sg_rails(&b.field, 1), order) == allowed);
                CHECK(x.visits >= y.visits);
                removed += x.visits-y.visits;
                for (unsigned t = 0; t < 34; ++t) {
                    sg_step want = scalar->trace[t];
                    for (unsigned i = 0; i < 8; ++i) {
                        if (has(&want.active, 5*i)) clear_bit(&want.pending, 5*i+1);
                        clear_bit(&want.active, 5*i);
                        clear_bit(&want.bits, 5*i);
                    }
                    CHECK(!memcmp(&want, rt->trace+t, sizeof want));
                }
                if (value < 16 || value == 4095) {
                    uint8_t result[256];
                    OK(sg_predict(rt, &b, questions, result, 256));
                    for (unsigned i = 0; i < 256; ++i) CHECK(result[i] == oracle(allowed,i));
                }
            }
            CHECK(sg_teach(rt, &b, 7, NULL) == SG_SEALED);
        }
    }
    CHECK(removed == 61440);
    printf("clean: 8192 histories, working-only removed %" PRIu64 " visits\n", removed);
}

/* Exactly the sites asked for are frozen, from the tick asked for. A reader
 * and a lesson without records freeze the eight record switches throughout. */
static void frozen(const sg_program *p, unsigned from, unsigned first, unsigned count, unsigned step) {
    for (unsigned t = 0; t < p->ticks; ++t) for (unsigned i = 0; i < SG_SITES; ++i)
        CHECK(has(&p->hold[t], i) == (t >= from && i >= first && i < first+count*step && !((i-first)%step)));
}
static void freezes(sg_runtime *rt) {
    sg_program *p = &rt->program;
    for (unsigned first = 0; first < SG_SITES; first += first < 130 ? 1 : 23)
        for (unsigned count = 0; count <= SG_SITES-first; count += count < 3 ? 1 : 61) {
            sg_reset(p, 3);
            OK(sg_grid(p, 6, 64));
            OK(sg_freeze(p, count%4, first, count));
            frozen(p, count%4, first, count, 1);
        }
    OK(sg_compile_reader(p));
    frozen(p, 0, 0, 8, 5);
    sg_learner s;
    OK(sg_clean_start(&s, SG_LOW_FIRST, SG_WORKING_ONLY));
    OK(sg_compile_clean(p, &s, 7));
    frozen(p, 0, 0, 8, 5);
}

static void miswire(sg_runtime *rt) {
    unsigned detected = 0, wrong = 0;
    for (unsigned word = 0; word < 16; ++word) {
        if (!report(word, SG_LOW_FIRST)) continue;
        for (unsigned i = 0; i < 8; ++i) for (unsigned j = i+1; j < 8; ++j) {
            sg_session s;
            sg_start(&s, SG_LOW_FIRST);
            s.rounds = 3;
            s.raw[0] = s.raw[1] = s.raw[2] = code(word);
            sg_program *p = &rt->program;
            OK(sg_compile_recovery(p, &s, 0));
            for (unsigned k = 1; k <= p->wires; ++k) {
                sg_link *l = p->links+k;
                if (l->dest == SG_FINAL+5*i) l->dest = SG_FINAL+5*j;
                else if (l->dest == SG_FINAL+5*j) l->dest = SG_FINAL+5*i;
            }
            OK(sg_execute(rt, p, &s.field, rt->trace, SG_TICKS, NULL));
            wrong += sg_place(255 ^ sg_rails(&rt->trace[615].bits, SG_FINAL+1),
                              SG_LOW_FIRST) != report(word, SG_LOW_FIRST);
            detected += sg_accept(&s, 0, rt->trace) == SG_MISMATCH;
        }
    }
    CHECK(detected == 224 && wrong == 56);
    puts("installation: 224/224 swapped destination pairs detected, including 56 wrong winners");
}

static void recovery(sg_runtime *rt) {
    for (unsigned order = 0; order < 2; ++order) {
        unsigned bounded = 0, early = 0, ambiguous = 0, impossible = 0, resumed = 0;
        uint64_t protected = 0;
        for (unsigned a = 0; a < 16; ++a) for (unsigned b = 0; b < 16; ++b) {
            sg_round r[3] = {code(a), code(b)};
            unsigned x = report(a, order), y = report(b, order), possible = x|y;
            sg_session prefix;
            sg_start(&prefix, order);
            sg_stats m;
            OK(sg_observe(rt, &prefix, r, 2, &m));
            CHECK(prefix.candidates == possible);
            if (!possible) { CHECK(prefix.status == SG_CONFLICT); ++impossible; }
            else if (pop8(possible) == 1) {
                /* Two circuits: the recovery, then an installation of 3 ticks that
                 * writes 7 records in the first. */
                sg_session first;
                sg_stats part;
                sg_start(&first, order);
                first.rounds = 2;
                memcpy(first.raw, r, 2*sizeof *r);
                OK(sg_compile_recovery(&rt->program, &first, 0));
                OK(sg_execute(rt, &rt->program, &first.field, rt->trace, SG_TICKS, &part));
                CHECK(prefix.status == SG_READY && part.ticks == 376 && m.ticks == 376+3);
                CHECK(m.written_record_ticks == part.written_record_ticks+2*7);
                /* Its seven pulses cross three sites each, none of them the recovery's. */
                CHECK(m.visits == part.visits+7*3 && m.footprint == part.footprint+7*3);
                CHECK(m.idle == part.idle && m.frames == part.frames);
                ++early;
            } else { CHECK(prefix.status == SG_HOLD); ++ambiguous; }
            read_all(rt, &prefix, possible);
            for (unsigned c = 0; c < 16; ++c) {
                r[2] = code(c);
                unsigned z = report(c, order), winner = (x&y)|(x&z)|(y&z);
                sg_session s, ref;
                sg_start(&s, order);
                sg_start(&ref, order);
                OK(sg_observe(scalar, &ref, r, 3, NULL));
                OK(sg_observe(rt, &s, r, 3, &m));
                CHECK(m.ticks == 616 && m.scheduled == 1960 && rt->program.sites == 356);
                CHECK(m.protected_site_ticks == 85376 && m.written_record_ticks > 0);
                CHECK(m.footprint <= 356 && m.visits >= m.footprint);
                CHECK(same(&s, &ref) && s.candidates == winner);
                CHECK(s.status == (winner ? SG_READY : SG_CONFLICT));
                compare(scalar->trace, rt->trace, 616);
                for (unsigned t = 0; t < 616; ++t)
                    for (unsigned k = 0; k < SG_WORDS; ++k)
                        protected += __builtin_popcountll(rt->program.hold[t].w[k]);
                if (winner) {
                    ++bounded;
                    if (prefix.status == SG_READY) CHECK(possible == winner);
                    if (a == b && b == c) {
                        for (unsigned q = 0; q < 256; ++q) {
                            sg_step trace[SG_PROBE_TICKS];
                            sg_answer answer;
                            OK(sg_probe(rt, &s, q, &answer, trace, &m));
                            CHECK(m.ticks == 22 && m.scheduled == 56 && m.visits == 33);
                            CHECK(m.protected_site_ticks == 22*(SG_FINAL+8));
                            CHECK(answer == oracle(winner, q));
                        }
                    }
                }
                sg_session split = prefix;
                if (prefix.status == SG_HOLD) {
                    OK(sg_observe(rt, &split, r+2, 1, &m));
                    CHECK(same(&s, &split) && m.ticks == 240);
                    compare(scalar->trace+376, rt->trace, 240);
                    ++resumed;
                } else {
                    CHECK(sg_observe(rt, &split, r+2, 1, NULL) == SG_SEALED && same(&split, &prefix));
                }
                if (winner || !c) read_all(rt, &s, winner);
            }
        }
        CHECK(bounded == 368 && early == 136 && ambiguous == 56 && impossible == 64);
        CHECK(protected == UINT64_C(349700096));
        printf("order %u: 4096 triples, %u in budget, %u early, %u held, %u impossible, "
               "%u continuations, %" PRIu64 " retired site-ticks\n",
               order, bounded, early, ambiguous, impossible, resumed, protected);
    }
}

static void faults(sg_runtime *rt);
static sg_error bad_tensor(void *user, const uint8_t *packet, uint8_t *out) {
    (void)user; (void)packet;
    memset(out, 0, SG_TENSOR);
    return SG_OK;
}

/* This executable also acts as a local, device-free peer for the real
 * one-frame stream protocol. The model computes the reply from stdin. */
/* The transport cannot be cancelled: a client that never sees the end of
 * its input waits for ever, and so does its caller. Both get a deadline. */
static void late(int which) {
    static const char say[] = "AIE transport: no reply within 60 s\n";
    (void)which;
    (void)!write(2, say, sizeof say-1);
    _exit(1);
}
static void deadline(void) {
    signal(SIGALRM, late);
    alarm(60);
}

static int peer(void) {
    static uint8_t packet[SG_PACKET], body[1717201];
    deadline();
    const char *set = getenv("SG_PEER_FAULT");
    unsigned fault = set ? (unsigned)atoi(set) : 0;
    int head;
    char id[33] = {0};
    CHECK(fread(id, 1, 32, stdin) == 32 && strspn(id, "0123456789abcdef") == 32);
    CHECK(fread(packet, 1, SG_PACKET, stdin) == SG_PACKET && fgetc(stdin) == EOF);
    OK(sg_aie_model(NULL, packet, body+sizeof(body)-1-SG_TENSOR));
    if (fault == 1) id[31] = id[31] == '0' ? '1' : '0';
    printf("{\"target_build\":\"motorola/devonn_g_sys/devonn:14/U1TO34.1-157-%s/"
           "2804ae-5eee1:user/release-keys\",\"request_id\":\"%s\","
           "\"wait\":%d,\"dequeued\":%d,\"buffers_matched\":%s,\"released\":%s,\"total\":0}%n",
           fault == 2 ? "6" : "5", id, fault != 3, fault != 4, fault == 5 ? "false" : "true",
           fault == 6 ? "false" : "true", &head);
    /* The longest header that is read, then one byte more. */
    while (fault >= 11 && head < 256*1024-12+(int)fault) CHECK(putchar(' ') == ' ' && ++head);
    CHECK(putchar('\n') == '\n');
    size_t n = sizeof body-1-(fault == 7)+(fault == 8);
    CHECK(fwrite(body, 1, n, stdout) == n && !fflush(stdout));
    if (fault == 9) kill(getpid(), SIGKILL);
    return fault == 10 ? 3 : 0;
}

/* What the device is told to compute, byte for byte. Its model alone would
 * accept other weights that give the same answers after rounding. */
static void weights(void) {
    static const char *const known[] = {
        "cc864e09504f3a807f24a83eaee379b61ff29409f0ec7835b3baf761ad011201",
        "1cb9fabdc22d247aeabc5187bcc36a528111755708bcb3f89c6f207cc90285a9"
    };
    static uint8_t packet[SG_PACKET];
    for (unsigned cut = 0; cut < 2; ++cut) {
        memset(packet, 0, sizeof packet);
        sg_aie_weights(packet, cut);
        sg_sha h;
        sg_sha_start(&h);
        sg_sha_add(&h, packet+2*SG_PIXELS, SG_PACKET-2*SG_PIXELS);
        sg_digest d = sg_sha_end(&h);
        char hex[65];
        for (unsigned i = 0; i < 32; ++i) snprintf(hex+2*i, 3, "%02x", d.b[i]);
        CHECK(!strcmp(hex, known[cut]));
    }
}

static void model(const char *exe) {
    weights();
    sg_runtime *rt;
    OK(sg_open(&rt, SG_AIE_MODEL));
    sg_round r[] = {code(11), code(8), code(8)};
    sg_session a, b;
    sg_stats m;
    sg_start(&a, SG_LOW_FIRST);
    sg_start(&b, SG_LOW_FIRST);
    OK(sg_observe(scalar, &a, r, 3, NULL));
    OK(sg_observe(rt, &b, r, 3, &m));
    compare(scalar->trace, rt->trace, 616);
    CHECK(same(&a, &b) && m.frames == 463);
    read_all(rt, &b, 1);
    sg_step probe[SG_PROBE_TICKS];
    sg_answer result;
    OK(sg_probe(rt, &b, 0xaa, &result, probe, &m));
    CHECK(m.visits == 33 && result == SG_NO);
    faults(rt);
    /* A board of 90 rows just fits, and two ticks take one frame. The largest
     * has 128. */
    for (unsigned h = 89; h <= 128; h += h < 91 ? 1 : 37) {
        sg_program *p = &rt->program;
        sg_reset(p, 2);
        OK(sg_grid(p, 3, h));
        OK(sg_drive(p, 0, 3*(h-1))); /* and leaves at once */
        OK(sg_execute(rt, p, &(sg_plane){{0}}, rt->trace, 2, &m));
        CHECK(m.frames == (h > 90 ? 2 : 1) && m.visits == 1);
    }
    /* As many boards as there are sites for stand in several rows. What leaves
     * one never enters another, whichever way its switches turn it. */
    static const unsigned widths[] = {1, 2, 3, 6};
    static sg_step want[10]; /* the longest way, six by three, from tick 1 */
    uint64_t draw = 1;
    for (unsigned k = 0; k < 4; ++k) for (unsigned h = 1; h < 4; ++h) for (unsigned y = 0; y < h; ++y)
        for (unsigned x = 0; x < (y ? 1 : widths[k]); ++x) for (unsigned again = 0; again < 8; ++again) {
            sg_program *p = &rt->program;
            const unsigned size = widths[k]*h;
            /* First a pulse on every second pixel, which none of it may survive. */
            sg_reset(p, 1);
            while (p->sites < SG_SITES) OK(sg_grid(p, 1, 1));
            for (unsigned i = 0; i < SG_SITES; ++i) OK(sg_drive(p, 0, i));
            OK(sg_execute(rt, p, &(sg_plane){{0}}, rt->trace, 1, NULL));
            sg_reset(p, 10);
            while (p->sites+size <= SG_SITES) OK(sg_grid(p, widths[k], h));
            for (unsigned j = 0; j < p->grids; ++j) OK(sg_drive(p, j%2, size*j+widths[k]*y+x));
            sg_plane start = {{0}};
            for (unsigned i = 0; again && i < p->sites; ++i) {
                draw = draw*UINT64_C(6364136223846793005)+1;
                if (draw >> 63) put(&start, i);
            }
            OK(sg_execute(scalar, p, &start, want, 10, NULL));
            OK(sg_execute(rt, p, &start, rt->trace, 10, &m));
            CHECK(m.frames < 10); /* side by side, not site by site */
            compare(want, rt->trace, 10);
        }
    sg_close(rt);
    OK(sg_open(&rt, SG_AIE_DEVICE));
    sg_start(&b, SG_LOW_FIRST);
    CHECK(sg_observe(rt, &b, r, 3, NULL) == SG_UNAVAILABLE);
    OK(sg_attach_aie(rt, bad_tensor, NULL));
    CHECK(sg_observe(rt, &b, r, 3, NULL) == SG_MISMATCH && b.rounds == 0);
    sg_devonn client = {exe, 1};
    deadline();
    OK(sg_attach_aie(rt, sg_devonn_submit, &client));
    sg_program *p = sg_program_new(2);
    CHECK(p);
    OK(sg_grid(p, 1, 2));
    OK(sg_drive(p, 0, 0));
    sg_step tr[2];
    OK(sg_execute(rt, p, &(sg_plane){{0}}, tr, 2, &m));
    CHECK(!client.frames_left && m.frames == 1 && tr[1].bits.w[0] == 3 && !m.scheduled && !m.fired);
    CHECK(sg_execute(rt, p, &(sg_plane){{0}}, tr, 2, NULL) == SG_LIMIT);
    /* One confirmed frame leaves the rest of the budget. Any doubt about a
     * frame, however complete the reply looks, closes it. */
    client.frames_left = 3;
    OK(sg_execute(rt, p, &(sg_plane){{0}}, tr, 2, NULL));
    CHECK(client.frames_left == 2);
    CHECK(!setenv("SG_PEER_FAULT", "11", 1)); /* none: a header of the greatest length */
    client.frames_left = 3;
    OK(sg_execute(rt, p, &(sg_plane){{0}}, tr, 2, NULL));
    CHECK(client.frames_left == 2);
    for (unsigned fault = 1; fault <= 12; fault += fault == 10 ? 2 : 1) {
        char number[4];
        snprintf(number, sizeof number, "%u", fault);
        CHECK(!setenv("SG_PEER_FAULT", number, 1));
        client.frames_left = 3;
        CHECK(sg_execute(rt, p, &(sg_plane){{0}}, tr, 2, NULL) == SG_DEVICE_ERROR && !client.frames_left);
        CHECK(sg_execute(rt, p, &(sg_plane){{0}}, tr, 2, NULL) == SG_LIMIT);
    }
    CHECK(!unsetenv("SG_PEER_FAULT"));
    client = (sg_devonn){"/nonexistent", 3};
    CHECK(sg_execute(rt, p, &(sg_plane){{0}}, tr, 2, NULL) == SG_IO && !client.frames_left);
    alarm(0);
    sg_program_free(p);
    sg_close(rt);
    puts("AIE model: 463 frames, 616 complete steps, 256 corrected answers; bad transport rejected");
    puts("AIE transport: one-frame exchange; 11 faulty clients and a missing one close the budget");
}

static void faults(sg_runtime *rt) {
    sg_step trace[12];
    sg_plane blank = {{0}};
    CHECK(!sg_program_new(0) && !sg_program_new(SG_TICKS+1));
    sg_program *p = sg_program_new(4);
    CHECK(p && sg_grid(p, 1, SG_SITES+1) == SG_LIMIT);
    OK(sg_grid(p, 2, 2));
    CHECK(sg_drive(p, 0, 3) == SG_INVALID && sg_wire(p, 2, 1, 2, 0) == SG_INVALID);
    OK(sg_drive(p, 0, 0));
    CHECK(sg_wire(p, 0, 1, 4, 0) == SG_INVALID && sg_drive(p, 0, 0) == SG_COLLISION);
    OK(sg_drive(p, 1, 2));
    CHECK(sg_execute(rt, p, &blank, trace, 4, NULL) == SG_COLLISION);
    sg_reset(p, 4);
    OK(sg_grid(p, 1, 1));
    OK(sg_drive(p, 0, 0));
    OK(sg_drive(p, 1, 0));
    OK(sg_execute(rt, p, &blank, trace, 4, NULL));
    CHECK(trace[3].bits.w[0] == 0);
    OK(sg_record(p, 0));
    CHECK(sg_execute(rt, p, &blank, trace, 4, NULL) == SG_FROZEN);
    sg_reset(p, 1);
    OK(sg_grid(p, 1, 2));
    OK(sg_drive(p, 0, 0));
    CHECK(sg_execute(rt, p, &blank, trace, 1, NULL) == SG_PENDING);
    OK(sg_freeze(p, 0, 0, 2));
    CHECK(sg_execute(rt, p, &blank, trace, 1, NULL) == SG_FROZEN);
    CHECK(sg_execute(rt, p, &blank, trace, 0, NULL) == SG_INVALID);
    /* Move north across every 64- and 128-bit boundary, at all four widths. */
    for (unsigned w = 1; w <= 6; w += w == 3 ? 3 : 1) {
        for (unsigned k = 64; k < SG_SITES; k += 64) {
            sg_reset(p, 2);
            OK(sg_grid(p, 1, k-1));
            OK(sg_grid(p, w, 2));
            OK(sg_drive(p, 0, k-1));
            OK(sg_execute(rt, p, &blank, trace, 2, NULL));
            CHECK(has(&trace[1].active, k-1+w));
        }
    }
    /* A start that is in the trace itself, as when a run goes on from its end. */
    sg_reset(p, 2);
    OK(sg_grid(p, 1, 2));
    OK(sg_drive(p, 0, 0));
    for (unsigned k = 0; k < 2; ++k) {
        sg_step want[2];
        OK(sg_execute(rt, p, &blank, trace, 2, NULL));
        const sg_plane *in = k ? &trace[0].active : &trace[1].bits, start = *in;
        CHECK(start.w[0] == (k ? 1 : 3));
        OK(sg_execute(rt, p, &start, want, 2, NULL));
        OK(sg_execute(rt, p, in, trace, 2, NULL));
        CHECK(!memcmp(want, trace, sizeof want));
    }
    sg_program_free(p);
    sg_session s;
    sg_start(&s, SG_LOW_FIRST);
    sg_round bad = {{0, 8, 7, 7}};
    CHECK(sg_observe(rt, &s, &bad, 1, NULL) == SG_INVALID && !s.rounds);
    sg_round r[] = {code(11), code(8), code(8)};
    OK(sg_observe(rt, &s, r, 3, NULL));
    for (unsigned i = 0; i < SG_SITES; ++i) {
        sg_session corrupt = s;
        corrupt.field.w[i/64] ^= bit(i);
        CHECK(sg_validate(&corrupt) == SG_CORRUPT);
    }
    for (unsigned i = 0; i < 2; ++i)
        for (unsigned j = 0; j < 3; ++j) s.field.w[(SG_FINAL+5*i+j)/64] ^= bit(SG_FINAL+5*i+j);
    CHECK(sg_validate(&s) == SG_CORRUPT);
    printf("faults on %s: ports, bounds, collision, drain, repeated write, freeze, a start in the trace, "
           "invalid raw, field mutations\n", sg_backend_name(rt->backend));
}

#ifdef __aarch64__
/* Scalar and NEON agree on every program, so equal answers do not show that
 * both ran. Each reads tables that the other does not: spoil one's, and only
 * that one may go wrong. Only scalar needs the program of its runtime for a
 * batch of runs or of questions. */
static void two_paths(void) {
    sg_runtime *neon;
    OK(sg_open(&neon, SG_NEON));
    sg_program *p = sg_program_new(2), *spoiled = sg_program_new(2);
    CHECK(p && spoiled);
    OK(sg_grid(p, 1, 2));
    OK(sg_drive(p, 0, 0));
    for (unsigned n = 0; n < 2; ++n) {
        sg_runtime *rt = n ? neon : scalar;
        for (unsigned masks = 0; masks < 2; ++masks) {
            sg_step tr[2];
            *spoiled = *p;
            if (masks) memset(spoiled->north, 0, sizeof spoiled->north);
            else spoiled->neighbor[0][0] = SG_SITES;
            OK(sg_execute(rt, spoiled, &(sg_plane){{0}}, tr, 2, NULL));
            CHECK(has(&tr[1].active, 1) == (n != masks)); /* the pulse went north */
        }
        sg_error status;
        uint8_t y;
        rt->program.ticks = 0;
        OK(sg_execute_lanes(rt, p, &(sg_plane){{0}}, 1, NULL, 0, NULL, 0, NULL, &status));
        CHECK(!status && (rt->program.ticks == 0) == n);
        rt->program.ticks = 0;
        OK(sg_read(rt, 1, SG_LOW_FIRST, questions, &y, 1));
        CHECK((rt->program.ticks == 0) == n);
    }
    sg_program_free(p);
    sg_program_free(spoiled);
    sg_close(neon);
    puts("two paths: scalar and NEON each go wrong with their own tables only");
}
#endif

static pid_t start(const char *exe, const char *mode, const char *path, const char *arg,
                   const char *output) {
    char *const argv[] = {(char *)exe, (char *)mode, (char *)path, (char *)arg, NULL};
    posix_spawn_file_actions_t actions;
    CHECK(!posix_spawn_file_actions_init(&actions));
    CHECK(!posix_spawn_file_actions_addopen(&actions, 1, output, O_WRONLY|O_CREAT|O_TRUNC, 0600));
    pid_t pid;
    CHECK(!posix_spawn(&pid, exe, &actions, NULL, argv, environ));
    posix_spawn_file_actions_destroy(&actions);
    return pid;
}

static void finish(pid_t pid) {
    int status;
    CHECK(waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status));
}

static void storage(const char *exe) {
    char dir[1024], path[1040], out[1040], lock[1056];
    CHECK(snprintf(dir, sizeof dir, "%s.restart.XXXXXX", exe) < (int)sizeof dir);
    CHECK(mkdtemp(dir));
    snprintf(path, sizeof path, "%s/state", dir);
    snprintf(lock, sizeof lock, "%s.lock", path);
    snprintf(out, sizeof out, "%s/answers", dir);
    sg_session s, before;
    sg_round fixed[] = {code(11), code(8), code(8)};
    fixed[0].samples[1] ^= 2;
    OK(sg_update(host, path, SG_LOG_HEAD, SG_HIGH_FIRST, fixed, 2, &s, NULL));
    fixed_file(path, "a8d9b77c6824a15fb1690d60153493950342f0cb02e41960fd7a2b2aaa165288");
    OK(sg_update(host, path, SG_LOG_HEAD, SG_HIGH_FIRST, fixed+2, 1, &s, NULL));
    fixed_file(path, "c04ae89fc88801eeb5f054e66bf3841c5ea65eada31460ec9573d2118da58a42");
    CHECK(!unlink(path));
    /* Both orders of these concurrent writers leave exactly two reports. */
    pid_t a = start(exe, "observe", path, "111111000111", "/dev/null");
    pid_t b = start(exe, "observe", path, "000000000111", "/dev/null");
    finish(a); finish(b);
    OK(sg_load(path, &s));
    CHECK(s.rounds == 2 && s.status == SG_HOLD && s.candidates == 9);
    before = s;
    sg_round r = code(8);
    CHECK(sg_update(host, path, SG_LOG_HEAD, SG_HIGH_FIRST, &r, 1, &s, NULL) == SG_INVALID);
    OK(sg_load(path, &s));
    CHECK(same(&s, &before));
    finish(start(exe, "observe", path, "000000000111", "/dev/null"));
    finish(start(exe, "ask", path, "all", out));
    FILE *file = fopen(out, "r");
    CHECK(file);
    for (unsigned x = 0; x < 256; ++x) {
        unsigned index, y;
        CHECK(fscanf(file, "%u %u", &index, &y) == 2 && index == x && y == (x & 1));
    }
    CHECK(fgetc(file) == '\n' && fgetc(file) == EOF && !fclose(file));
    OK(sg_load(path, &s));
    CHECK(s.status == SG_READY && s.rounds == 3 && s.candidates == 1);
    CHECK(sg_update(host, path, SG_LOG_HEAD, SG_LOW_FIRST, &r, 1, &s, NULL) == SG_SEALED);
    int fd = open(path, O_RDWR);
    CHECK(fd >= 0 && pwrite(fd, "X", 1, 20) == 1);
    CHECK(sg_load(path, &s) == SG_CORRUPT);
    CHECK(sg_update(host, path, SG_LOG_HEAD, SG_LOW_FIRST, &r, 1, &s, NULL) == SG_CORRUPT);
    CHECK(ftruncate(fd, 13) == 0 && !close(fd) && sg_load(path, &s) == SG_CORRUPT);
    CHECK(!unlink(path) && !unlink(out) && !unlink(lock) && !rmdir(dir));
    puts("storage: concurrent writers, restart, 256 answers in new process, seal, corruption, truncation");
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    if (!strcmp(argv[1], "network")) return peer();
    bool gpu = !strcmp(argv[1], "--opencl");
    OK(sg_open(&scalar, SG_SCALAR));
    OK(sg_open(&host, gpu ? SG_OPENCL : HOST));
    for (unsigned i = 0; i < 256; ++i) questions[i] = i;
    faults(scalar);
    faults(host);
    readers(host);
    clean(host);
    freezes(host);
    miswire(host);
    raw(host);
    recovery(host);
    if (!gpu) {
#ifdef __aarch64__
        two_paths();
#endif
        storage(argv[1]);
        model(argv[0]);
    } else {
        uint64_t n, ns;
        OK(sg_cl_profile(host, &n, &ns));
        printf("%s: %" PRIu64 " dispatches, %" PRIu64 " kernel ns\n", sg_device_name(host), n, ns);
    }
    printf("%" PRIu64 " complete steps compared with scalar\n", compared);
    sg_close(scalar);
    sg_close(host);
    return 0;
}
