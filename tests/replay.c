#include "check.h"
#include "xz.h"

static sg_runtime *rt;
typedef struct { uint64_t hash, visits, copies; } proof;

/* Original CPU preflight: ordered pairs of 64-bit limbs for all three
 * planes, plus separate site and copy counts. */
static void run(sg_program *p, sg_plane *state, proof *audit) {
    sg_stats m;
    OK(sg_execute(rt, p, state, rt->trace, SG_TICKS, &m));
    *state = rt->trace[p->ticks-1].bits;
    if (!audit) return;
    audit->visits += m.visits;
    audit->copies += m.fired;
    for (unsigned t = 0; t < p->ticks; ++t) {
        const sg_step *s = rt->trace+t;
        const sg_plane *fields[] = {&s->active, &s->bits, &s->pending};
        for (unsigned j = 0; j < 3; ++j)
            for (unsigned k = 0; k < 2; ++k)
                audit->hash = (audit->hash ^ fields[j]->w[k])*UINT64_C(1099511628211);
    }
}

static proof session(unsigned order, unsigned policy, unsigned layout, unsigned pin,
                     const char *expected, sg_program *reader) {
    proof audit = {0};
    sg_plane field = {{0}};
    unsigned position = 0;
    for (unsigned h = 0; h < 4; ++h) {
        uint8_t word = sg_lesson_word(order, h);
        if (policy != 2) {
            OK(sg_compile_lesson(&rt->program, sg_place(word, layout), word & (1u << pin) ? 7 : 0));
            run(&rt->program, &field, policy == 3 ? NULL : &audit);
        }
        unsigned sweeps = policy == 1 || policy == 3 ? (h == 3 ? 4 : 0) : 1;
        for (unsigned j = 0; j < sweeps; ++j) {
            for (unsigned x = 0; x < 256; ++x) {
                unsigned answer = 0;
                for (unsigned inv = 0; inv < 2; ++inv) {
                    sg_plane a = {{0}};
                    uint8_t mask = sg_place(x ^ (inv*255), layout);
                    for (unsigned k = 0; k < 8; ++k) if (mask & (1u << k)) put(&a, 5*k+1);
                    reader->drive[0] = reader->drive[1] = a;
                    run(reader, &field, &audit);
                    answer = 2*answer+has(&rt->trace[10].active, 67);
                }
                CHECK(expected[position++] == (char)('0'+answer));
            }
        }
    }
    CHECK(position == 1024);
    return audit;
}

static void cpu(const char *path, unsigned order) {
    FILE *in = fopen(path, "r");
    sg_program *reader = sg_program_new(11);
    CHECK(reader && in);
    OK(sg_compile_reader(reader));
    for (unsigned policy = 0; policy < 4; ++policy) {
        char answers[8][1025];
        for (unsigned j = 0; j < 8; ++j) {
            unsigned a, b;
            CHECK(fscanf(in, " answers %u %u %1024s", &a, &b, answers[j]) == 3);
            CHECK(a == policy && b == j && strlen(answers[j]) == 1024);
        }
        for (unsigned rev = 0; rev < 2; ++rev) {
            proof measured[8];
            for (unsigned m = 0; m < 2; ++m) for (unsigned j = 0; j < 8; ++j) {
                if (!m) measured[j] = session(order, policy, !rev, j, answers[j], reader);
                unsigned a, b, c, d;
                proof old;
                CHECK(fscanf(in, " trace %u %u %u %u %" SCNx64 " %" SCNu64 " %" SCNu64,
                             &a, &b, &c, &d, &old.hash, &old.visits, &old.copies) == 7);
                CHECK(a == policy && b == rev && c == m && d == j);
                CHECK(old.hash == measured[j].hash && old.visits == measured[j].visits &&
                      old.copies == measured[j].copies);
            }
        }
    }
    CHECK(!fclose(in));
    sg_program_free(reader);
    printf("%s: 128 trace checksums and counts, 65536 answers matched\n", path);
}

/* A decoded capture and the part not read yet. */
static uint8_t file[1 << 17], text[8 << 20];
static const uint8_t *at, *stop;

static size_t slurp(const char *name) {
    char path[256];
    CHECK(snprintf(path, sizeof path, "research/ca_routing/%s.xz", name) < 256);
    FILE *f = fopen(path, "rb");
    CHECK(f);
    size_t n = fread(file, 1, sizeof file, f);
    CHECK(n < sizeof file && !ferror(f) && !fclose(f));
    return n;
}

static void archive(const char *name) {
    size_t n = xz_decode(file, slurp(name), text, sizeof text);
    CHECK(n != SIZE_MAX);
    at = text;
    stop = text+n;
}

static const uint8_t *take(size_t n) {
    CHECK((size_t)(stop-at) >= n);
    at += n;
    return at-n;
}

static const char *line(void) {
    const uint8_t *end = memchr(at, '\n', (size_t)(stop-at));
    CHECK(end);
    text[end-text] = 0;
    return (const char *)take((size_t)(end-at)+1);
}

/* Any flipped bit anywhere in a capture must be refused. */
static void damage(const char *name) {
    size_t n = slurp(name);
    CHECK(xz_decode(file, n, text, sizeof text) != SIZE_MAX);
    for (size_t i = 0; i < 8*n; ++i) {
        file[i/8] ^= (uint8_t)(1u << (i%8));
        CHECK(xz_decode(file, n, text, sizeof text) == SIZE_MAX);
        file[i/8] ^= (uint8_t)(1u << (i%8));
    }
    for (size_t i = 0; i < n; ++i) CHECK(xz_decode(file, i, text, sizeof text) == SIZE_MAX);
    /* A consistent checksum does not excuse an index that misstates a size. */
    uint8_t *foot = file+n-12, *index = foot-4*(xz_le(foot+4, 4)+1);
    for (uint8_t *p = index+2; p < index+4; ++p) {
        *p ^= 1;
        uint64_t sum = xz_crc(index, (size_t)(foot-index)-4, 0xedb88320);
        for (unsigned i = 0; i < 4; ++i) foot[(int)i-4] = (uint8_t)(sum >> (8*i));
        CHECK(xz_decode(file, n, text, sizeof text) == SIZE_MAX);
        *p ^= 1;
    }
    printf("%s: %zu flipped bits and %zu truncations refused\n", name, 8*n, n);
}

static void paired(void) {
    static const char *names[] = {"pair-00","pair-01","pair-02","pair-03","pair-04","disable-east","repeat"};
    enum { BODY = 1717200 };
    static uint8_t packet[SG_PACKET], out[SG_TENSOR], previous[SG_TENSOR];
    for (unsigned j = 0; j < 7; ++j) {
        char name[80];
        snprintf(name, sizeof name, "paired/%s", names[j]);
        archive(name);
        line();
        const char *header = line();
        CHECK(strstr(header, "\"released\":true") &&
              strstr(header, "\"wait\":1,\"dequeued\":1,\"buffers_matched\":true"));
        const uint8_t *body = take(BODY);
        CHECK(at == stop);
        for (unsigned i = 0; i < SG_PIXELS; ++i) {
            unsigned k = (i/120)*1920+(i%120)*4;
            CHECK(body[k+480] == 160 && body[k+1] == 128 && body[k+481] == 128);
            packet[i] = body[k]-128;
            packet[i+SG_PIXELS] = 32;
            if (j && j < 5) {
                unsigned next = (previous[16*i+4] & 1)*16;
                if (i%120) next |= previous[16*(i-1)+2]*4;
                if (i+120 < SG_PIXELS) next |= previous[16*(i+120)+3]*8;
                CHECK(packet[i] == next);
            }
        }
        sg_aie_weights(packet, j == 5);
        OK(sg_aie_model(NULL, packet, out));
        memcpy(previous, body+BODY-SG_TENSOR, SG_TENSOR);
        CHECK(!memcmp(previous, out, sizeof out));
    }
    printf("paired Moto AIE: seven loop-66 tensors, %u bytes matched; four frame boundaries\n",
           7*SG_TENSOR);
}

/* Rebuild all three archived GPU dispatches. These programs are kept
 * independent of the production eight-pin compiler. */
static void edge(sg_program *p, unsigned t, unsigned src, unsigned later, unsigned dst) {
    OK(sg_wire(p, t, src, later, dst));
}

static void predict(sg_program *p, unsigned start, bool linked) {
    static const unsigned pulses[][2] = {{3,0},{5,0},{7,1},{8,6},{15,5},{4,2},{11,3},{7,4}};
    for (unsigned i = 0; i < 8; ++i) {
        unsigned t = start+pulses[i][0], dest = 6+pulses[i][1];
        if (linked) edge(p, start-5, 5, t, dest);
        else OK(sg_drive(p, t, dest));
    }
}

static void controller(sg_program *p, unsigned mode, unsigned prefix) {
    sg_reset(p, 306);
    OK(sg_grid(p, 1, 2));
    OK(sg_grid(p, 2, 1));
    OK(sg_grid(p, 2, 1));
    OK(sg_grid(p, 6, 2));
    for (unsigned j = 0; j < 10; ++j) OK(sg_drive(p, 6*j, 12));
    OK(sg_drive(p, prefix & 128 ? 60 : 63, 6));
    OK(sg_drive(p, prefix & 64 ? 61 : 65, 6));
    OK(sg_drive(p, 67, 7)); OK(sg_drive(p, 68, 12)); OK(sg_drive(p, 75, 11));
    for (unsigned t = 65; t < 68; ++t) OK(sg_drive(p, t, 8));
    OK(sg_drive(p, 72, 10));
    predict(p, 78, false);
    edge(p, 87, 17, 88, 2);
    for (unsigned j = 0; j < 6; ++j) {
        unsigned input = j < 3 ? (prefix >> (4-2*j)) & 3 : j < 5 ? 3 : 0;
        unsigned t = 96+35*j;
        OK(sg_drive(p, t+2, 0)); OK(sg_drive(p, t+9, 0));
        OK(sg_drive(p, t+(input & 2 ? 3 : 6), 0));
        OK(sg_drive(p, t+(input & 1 ? 4 : 8), 0));
        OK(sg_drive(p, t, 2)); OK(sg_drive(p, t+1, 2)); OK(sg_drive(p, t+7, 2));
        OK(sg_drive(p, t+9, 4)); OK(sg_drive(p, t+10, 4));
        for (unsigned k = 5; k < 10; k += 2) edge(p, t+k, 1, t+k+1, 2);
        if (mode != 2) {
            edge(p, t+8, 3, t+11, 4);
            edge(p, t+8, 3, t+12, 4);
        }
        edge(p, t+10, 5, t+13, 4); edge(p, t+13, 5, t+14, 4);
        edge(p, t+12, 5, t+13, 2); edge(p, t+12, 5, t+14, 2);
        edge(p, t+14, 3, t+15, 2);
        edge(p, t+12, 5, t+13, 10); edge(p, t+12, 5, t+14, 10);
        edge(p, t+12, 5, t+16, 11);
        predict(p, t+17, true);
        if (mode != 1) edge(p, t+26, 17, t+27, 2);
    }
}

static void tree(sg_program *p) {
    for (unsigned j = 0; j < 3; ++j) OK(sg_grid(p, 2, 2));
}

static void reduce(sg_program *p, unsigned t, unsigned tap) {
    for (unsigned j = 0; j < 3; ++j) {
        unsigned src = j == 2 ? 23 : tap+10*j, dst = 20+4*j;
        unsigned start = t+(j == 2 ? 3 : 0);
        for (unsigned k = 0; k < 2; ++k) {
            edge(p, start, src, start+1+k, dst+2);
            edge(p, start, src+(j == 2 ? 4 : 5), start+2+k, dst+1);
        }
    }
}

static void disjunction(sg_program *p, unsigned mode, unsigned target, unsigned q) {
    unsigned n = mode <= 4 ? 3 : mode == 7 ? 17 : 5;
    sg_reset(p, 5*n+3);
    for (unsigned j = 0; j < 4; ++j) {
        OK(sg_grid(p, 1, 2)); OK(sg_grid(p, 1, 1)); OK(sg_grid(p, 2, 1));
        OK(sg_record(p, 5*j+2));
    }
    tree(p);
    for (unsigned h = 0; h < n; ++h) {
        unsigned t = 5*h, x = q;
        if (h+1 < n) {
            if (mode <= 4) x = (h ? 10 : 5) & ~target;
            else if (mode == 7) x = (q+7*h)%16;
            else x = 1u << (mode == 6 ? 3-h : h);
        }
        reduce(p, t+1, 1);
        for (unsigned i = 0; i < 4; ++i) {
            unsigned k = 5*i;
            if (x & (1u << i)) { OK(sg_drive(p, t, k)); OK(sg_drive(p, t+1, k)); }
            if (mode != 4 && h+1 < n && !(x & target)) {
                OK(sg_drive(p, t, k+3)); OK(sg_drive(p, t+4, k+3));
            }
            edge(p, t+1, k+1, t+2, k+3); edge(p, t+1, k+1, t+3, k+3);
            edge(p, t+3, k+4, t+4, k); edge(p, t+3, k+4, t+4, k+2);
        }
    }
}

static const unsigned basis[] = {9,12,3,6};
static unsigned parity(unsigned i, unsigned x) { return pop8(basis[i] & x) & 1; }

static void identify(sg_program *p, unsigned lane) {
    unsigned target = lane/256%4;
    sg_reset(p, 276);
    for (unsigned j = 0; j < 4; ++j) {
        OK(sg_grid(p, 1, 3)); OK(sg_grid(p, 2, 1)); OK(sg_record(p, 5*j));
    }
    tree(p);
    for (unsigned h = 0; h < 18; ++h) {
        unsigned t = h < 2 ? h*26 : 52+14*(h-2);
        unsigned x = !h ? lane/16%16 : h == 1 ? lane%16 : h-2;
        reduce(p, t+7, 2);
        for (unsigned i = 0; i < 4; ++i) {
            unsigned r = 5*i;
            for (unsigned k = 0; k < 4; ++k) if (basis[i] & x & (1u << k)) {
                OK(sg_drive(p, t+k, r+3)); OK(sg_drive(p, t+6+k, r+3));
            }
            OK(sg_drive(p, t+4, r+3)); OK(sg_drive(p, t+5, r+3));
            edge(p, t+5, r+4, t+6, r+1); edge(p, t+5, r+4, t+7, r+1);
            if (h >= 2) continue;
            for (unsigned y = 0; y < 2; ++y) {
                unsigned u = t+14+6*y;
                if (y == parity(target, x)) { OK(sg_drive(p, u, r+3)); OK(sg_drive(p, u+4, r+3)); }
                for (unsigned k = 0; k < 2; ++k) {
                    edge(p, t+5+y, r+4, u+k, r+1);
                    edge(p, u+1, r+2, u+2+k, r+3);
                }
                if (lane < 1024) edge(p, u+3, r+4, u+4, r);
            }
        }
    }
}

static void gpu(const char *name, bool is_parity) {
    archive(name);
    const char *head = line();
    CHECK(strstr(head, "PowerVR BXM-8-256") && strstr(head, "\"lanes\":2048") &&
          strstr(head, "\"command\":4592,\"status\":0"));
    unsigned ticks = 0, links = 0, determined = 0, wrong[2] = {0};
    for (unsigned lane = 0; lane < 2048; ++lane) {
        sg_program *p = &rt->program;
        unsigned mode = lane/256, row = lane%256;
        if (is_parity) identify(p, lane);
        else if (mode < 3) controller(p, mode, row);
        else disjunction(p, mode, row/16, row%16);
        OK(sg_execute(rt, p, &(sg_plane){{0}}, rt->trace, SG_TICKS, NULL));
        uint32_t words[960];
        memcpy(words, take(sizeof words), sizeof words);
        for (unsigned t = 0; t < p->ticks; ++t) {
            const sg_step *s = rt->trace+t;
            CHECK(words[3*t] == s->active.w[0] && words[3*t+1] == s->bits.w[0] &&
                  words[3*t+2] == s->pending.w[0]);
        }
        for (unsigned i = 3*p->ticks; i < 960; ++i) CHECK(words[i] == 0xa5a5a5a5);
        ticks += p->ticks;
        links += p->wires;
        if (is_parity) for (unsigned q = 0; q < 16; ++q) {
            unsigned a = row/16, b = row%16, target = mode%4;
            if (q == a || q == b) continue;
            unsigned mask = 0;
            for (unsigned i = 0; i < 4; ++i)
                if (parity(i,a) == parity(target,a) && parity(i,b) == parity(target,b))
                    mask |= 1u << parity(i,q);
            if (mask == 3) continue;
            determined += lane < 1024;
            wrong[lane/1024] += (words[3*(52+14*q+13)] >> 31) != parity(target,q);
        }
    }
    CHECK(at == stop);
    CHECK(ticks == (is_parity ? 565248 : 281088) && links == (is_parity ? 884736 : 334080));
    printf("%s: %u steps, %u scheduled, 7864320 bytes matched\n", name, ticks, links);
    if (is_parity) {
        CHECK(determined == 9024 && !wrong[0] && wrong[1] == 2712);
        printf("determined unseen parity: %u intact correct, %u cut errors\n", determined, wrong[1]);
    }
}

int main(void) {
    OK(sg_open(&rt, HOST));
    cpu("research/ca_work/moto/stdout.txt", SG_LOW_FIRST);
    cpu("research/ca_work/crossover/stdout.txt", SG_HIGH_FIRST);
    damage("paired/after");
    paired();
    gpu("physical/gpu", false);
    gpu("physical/gpu-confirm", false);
    gpu("physical/parity/gpu", true);
    sg_close(rt);
    return 0;
}
