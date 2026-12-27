/* Experiments for journal/native_possibility_synth.md. No new runtime operations.
 * Build with assertions enabled and run with "scalar" or "neon". */
#define _POSIX_C_SOURCE 200809L
#include "sg.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef NDEBUG
#error The checks need assertions
#endif

static sg_runtime *rt;
static sg_program *program;
static sg_step trace[SG_TICKS];

static void grid(unsigned w, unsigned h, unsigned ticks) {
    assert(sg_program_reset(program, ticks) == SG_OK);
    assert(sg_grid(program, w, h) == SG_OK);
}

static void drive(unsigned tick, unsigned site) {
    assert(sg_drive(program, tick, site) == SG_OK);
}

static sg_plane run(sg_plane start, unsigned ticks) {
    assert(sg_execute(rt, program, &start, trace, ticks, NULL) == SG_OK);
    return trace[ticks-1].bits;
}

static unsigned get(sg_plane p, unsigned s) {
    return (p.w[s/64] >> (s%64)) & 1;
}

static void set(sg_plane *p, unsigned s) {
    p->w[s/64] |= UINT64_C(1) << (s%64);
}

static void same(sg_plane actual, sg_plane expected) {
    assert(!memcmp(actual.w, expected.w, sizeof actual.w));
}

static uint64_t seed = UINT64_C(0x9136ac58ef0247bd);
static uint64_t draw(void) {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return seed;
}

/* 1. Unknown binary inputs. The decoder sees only the two settled fields. */
typedef struct {
    uint8_t input[SG_SITES], lost[SG_SITES], visits[SG_SITES];
    uint8_t east[SG_SITES], north[SG_SITES];
} counts;

static counts decode(unsigned w, unsigned h, sg_plane start, sg_plane end) {
    counts c = {0};
    for (unsigned s = 0; s < w*h; ++s) {
        unsigned x = s%w, y = s/w, a = 0;
        if (x) a += c.east[s-1];
        if (y) a += c.north[s-w];
        unsigned b = get(start, s), parity = b ^ get(end, s) ^ (a & 1);
        if (!x || !y) c.input[s] = parity;
        else c.lost[s] = parity;
        assert(!c.lost[s] || a == 2);
        c.visits[s] = a + c.input[s] - c.lost[s];
        c.east[s] = (c.visits[s] + b)/2;
        c.north[s] = c.visits[s] - c.east[s];
    }
    return c;
}

/* Judge only: count actual departures, including duplicates before the OR.
 * The drive mask is supplied by the experiment, never by decode(). */
static int check_log(unsigned w, unsigned h, sg_plane start, sg_plane inputs, unsigned ticks) {
    sg_error e = sg_execute(rt, program, &start, trace, ticks, NULL);
    if (e == SG_COLLISION) return -1;
    assert(e == SG_OK);
    counts actual = {0};
    for (unsigned s = 0; s < w*h; ++s) actual.input[s] = get(inputs, s);
    sg_plane bits = start;
    int losses = 0;
    for (unsigned t = 0; t < ticks; ++t) {
        sg_plane arriving = {{0}};
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            for (uint64_t u = trace[t].active.w[k]; u; u &= u-1) {
                unsigned s = 64*k + __builtin_ctzll(u);
                ++actual.visits[s];
                unsigned dest;
                if (get(bits, s)) {
                    ++actual.east[s];
                    if (s%w == w-1) continue;
                    dest = s+1;
                } else {
                    ++actual.north[s];
                    dest = s+w;
                    if (dest >= w*h) continue;
                }
                if (get(arriving, dest)) {
                    ++actual.lost[dest];
                    ++losses;
                }
                set(&arriving, dest);
            }
        }
        bits = trace[t].bits;
    }
    counts recovered = decode(w, h, start, bits);
    assert(!memcmp(&actual, &recovered, sizeof actual));
    return losses;
}

static void census(unsigned w, unsigned h) {
    unsigned ticks = w+h+1, states = 1u << (w*h), schedules = 1u << (2*(w+h-1));
    unsigned accepted = 0, refused = 0, losses = 0, most = 0;
    assert(w*h <= 9);
    for (unsigned st = 0; st < states; ++st) {
        bool seen[512] = {false};
        unsigned classes[512] = {0};
        for (unsigned i = 0; i < schedules; ++i) {
            grid(w, h, ticks);
            sg_plane inputs = {{0}};
            unsigned code = i;
            for (unsigned s = 0; s < w*h; ++s) if (s < w || !(s%w)) {
                if (code%4) {
                    drive(code%4-1, s);
                    set(&inputs, s);
                }
                code /= 4;
            }
            int n = check_log(w, h, (sg_plane){{st}}, inputs, ticks);
            if (n < 0) { ++refused; continue; }
            ++accepted;
            losses += n;
            unsigned end = (unsigned)trace[ticks-1].bits.w[0];
            if (!seen[end]) {
                seen[end] = true;
                unsigned k = ++classes[inputs.w[0]];
                if (k > most) most = k;
            }
        }
    }
    printf("log %ux%u accepted %u refused %u losses %u max ends per start and mask %u\n",
           w, h, accepted, refused, losses, most);
}

static void log_tests(void) {
    census(2, 2);
    census(2, 3);
    census(3, 3);
    unsigned losses = 0;
    for (unsigned i = 0; i < 4096; ++i) {
        grid(6, 64, 69);
        sg_plane start, inputs = {{0}};
        for (unsigned k = 0; k < SG_WORDS; ++k) start.w[k] = draw();
        for (unsigned s = 0; s < 384; ++s) if ((s < 6 || !(s%6)) && (draw() & 1)) {
            drive(0, s);
            set(&inputs, s);
        }
        int n = check_log(6, 64, start, inputs, 69);
        assert(n >= 0);
        losses += n;
    }
    printf("log 6x64 simultaneous masks 4096 losses %u\n", losses);
    grid(2, 2, 6);
    drive(0, 0);
    drive(3, 0);
    same(run((sg_plane){{0}}, 6), (sg_plane){{14}});
    grid(2, 2, 6);
    drive(0, 1);
    drive(0, 2);
    same(run((sg_plane){{0}}, 6), (sg_plane){{14}});
    puts("2x2 ambiguous inputs: corner twice and successors once both leave 14");
}

/* 2. A strip with a north-going reference and one east-going event per row. */
static sg_plane strip(unsigned n, unsigned ticks) {
    grid(2, n+1, ticks);
    sg_plane start = {{0}};
    for (unsigned y = 1; y <= n; ++y) set(&start, 2*y);
    return start;
}

static void timestamps(void) {
    unsigned bins = 0;
    for (int n = 1; n <= 191; ++n) {
        unsigned ticks = 2*n+1;
        for (int s = -1; s <= n; ++s) {
            sg_plane start = strip(n, ticks), expected = {{0}};
            for (int y = 1; y <= n; ++y) drive(n-1, 2*y);
            if (s < 0) set(&expected, 3);    /* absent */
            else {
                drive(s, 1);
                set(&expected, 1);
                if (s < n) {
                    set(&expected, 2*(n-s)+1);
                    ++bins;
                }
            }
            same(run(start, ticks), expected);
        }
    }
    printf("timestamp lengths 1..191 bins %u late 191 absent 191\n", bins);
}

static void channels(unsigned n, unsigned trials) {
    for (unsigned i = 0; i < trials; ++i) {
        sg_plane start = strip(n, n+2), expected = {{2}};
        drive(0, 1);
        unsigned code = i;
        for (unsigned y = 1; y <= n; ++y) {
            unsigned value = n == 8 ? code%3 : draw()%3;
            code /= 3;
            if (value == 0) set(&expected, 2*y);       /* missing */
            else drive(y-1 + (value == 2), 2*y);      /* on time or late */
            if (value != 2) set(&expected, 2*y+1);
        }
        same(run(start, n+2), expected);
    }
    printf("channels %u ternary strings %u\n", n, trials);
}

static void early(void) {
    for (unsigned advance = 0; advance <= 1; ++advance) {
        sg_plane start = strip(3, 5);
        drive(0, 1);
        drive(0, 2);
        drive(1-advance, 4);
        drive(2, 6);
        same(run(start, 5), (sg_plane){{advance ? 10 : 170}});
    }
    puts("advancing row 2 one tick changes both rows 2 and 3");
}

/* 3. Streaming scores. Only the two payload slots depend on the data.
 * All the tests below use ordinary packed words as the reference. */
typedef struct { unsigned a[2], b[2], stride; } slots;
static const slots DISTANCE = {{0, 1}, {1, 0}, 3};
static const slots MATCHES = {{0, 1}, {0, 1}, 3};
static const slots PRODUCT = {{0, 1}, {2, 1}, 4};

static void place(sg_plane *p, unsigned base, unsigned h, unsigned value) {
    set(p, base+2);
    for (unsigned y = 1; y < h; ++y)
        if ((value >> (y-1)) & 1) set(p, base+2*y+1);
}

static sg_plane field(unsigned h, unsigned value) {
    sg_plane p = {{0}};
    place(&p, 0, h, value);
    return p;
}

static sg_plane block(unsigned h, slots op, sg_plane a, sg_plane b, sg_plane start) {
    unsigned n = 1u << (h-2), stride = op.stride;
    unsigned ticks = stride*n+h-1;
    grid(2, h, ticks);
    for (unsigned i = 0; i < n; ++i) {
        unsigned t = stride*i;
        drive(t+op.a[get(a, i)], 1);
        drive(t+op.b[get(b, i)], 2);
        drive(t+stride-1, 1);
        drive(t+stride-1, 2);
    }
    return run(start, ticks);
}

static uint64_t low(unsigned n) {
    return n == 64 ? UINT64_MAX : (UINT64_C(1) << n)-1;
}

static void scores(void) {
    sg_plane zero = {{0}};
    for (unsigned d = 0; d <= 64; ++d) for (unsigned q = 0; q < 128; ++q) {
        sg_plane end = block(8, DISTANCE, (sg_plane){{low(d)}}, zero, field(8, q));
        same(end, field(8, (q+d)%128));
        if (q < 64) assert(get(end, 15) == (d >= 64-q));
    }
    puts("distance 65 scores x 128 initial values; 4160 one-bit thresholds");
    for (unsigned i = 0; i < 4096; ++i) {
        sg_plane a = {{draw()}}, b = {{draw()}}, start = field(8, i%128);
        unsigned d = __builtin_popcountll(a.w[0] ^ b.w[0]);
        unsigned dot = __builtin_popcountll(a.w[0] & b.w[0]);
        sg_plane end = block(8, DISTANCE, a, b, start);
        same(end, field(8, (i+d)%128));
        same(block(8, MATCHES, a, b, start), field(8, (i+64-d)%128));
        same(block(8, PRODUCT, a, b, start), field(8, (i+dot)%128));
        a.w[0] = ~a.w[0];
        sg_plane replay = block(8, DISTANCE, a, b, end);
        same(replay, field(8, (i+64)%128));
        grid(2, 8, 3);
        drive(0, 14);
        drive(1, 14);
        same(run(replay, 3), start);
    }
    puts("4096 word pairs: distance, matches, dot product and full restoration");
    for (unsigned h = 2; h <= 9; ++h) for (unsigned i = 0; i < 512; ++i) {
        sg_plane a = {{draw(), draw()}}, b = {{draw(), draw()}};
        unsigned n = 1u << (h-2), d = 0;
        for (unsigned j = 0; j < n; ++j) d += get(a, j) != get(b, j);
        same(block(h, DISTANCE, a, b, field(h, h%2 ? n : 0)), field(h, d));
    }
    puts("distance lengths 1,2,4,8,16,32,64,128: 512 pairs each");
    sg_plane full = {{UINT64_MAX}};
    sg_plane once = block(8, DISTANCE, full, zero, field(8, 0));
    same(block(8, DISTANCE, full, zero, once), field(8, 0));
    same(block(8, DISTANCE, zero, zero, field(8, 0)), field(8, 0));
    same(block(8, DISTANCE, (sg_plane){{1}}, zero, field(8, 0)), field(8, 1));
    puts("64 + 64 wraps to zero; delaying one payload by one tick changes 0 to 1");
}

/* Compile each truth table without operands. Bit a+2*b is the answer on
 * (a,b). For three true entries count failures and invert the readout. */
static slots predicate(unsigned table, bool *inverse) {
    for (unsigned flip = 0; flip <= 1; ++flip) {
        for (unsigned i = 0; i < 81; ++i) {
            slots op = {{i%3, i/3%3}, {i/9%3, i/27}, 4};
            unsigned code = 0;
            for (unsigned k = 0; k < 4; ++k)
                if (op.a[k%2] == op.b[k/2]) code |= 1u << k;
            if ((code ^ (flip ? 15u : 0u)) == table) {
                *inverse = flip != 0;
                return op;
            }
        }
    }
    abort();
}

static void predicates(void) {
    unsigned direct = 0, cases = 0;
    for (unsigned table = 0; table < 16; ++table) {
        bool inverse;
        slots op = predicate(table, &inverse);
        assert(inverse == (__builtin_popcount(table) == 3));
        if (!inverse) ++direct;
        sg_plane start = field(8, inverse ? 63 : 0);
        /* One word pair for each histogram, in runs of 00,10,01,11. */
        for (unsigned i = 0; i <= 64; ++i)
            for (unsigned j = i; j <= 64; ++j)
                for (unsigned k = j; k <= 64; ++k) {
                    sg_plane a = {{(low(j) ^ low(i)) | ~low(k)}}, b = {{~low(j)}};
                    unsigned count = (table & 1 ? i : 0) + (table & 2 ? j-i : 0)
                                   + (table & 4 ? k-j : 0) + (table & 8 ? 64-k : 0);
                    same(block(8, op, a, b, start), field(8, inverse ? 127-count : count));
                    ++cases;
                }
    }
    assert(direct == 12 && cases == 16*47905);
    printf("Boolean counts: %u direct, %u inverted, %u histograms each, %u cases\n",
           direct, 16-direct, cases/16, cases);
}

/* 4. One query, 17 precompiled circular shifts. Each query is an independent
 * lane. Every lane contains all 17 rectangles, sharing one A input. */
enum { SHIFTS = 17, TICKS = 200 };

static uint64_t rotate(uint64_t x, unsigned n) {
    n %= 64;
    return n ? (x << n) | (x >> (64-n)) : x;
}

static sg_plane compile(const uint64_t *templates, unsigned radius) {
    sg_plane start = {{0}};
    assert(sg_program_reset(program, TICKS) == SG_OK);
    for (unsigned j = 0; j < SHIFTS; ++j) {
        assert(sg_grid(program, 2, 8) == SG_OK);
        unsigned base = j*16;
        place(&start, base, 8, radius);
        for (unsigned i = 0; i < 64; ++i) {
            unsigned t = 3*i+(j != 0);
            drive(t+((templates[j] >> i) & 1), base+2);
            drive(t+2, base+1);
            drive(t+2, base+2);
            if (j) for (unsigned slot = 0; slot < 2; ++slot)
                assert(sg_wire(program, 3*i+slot, 1, t+slot, base+1) == SG_OK);
        }
    }
    return start;
}

static void execute_bank(sg_plane start, const uint64_t *query, unsigned lanes, sg_plane *final) {
    sg_plane initial[SG_LANES];
    sg_point input[128] = {0};
    sg_error status[SG_LANES];
    for (unsigned i = 0; i < 128; ++i) {
        input[i].tick = 3*(i/2)+i%2;
        input[i].site = 1;
    }
    for (unsigned l = 0; l < lanes; ++l) {
        initial[l] = start;
        for (unsigned i = 0; i < 64; ++i) {
            unsigned slot = 2*i + ((query[l] >> i) & 1);
            input[slot].lanes.w[l/64] |= UINT64_C(1) << (l%64);
        }
    }
    assert(sg_execute_lanes(rt, program, initial, lanes, input, 128, NULL, 0,
                            final, status) == SG_OK);
    for (unsigned l = 0; l < lanes; ++l) assert(status[l] == SG_OK);
}

static void queries(const uint64_t *templates, unsigned radius, sg_plane start,
                    const uint64_t *query, const int *wanted, unsigned lanes) {
    sg_plane final[SG_LANES];
    execute_bank(start, query, lanes, final);
    for (unsigned l = 0; l < lanes; ++l) {
        sg_plane expected = {{0}};
        unsigned best = 65, ties = 0;
        for (int j = 0; j < SHIFTS; ++j) {
            unsigned d = __builtin_popcountll(query[l] ^ templates[j]);
            place(&expected, 16*j, 8, radius+64-d);
            assert(get(final[l], 16*j+15) == (j == wanted[l]));
            if (d < best) { best = d; ties = 0; }
            if (d == best) ++ties;
        }
        same(final[l], expected);
        if (wanted[l] < 0) assert(best == radius+1 && ties >= 2);
        else assert(best <= radius && ties == 1);
    }
}

static void shifts(uint64_t pattern, uint64_t *templates) {
    for (int j = 0; j < SHIFTS; ++j) templates[j] = rotate(pattern, 64+j-8);
}

static const uint64_t pattern = UINT64_C(0xd6e8feb86659fd93);

static void align(void) {
    uint64_t templates[SHIFTS], query[SG_LANES];
    shifts(pattern, templates);
    int wanted[SG_LANES], left = 0, right = 0;
    unsigned nearest = 65;
    for (int j = 0; j < SHIFTS; ++j) {
        for (int k = 0; k < j; ++k) {
            unsigned d = __builtin_popcountll(templates[k] ^ templates[j]);
            if (d < nearest) { nearest = d; left = k; right = j; }
        }
    }
    assert(nearest > 0 && nearest%2 == 0);
    unsigned radius = (nearest-1)/2;
    sg_plane start = compile(templates, radius);
    unsigned used = 0, cases = 0;
    for (int j = 0; j < SHIFTS; ++j)
        for (unsigned n = 0; n <= radius; ++n)
            for (unsigned i = 0; i < (n ? 64u : 1u); ++i) {
                query[used] = templates[j] ^ rotate(low(n), i);
                wanted[used++] = j;
                ++cases;
                if (used == SG_LANES) {
                    queries(templates, radius, start, query, wanted, used);
                    used = 0;
                }
            }
    assert(radius == 13);
    uint64_t difference = templates[left] ^ templates[right];
    for (unsigned i = 0; i < nearest/2; ++i) difference &= difference-1;
    query[used] = templates[left] ^ difference;
    wanted[used++] = -1;
    queries(templates, radius, start, query, wanted, used);
    printf("17 shifts: min distance %u radius %u queries %u scores %u\n",
           nearest, radius, cases, cases*SHIFTS);
    printf("midpoint between shifts %+d and %+d: best distance %u no flags\n",
           left-8, right-8, nearest/2);
}

/* Use the actual switches as the answer on two user-supplied words. */
static unsigned read_score(sg_plane p, unsigned base) {
    unsigned value = 0;
    for (unsigned y = 1; y < 8; ++y) value |= get(p, base+2*y+1) << (y-1);
    return value;
}

static void compare(uint64_t query, uint64_t reference) {
    sg_plane a = {{query}}, b = {{reference}}, start = field(8, 0), end;
    unsigned distance = read_score(block(8, DISTANCE, a, b, start), 0);
    unsigned matches = read_score(block(8, MATCHES, a, b, start), 0);
    unsigned product = read_score(block(8, PRODUCT, a, b, start), 0);
    printf("distance %u matches %u binary dot product %u\n", distance, matches, product);
    printf("counts by truth table (bit a+2*b):");
    for (unsigned table = 0; table < 16; ++table) {
        bool inverse;
        slots op = predicate(table, &inverse);
        unsigned n = read_score(block(8, op, a, b, field(8, inverse ? 63 : 0)), 0);
        printf(" %x:%u", table, inverse ? 127-n : n);
    }
    puts("");
    uint64_t templates[SHIFTS];
    shifts(reference, templates);
    execute_bank(compile(templates, 0), &query, 1, &end);
    printf("distance by left rotation of reference:");
    for (int j = 0; j < SHIFTS; ++j) {
        unsigned d = 64-read_score(end, 16*j);
        if (j == 8) assert(d == distance);
        printf(" %+d:%u", j-8, d);
    }
    puts("");
}

/* Optional comparison, starting with packed queries and ending with the same
 * 17 threshold flags. Compile the fixed reference outside both timers. */
static uint64_t now(void) {
    struct timespec t;
    assert(clock_gettime(CLOCK_MONOTONIC, &t) == 0);
    return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static void bench(void) {
    enum { N = 128*SG_LANES, RADIUS = 13 };
    static uint64_t query[N];
    static unsigned masks[2][N];
    uint64_t templates[SHIFTS];
    shifts(pattern, templates);
    sg_plane start = compile(templates, RADIUS);
    printf("ns per query, %u queries per pair, direct and grid\n", N);
    for (unsigned round = 0; round <= 9; ++round) {
        for (unsigned i = 0; i < N; ++i) {
            uint64_t x = draw();
            query[i] = i%2 ? x : templates[i%SHIFTS] ^ rotate(low(i/2%14), x%64);
        }
        uint64_t elapsed[2];
        for (unsigned pass = 0; pass < 2; ++pass) {
            unsigned which = pass ^ (round%2);
            uint64_t begin = now();
            if (which == 0) {
                for (unsigned i = 0; i < N; ++i) {
                    unsigned mask = 0;
                    for (unsigned j = 0; j < SHIFTS; ++j) {
                        unsigned d = __builtin_popcountll(query[i] ^ templates[j]);
                        mask |= (unsigned)(d <= RADIUS) << j;
                    }
                    masks[0][i] = mask;
                }
            } else {
                for (unsigned i = 0; i < N; i += SG_LANES) {
                    sg_plane final[SG_LANES];
                    execute_bank(start, query+i, SG_LANES, final);
                    for (unsigned l = 0; l < SG_LANES; ++l) {
                        unsigned mask = 0;
                        for (unsigned j = 0; j < SHIFTS; ++j)
                            mask |= get(final[l], 16*j+15) << j;
                        masks[1][i+l] = mask;
                    }
                }
            }
            elapsed[which] = now()-begin;
        }
        assert(!memcmp(masks[0], masks[1], sizeof masks[0]));
        if (round) printf("%.2f %.2f\n", (double)elapsed[0]/N, (double)elapsed[1]/N);
    }
}

static bool word(const char *s, uint64_t *out) {
    if (!strncmp(s, "0x", 2) || !strncmp(s, "0X", 2)) s += 2;
    size_t n = strspn(s, "0123456789abcdefABCDEF");
    if (!n || n > 16 || s[n]) return false;
    *out = strtoull(s, NULL, 16);
    return true;
}

int main(int argc, char **argv) {
    uint64_t query = 0, reference = 0;
    bool timing = argc == 3 && !strcmp(argv[2], "bench");
    bool demo = argc == 5 && !strcmp(argv[2], "compare") &&
                word(argv[3], &query) && word(argv[4], &reference);
    if ((argc != 2 && !timing && !demo) || (strcmp(argv[1], "scalar") && strcmp(argv[1], "neon"))) {
        fprintf(stderr, "usage: possibility scalar|neon [bench | compare HEX_QUERY HEX_REFERENCE]\n");
        return 2;
    }
    sg_backend backend = !strcmp(argv[1], "scalar") ? SG_SCALAR : SG_NEON;
    assert(sg_open(&rt, backend) == SG_OK);
    program = sg_program_new(1);
    assert(program);
    if (demo) compare(query, reference);
    else if (timing) bench();
    else {
        log_tests();
        timestamps();
        channels(8, 6561);
        channels(191, 4096);
        early();
        scores();
        predicates();
        align();
        printf("%s: all checks passed\n", sg_backend_name(backend));
    }
    sg_program_free(program);
    sg_close(rt);
}
