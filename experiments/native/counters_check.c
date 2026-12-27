/* For journal/native_counters.md. The small grids use the switch rule alone.
 * The full 6 by 64 uses sg_count. Feed the census to counters.py check. */
#include "sg.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
#error This checker needs assertions
#endif

enum { MAX = 20 };

static unsigned pulse(unsigned w, unsigned h, unsigned s, unsigned x) {
    unsigned y = 0;
    while (x < w && y < h) {
        unsigned mask = 1u << (x + y*w);
        if (s & mask) x++; else y++;
        s ^= mask;
    }
    return s;
}

/* Add a column of ones by sending each pair of ones both north and east. */
static unsigned add_column(unsigned w, unsigned h, unsigned s, unsigned column) {
    unsigned north[MAX] = {0}, result = 0;
    for (unsigned y = 0; y < h; ++y) {
        unsigned east = 0;
        for (unsigned x = 0; x < w; ++x) {
            unsigned i = x + w*y;
            unsigned n = ((s >> i) & 1) + (x == column) + east + north[x];
            result |= (n & 1) << i;
            north[x] = east = n/2;
        }
    }
    return result;
}

static void census(unsigned w, unsigned h) {
    unsigned states = 1u << (w*h);
    unsigned *queue = malloc(states * sizeof *queue), *twice = malloc(states * sizeof *twice);
    assert(queue && twice);
    for (unsigned i = 0; i < states; ++i) twice[i] = states;
    unsigned tail = 1;
    queue[0] = twice[0] = 0;
    /* Breadth first, carrying the doubled word along each edge. All paths to
     * the same state must give the same double. Only south ports are used. */
    for (unsigned head = 0; head < tail; ++head) {
        unsigned s = queue[head];
        for (unsigned x = 0; x < w; ++x) {
            unsigned t = pulse(w, h, s, x);
            assert(t == add_column(w, h, s, x));
            unsigned d = pulse(w, h, pulse(w, h, twice[s], x), x);
            if (twice[t] == states) {
                queue[tail++] = t;
                twice[t] = d;
            }
            assert(twice[t] == d);
        }
    }
    assert(tail == states);
    unsigned of_order[MAX+1] = {0}, at_least[MAX+2] = {0};
    for (unsigned s = 0; s < states; ++s) {
        unsigned t = 0;
        for (unsigned a = s; a; a = twice[a]) { ++t; assert(t <= w*h); }
        ++of_order[t];
    }
    /* For the number K(t) killed by t doublings, K(t)/K(t-1) is two
     * raised to the number of counters with at least t bits. */
    assert(of_order[0] == 1);
    unsigned prev = 1;
    for (unsigned t = 1; t <= w*h; ++t) {
        unsigned now = prev + of_order[t];
        while (prev < now) { prev *= 2; ++at_least[t]; }
        assert(prev == now);
    }
    printf("%u %u %u", w, h, tail);
    for (unsigned t = w*h; t > 0; --t) {
        assert(at_least[t] >= at_least[t+1]);
        for (unsigned i = at_least[t+1]; i < at_least[t]; ++i) printf(" %u", t);
    }
    puts("");
    free(twice);
    free(queue);
}

static uint64_t seed = UINT64_C(0x123456789abcdef);
static uint64_t draw(void) {
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return seed;
}

static void read6(const sg_plane *state, uint64_t out[6]) {
    uint64_t weight[6] = {UINT64_MAX, 1}; /* (X-1)(2-X)^y, modulo X^6 and 2^64 */
    memset(out, 0, 6 * sizeof *out);
    for (unsigned y = 0; y < 64; ++y) {
        for (unsigned x = 0; x < 6; ++x) {
            unsigned i = 6*y+x;
            if ((state->w[i/64] >> (i%64)) & 1)
                for (unsigned j = x; j < 6; ++j) out[j] += weight[j-x];
        }
        for (int j = 5; j >= 0; --j) weight[j] = 2*weight[j] - (j ? weight[j-1] : 0);
    }
}

static void add6(sg_program *p, sg_plane *st, const uint64_t in[6]) {
    uint64_t counts[SG_SITES] = {0};
    /* One port per call keeps the visits at every site within 64 bits. */
    for (unsigned i = 0; i < 6; ++i) {
        counts[i] = in[i];
        assert(sg_count(p, NULL, 0, st, counts, NULL, st) == SG_OK);
        counts[i] = 0;
    }
}

static void full_grid(void) {
    sg_program *p = sg_program_new(1);
    assert(p && sg_grid(p, 6, 64) == SG_OK);
    sg_plane st[64] = {0}, blank = {{0}};
    for (unsigned mask = 0; mask < 64; ++mask) {
        uint64_t in[6];
        for (unsigned i = 0; i < 6; ++i) in[i] = (uint64_t)((mask >> i) & 1) << 63;
        add6(p, &st[mask], in);
        for (unsigned j = 0; j < mask; ++j) assert(memcmp(&st[mask], &st[j], sizeof blank));
        sg_plane back = st[mask];
        add6(p, &back, in);
        assert(!memcmp(&back, &blank, sizeof blank));
    }
    fprintf(stderr, "6x64: 64 distinct half-turn subsets; all 64 return to zero on repetition\n");
    for (unsigned k = 0; k < 10000; ++k) {
        sg_plane start, copy = blank;
        uint64_t state[6], in[6], answer[6];
        for (unsigned j = 0; j < 6; ++j) { start.w[j] = draw(); in[j] = draw(); }
        read6(&start, state);
        add6(p, &copy, state);
        assert(!memcmp(&copy, &start, sizeof start));
        add6(p, &start, in);
        read6(&start, answer);
        for (unsigned j = 0; j < 6; ++j) assert(answer[j] == state[j] + in[j]);
    }
    fprintf(stderr, "6x64: 10000 fields written back exactly; 10000 six-word additions agree\n");
    sg_program_free(p);
}

int main(void) {
    for (unsigned w = 1; w <= MAX; ++w)
        for (unsigned h = 1; w*h <= MAX; ++h) census(w, h);
    full_grid();
}
