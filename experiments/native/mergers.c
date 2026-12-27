/* Can the two settled switch fields and port totals locate mergers?
 * For journal/native_mergers.md. Run with "scalar" or, on ARM64, "neon".
 * recover() has no access to the event schedule or the tick simulation.
 * All the cases here have at most 69 inputs; byte counts suffice. */
#include "sg.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#ifdef NDEBUG
#error This experiment needs assertions
#endif

typedef struct { unsigned tick, site; } drive;
typedef struct { uint8_t lost[SG_SITES], visits[SG_SITES]; } counts;

/* Exact if each site loses at most one pulse. With repeated losses this
 * returns the loss counts reduced by carrying pairs north and east. */
static unsigned recover(unsigned w, unsigned h, const uint8_t *before, const uint8_t *after,
                        const uint8_t *inputs, counts *out) {
    unsigned north[6] = {0}, total = 0;
    assert(w <= 6);
    for (unsigned y = 0; y < h; ++y) {
        unsigned east = 0;
        for (unsigned x = 0; x < w; ++x) {
            unsigned s = x + w*y;
            unsigned arrivals = inputs[s] + north[x] + east;
            unsigned lost = (arrivals & 1) ^ before[s] ^ after[s];
            assert(arrivals >= lost);
            unsigned visits = arrivals - lost;
            out->lost[s] = (uint8_t)lost;
            out->visits[s] = (uint8_t)visits;
            total += lost;
            east = (visits + before[s])/2;
            north[x] = visits - east;
        }
    }
    return total;
}

/* Independent observation: move pulses one tick at a time, recording a
 * merger when a second pulse targets a site on the same tick. Drives are
 * sorted by tick. A drive over an arrival is refused, as in sg_execute. */
static bool run(unsigned w, unsigned h, const uint8_t *before, const drive *drives, unsigned nd,
                uint8_t *after, counts *observed) {
    unsigned n = w*h, k = 0;
    uint8_t a[SG_SITES], b[SG_SITES], *active = a, *next = b;
    memcpy(after, before, n);
    memset(active, 0, n);
    memset(observed->lost, 0, n);
    memset(observed->visits, 0, n);
    bool moving = false;
    for (unsigned t = 0; k < nd || moving; ++t) {
        while (k < nd && drives[k].tick == t) {
            unsigned s = drives[k++].site;
            if (active[s]) return false;
            active[s] = 1;
        }
        moving = false;
        memset(next, 0, n);
        for (unsigned s = 0; s < n; ++s) if (active[s]) {
            ++observed->visits[s];
            unsigned to = after[s] ? (s%w + 1 < w ? s+1 : n) : s+w;
            after[s] ^= 1;
            if (to < n) {
                if (next[to]) ++observed->lost[to];
                next[to] = 1;
                moving = true;
            }
        }
        uint8_t *swap = active;
        active = next;
        next = swap;
    }
    return true;
}

static unsigned compare(unsigned w, unsigned h, const uint8_t *before, const uint8_t *after,
                        const uint8_t *inputs, const counts *observed) {
    counts decoded;
    unsigned losses = recover(w, h, before, after, inputs, &decoded);
    assert(!memcmp(decoded.lost, observed->lost, w*h));
    assert(!memcmp(decoded.visits, observed->visits, w*h));
    return losses;
}

/* On 2x2 the tick masks use bit 1 for the south port and bit 2 for the
 * west port. The last two schedules have identical decoder inputs. */
static void examples(void) {
    static const struct {
        unsigned mask[4], end, actual, decoded;
    } cases[] = {
        {{6, 0, 0, 0}, 10, 1, 1}, {{2, 4, 0, 0}, 2, 0, 0}, {{4, 2, 0, 0}, 2, 0, 0},
        {{6, 6, 6, 0}, 2, 2, 0}, {{2, 6, 6, 4}, 2, 0, 0}
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        drive d[8];
        unsigned nd = 0;
        uint8_t before[4] = {0, 0, 1, 0}, after[4], inputs[4] = {0};
        counts observed, decoded;
        const unsigned *mask = cases[i].mask;
        for (unsigned t = 0; t < 4; ++t)
            for (unsigned s = 1; s <= 2; ++s) if ((mask[t] >> s) & 1) {
                d[nd++] = (drive){t, s};
                ++inputs[s];
            }
        assert(run(2, 2, before, d, nd, after, &observed));
        unsigned end = after[0] + 2*after[1] + 4*after[2] + 8*after[3];
        unsigned total = recover(2, 2, before, after, inputs, &decoded);
        assert(end == cases[i].end && observed.lost[3] == cases[i].actual);
        assert(total == cases[i].decoded && decoded.lost[3] == total);
        printf("2x2 start 4 masks %u %u %u %u end %u lost %u decoded %u\n",
               mask[0], mask[1], mask[2], mask[3], end, observed.lost[3], total);
    }
}

/* Recreate the full two-pulse range of grid.c pairs. */
static void pairs(void) {
    const unsigned widths[] = {1, 2, 3, 6};
    unsigned shapes = 0, refused = 0, clean = 0, merged = 0;
    uint8_t before[12], after[12];
    counts observed;
    for (unsigned j = 0; j < sizeof widths / sizeof widths[0]; ++j) {
        unsigned w = widths[j];
        for (unsigned h = 1; w*h <= 12; ++h) {
            unsigned ports[12], np = 0;
            for (unsigned s = 0; s < w*h; ++s) if (s < w || s%w == 0) ports[np++] = s;
            ++shapes;
            for (unsigned p = 0; p < np; ++p) for (unsigned q = 0; q < np; ++q) {
                uint8_t inputs[12] = {0};
                ++inputs[ports[p]];
                ++inputs[ports[q]];
                for (unsigned st = 0; st < (1u << (w*h)); ++st) {
                    for (unsigned s = 0; s < w*h; ++s) before[s] = (st >> s) & 1;
                    for (unsigned delay = (p == q); delay <= w+h; ++delay) {
                        drive d[] = {{0, ports[p]}, {delay, ports[q]}};
                        if (!run(w, h, before, d, 2, after, &observed)) { ++refused; continue; }
                        if (compare(w, h, before, after, inputs, &observed)) ++merged;
                        else ++clean;
                    }
                }
            }
        }
    }
    printf("pairs shapes %u cases %u refused %u clean %u merged %u\n",
           shapes, refused+clean+merged, refused, clean, merged);
    assert(shapes == 24 && refused == 130812 && clean == 18306620 && merged == 43388);
}

static uint64_t seed = UINT64_C(0x9e3779b97f4a7c15);
static uint8_t draw_bit(void) {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return (uint8_t)(seed >> 63);
}

static void full_grid(sg_backend backend) {
    enum { W = 6, H = 64, N = W*H, TICKS = 70, RUNS = 100000 };
    sg_runtime *rt = NULL;
    assert(sg_open(&rt, backend) == SG_OK);
    sg_program *p = sg_program_new(TICKS);
    assert(p && sg_grid(p, W, H) == SG_OK);
    drive d[W+H-1];
    uint8_t before[N], after[N], inputs[N] = {0};
    unsigned nd = 0, hist[W] = {0}, total = 0;
    for (unsigned s = 0; s < N; ++s) if (s < W || s%W == 0) {
        assert(sg_drive(p, 0, s) == SG_OK);
        d[nd++] = (drive){0, s};
        inputs[s] = 1;
    }
    assert(nd == W+H-1);
    for (unsigned i = 0; i < RUNS; ++i) {
        sg_plane initial = {{0}};
        sg_step trace[TICKS];
        counts observed;
        for (unsigned s = 0; s < N; ++s) {
            before[s] = draw_bit();
            initial.w[s/64] |= (uint64_t)before[s] << (s%64);
        }
        assert(run(W, H, before, d, nd, after, &observed));
        assert(sg_execute(rt, p, &initial, trace, TICKS, NULL) == SG_OK);
        uint8_t final[N];
        for (unsigned s = 0; s < N; ++s)
            final[s] = (trace[TICKS-1].bits.w[s/64] >> (s%64)) & 1;
        assert(!memcmp(final, after, N));
        unsigned losses = compare(W, H, before, final, inputs, &observed);
        /* Only the five pairs starting on the same diagonal can meet. */
        assert(losses < W);
        ++hist[losses];
        total += losses;
    }
    printf("6x64 %s runs %u ports %u clean %u merged %u multiple %u losses %u\n",
           sg_backend_name(backend), RUNS, nd, hist[0], RUNS-hist[0], RUNS-hist[0]-hist[1], total);
    printf("runs by number of mergers:");
    for (unsigned i = 0; i < W; ++i) printf(" %u:%u", i, hist[i]);
    puts("");
    assert(hist[0] == 15847 && hist[1] == 53265 && total == 117595);
    sg_program_free(p);
    sg_close(rt);
}

int main(int argc, char **argv) {
    if (argc != 2 || (strcmp(argv[1], "scalar") && strcmp(argv[1], "neon"))) {
        fprintf(stderr, "usage: mergers scalar|neon\n");
        return 2;
    }
    examples();
    pairs();
    full_grid(!strcmp(argv[1], "scalar") ? SG_SCALAR : SG_NEON);
}
