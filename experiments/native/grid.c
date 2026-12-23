/* For journal/native_grid.md: what a bare grid does. Its own few lines apply the rule; the runtime and a Python simulator check them.
 *
 *   grid set W H           the instruction set: one-to-one or not, cycle lengths, order of two pulses, what can be reached, finding
 *   grid divide W H        2^(W + H - 1) pulses into the south-west corner: back where it started, and the count at each exit
 *   grid pairs W H         two pulses inside at once, every state, pair of ports and delay, against one after the other
 *   grid witness W H N     the cases of pairs through the runtime, all of them or N drawn; GRID_BACKEND=scalar for scalar
 *   grid dump W H N        N drawn cases of pairs, in words, for grid.py
 *   grid group W H         added after the frozen run: how many pulse counts give each state, and the order of every state as a sum of pulses
 *
 * Sites are numbered from the south-west, east along each row. Exits are numbered north first, west to east, then east, south to north. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXSITES = 18, MAXEDGE = 24, REFUSED = 0, CLEAN = 1, MERGED = 2 };
static unsigned W, H, S, PORTS, port[MAXEDGE];
static uint64_t rng = 20261224u;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }

/* One pulse in at a site: the state after, the exit and the ticks. */
static inline uint32_t pulse(uint32_t st, unsigned site, unsigned *exit, unsigned *ticks) {
    unsigned x = site % W, y = site / W, t = 0;
    for (;;) {
        const unsigned s = y * W + x, b = st >> s & 1;
        st ^= 1u << s, t++;
        if (b) { if (x + 1 < W) x++; else { *exit = W + y; break; } }
        else { if (y + 1 < H) y++; else { *exit = x; break; } }
    }
    *ticks = t;
    return st;
}
static int shape(const char *w, const char *h) {
    W = (unsigned)atoi(w), H = (unsigned)atoi(h), S = W * H, PORTS = 0;
    if (!(W == 1 || W == 2 || W == 3 || W == 6) || !H || S > MAXSITES) return 1;
    for (unsigned s = 0; s < S; s++) if (s % W == 0 || s / W == 0) port[PORTS++] = s;
    return 0;
}
static unsigned twos(uint64_t n) { unsigned k = 0; while (n && !(n & 1)) n >>= 1, k++; return k; }
static uint64_t paths(unsigned x, unsigned y) { /* C(x + y, x) */
    uint64_t c = 1;
    for (unsigned i = 1; i <= x; i++) c = c * (y + i) / i;
    return c;
}

static int set(void) {
    const uint32_t states = 1u << S;
    uint8_t *seen = malloc(states);
    uint32_t *group = malloc(states * sizeof *group), *stack = malloc(states * sizeof *stack);
    unsigned e, t, e2, t2, e3, t3, e4, t4, k_formula = 0;
    if (!seen || !group || !stack) return 1;
    for (unsigned s = 0; s < S; s++) { const unsigned k = s % W + s / W + 1 - twos(paths(s % W, s / W)); if (k > k_formula) k_formula = k; }
    for (unsigned i = 0; i < PORTS; i++) {
        unsigned long long cycles[MAXSITES + 2] = {0}, odd = 0, images = 0;
        unsigned exits = 0, tmin = ~0u, tmax = 0, longest = 0;
        memset(seen, 0, states);
        for (uint32_t st = 0; st < states; st++) {
            const uint32_t to = pulse(st, port[i], &e, &t);
            images += !seen[to], seen[to] = 1, exits |= 1u << e;
            if (t < tmin) tmin = t;
            if (t > tmax) tmax = t;
        }
        const int one_to_one = images == states;
        memset(seen, 0, states);
        for (uint32_t st = 0; one_to_one && st < states; st++) {
            unsigned long long length = 0;
            if (seen[st]) continue;
            for (uint32_t at = st; !seen[at]; at = pulse(at, port[i], &e, &t)) seen[at] = 1, length++;
            if (length & (length - 1)) odd++; else { const unsigned k = twos(length); cycles[k]++; if (k > longest) longest = k; }
        }
        printf("set %ux%u port %u images %llu of %u one-to-one %s exits-used %u ticks %u-%u cycles-not-a-power-of-two %llu longest 2^%u", W, H, port[i], images, states,
               one_to_one ? "yes" : "no", (unsigned)__builtin_popcount(exits), tmin, tmax, odd, longest);
        if (!i) printf(" predicted 2^%u", k_formula);
        printf(" cycles");
        for (unsigned k = 0; k <= MAXSITES + 1; k++) if (cycles[k]) printf(" 2^%u:%llu", k, cycles[k]);
        printf("\n");
    }
    /* order: one pulse after another */
    unsigned long long pairs = 0, state_differs = 0, exits_differ = 0;
    for (unsigned i = 0; i < PORTS; i++)
        for (unsigned j = i + 1; j < PORTS; j++)
            for (uint32_t st = 0; st < states; st++) {
                const uint32_t a = pulse(pulse(st, port[i], &e, &t), port[j], &e2, &t2), b = pulse(pulse(st, port[j], &e3, &t3), port[i], &e4, &t4);
                pairs++, state_differs += a != b, exits_differ += !((e == e4 && e2 == e3) || (e == e3 && e2 == e4));
            }
    printf("order %ux%u ports %u cases %llu state-differs %llu exits-differ %llu\n", W, H, PORTS, pairs, state_differs, exits_differ);
    /* what can be reached: the sets of states that pulses move between */
    unsigned long long groups = 0, smallest = ~0ull, largest = 0;
    memset(group, 0xff, states * sizeof *group);
    for (uint32_t st = 0; st < states; st++) {
        unsigned long long size = 0;
        uint32_t top = 0;
        if (group[st] != ~0u) continue;
        group[st] = (uint32_t)groups, stack[top++] = st;
        while (top) {
            const uint32_t at = stack[--top];
            size++;
            for (unsigned i = 0; i < PORTS; i++) { const uint32_t to = pulse(at, port[i], &e, &t); if (group[to] == ~0u) group[to] = (uint32_t)groups, stack[top++] = to; }
        }
        groups++;
        if (size < smallest) smallest = size;
        if (size > largest) largest = size;
    }
    printf("reach %ux%u states %u sets %llu smallest %llu largest %llu\n", W, H, states, groups, smallest, largest);
    /* finding, in a column or a row */
    if (W == 1 || H == 1) {
        unsigned long long cases = 0, as_said = 0;
        for (unsigned i = 0; i < S; i++)
            for (uint32_t st = 0; st < states; st++) {
                unsigned stop = i;
                while (stop < S && (st >> stop & 1) != (W == 1)) stop++; /* a column stops at the first 1, a row at the first 0 */
                const unsigned last = stop < S ? stop : S - 1;
                const uint32_t flipped = st ^ (((1u << (last + 1)) - 1) & ~((1u << i) - 1));
                const unsigned leaves = W == 1 ? (stop < S ? W + stop : 0) : (stop < S ? stop : W);
                cases++, as_said += pulse(st, i, &e, &t) == flipped && e == leaves;
            }
        printf("find %ux%u cases %llu as-said %llu\n", W, H, cases, as_said);
    }
    free(seen), free(group), free(stack);
    return 0;
}

static int divide(void) {
    const uint32_t states = 1u << S;
    const uint64_t n = 1ull << (W + H - 1);
    const int every = (uint64_t)states * n <= 1ull << 28;
    const uint32_t starts = every ? states : 4096;
    uint64_t want[MAXEDGE] = {0}, got[MAXEDGE];
    unsigned long long back = 0, counts_right = 0;
    unsigned e, t;
    for (unsigned s = 0; s < S; s++) {
        const unsigned x = s % W, y = s / W;
        const uint64_t reached = (n * paths(x, y)) >> (x + y);
        if (y == H - 1) want[x] += reached / 2;
        if (x == W - 1) want[W + y] += reached / 2;
    }
    rng = 20261224u + 100 * W + H;
    for (uint32_t k = 0; k < starts; k++) {
        const uint32_t start = every ? k : (uint32_t)(draw() & (states - 1));
        uint32_t st = start;
        memset(got, 0, sizeof got);
        for (uint64_t i = 0; i < n; i++) st = pulse(st, 0, &e, &t), got[e]++;
        back += st == start, counts_right += !memcmp(got, want, sizeof got);
    }
    printf("divide %ux%u pulses %llu starts %u %s back %llu counts-as-said %llu exits", W, H, (unsigned long long)n, starts, every ? "every" : "drawn", back, counts_right);
    for (unsigned i = 0; i < W + H; i++) printf(" %llu", (unsigned long long)want[i]);
    printf("\n");
    return 0;
}

/* Two pulses: one into port p at tick 0, one into port q at tick d. All sites move together; two that arrive at one site become one; a pulse
 * put on a site one is arriving at is refused, as the runtime refuses it. */
typedef struct { int kind; uint32_t state; uint8_t exits[MAXEDGE]; } end;
static end both(uint32_t st, unsigned p, unsigned q, unsigned d) {
    end r = {CLEAN, 0, {0}};
    uint32_t pending = 0;
    for (unsigned t = 0; t <= d || pending; t++) {
        uint32_t here = pending, next = 0;
        const uint32_t in = (t == 0 ? 1u << p : 0) | (t == d ? 1u << q : 0);
        if (in & pending) { r.kind = REFUSED; return r; }
        here |= in;
        for (uint32_t u = here; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u), x = s % W, y = s / W;
            unsigned to = S;
            if (st >> s & 1) { if (x + 1 < W) to = s + 1; else r.exits[W + y]++; }
            else { if (y + 1 < H) to = s + W; else r.exits[x]++; }
            if (to < S) { if (next >> to & 1) r.kind = MERGED; next |= 1u << to; }
        }
        st ^= here, pending = next;
    }
    r.state = st;
    return r;
}
static end apart(uint32_t st, unsigned p, unsigned q) {
    end r = {CLEAN, 0, {0}};
    unsigned e, t;
    st = pulse(st, p, &e, &t), r.exits[e]++;
    r.state = pulse(st, q, &e, &t), r.exits[e]++;
    return r;
}
static unsigned left(const end *r) { unsigned n = 0; for (unsigned i = 0; i < W + H; i++) n += r->exits[i]; return n; }

static int pairs(void) {
    unsigned long long t[8] = {0};
    for (uint32_t st = 0; st < 1u << S; st++)
        for (unsigned i = 0; i < PORTS; i++)
            for (unsigned j = 0; j < PORTS; j++)
                for (unsigned d = 0; d <= W + H; d++) {
                    if (i == j && !d) continue;
                    const end a = both(st, port[i], port[j], d), b = apart(st, port[i], port[j]);
                    const int same_state = a.state == b.state, same_exits = !memcmp(a.exits, b.exits, sizeof a.exits);
                    t[0]++;
                    if (a.kind == REFUSED) t[1]++;
                    else if (a.kind == CLEAN) t[2]++, t[3] += same_state && same_exits;
                    else t[4]++, t[5] += same_state, t[6] += left(&a) == 1, t[7] += same_exits;
                }
    printf("pairs %ux%u cases %llu refused %llu apart %llu apart-as-one-after-another %llu together %llu together-same-state %llu together-one-exit %llu "
           "together-same-exits %llu\n", W, H, t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7]);
    return 0;
}

/* The same case through the runtime: 0 if it says what the tool says. */
static int by_runtime(sg_runtime *rt, uint32_t st, unsigned p, unsigned q, unsigned d, const end *a) {
    static sg_step trace[SG_TICKS];
    const unsigned ticks = d + W + H + 2;
    const sg_plane first = {{st}};
    sg_program *prog = sg_program_new(ticks);
    end r = {CLEAN, 0, {0}};
    sg_error rc = prog ? SG_OK : SG_LIMIT;
    if (!rc) rc = sg_grid(prog, W, H);
    if (!rc) rc = sg_drive(prog, 0, p);
    if (!rc) rc = sg_drive(prog, d, q);
    if (rc) { sg_program_free(prog); return 1; }
    rc = sg_execute(rt, prog, &first, trace, SG_TICKS, NULL);
    sg_program_free(prog);
    if (rc == SG_COLLISION) return a->kind != REFUSED;
    if (rc || a->kind == REFUSED) return 1;
    uint32_t before = st;
    for (unsigned t = 0; t < ticks; t++) {
        for (uint32_t u = (uint32_t)trace[t].active.w[0]; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u), x = s % W, y = s / W;
            if (before >> s & 1) { if (x + 1 == W) r.exits[W + y]++; } else if (y + 1 == H) r.exits[x]++;
        }
        before = (uint32_t)trace[t].bits.w[0];
    }
    return before != a->state || memcmp(r.exits, a->exits, sizeof r.exits);
}
static int witness(const char *count, int dump) {
    const unsigned long long n = strtoull(count, NULL, 10);
    const char *name = getenv("GRID_BACKEND");
    sg_runtime *rt = NULL;
    unsigned long long cases = 0, agree = 0, kinds[3] = {0};
#ifdef __aarch64__
    const sg_backend backend = name && !strcmp(name, "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
#endif
    if (!dump && sg_open(&rt, backend)) return 1;
    rng = 20261224u + 100 * W + H;
#define CASE(st, i, j, d) do { \
        const end a = both(st, port[i], port[j], d); \
        cases++, kinds[a.kind]++; \
        if (!dump) agree += !by_runtime(rt, st, port[i], port[j], d, &a); \
        else { \
            printf("case %u %u %x %u %u %u %s %x", W, H, (unsigned)(st), port[i], port[j], d, a.kind == REFUSED ? "refused" : a.kind == CLEAN ? "apart" : "together", (unsigned)a.state); \
            for (unsigned x_ = 0; x_ < W + H; x_++) printf(" %u", a.exits[x_]); \
            printf("\n"); \
        } \
    } while (0)
    if (!n) {
        for (uint32_t st = 0; st < 1u << S; st++)
            for (unsigned i = 0; i < PORTS; i++) for (unsigned j = 0; j < PORTS; j++) for (unsigned d = 0; d <= W + H; d++) if (i != j || d) CASE(st, i, j, d);
    } else
        for (unsigned long long k = 0; k < n; k++) {
            const uint32_t st = (uint32_t)(draw() & ((1u << S) - 1));
            const unsigned i = (unsigned)(draw() % PORTS), j = (unsigned)(draw() % PORTS), d = (unsigned)(draw() % (W + H + 1));
            if (i != j || d) CASE(st, i, j, d);
        }
#undef CASE
    if (!dump) printf("witness %ux%u %s %s cases %llu refused %llu apart %llu together %llu agree %llu\n", W, H, backend == SG_SCALAR ? "scalar" : "neon", n ? "drawn" : "every",
                      cases, kinds[REFUSED], kinds[CLEAN], kinds[MERGED], agree);
    sg_close(rt);
    return 0;
}

/* Added after the frozen run. Every state is some pulses into the ports from the all-zero state, and the order of the pulses does not
 * matter, so a state is a sum. Its order is how many times it must be added to itself to come back to zero. How many states have each
 * order says which sum of cyclic groups the grid is: a part of size 2^a is counted in "parts of at least 2^j" for every j up to a. */
static int group(void) {
    const uint32_t states = 1u << S;
    uint16_t (*word)[MAXEDGE] = calloc(states, sizeof *word);
    uint32_t *queue = malloc(states * sizeof *queue);
    uint8_t *seen = calloc(states, 1);
    unsigned long long of_order[MAXSITES + 2] = {0}, reached = 1, at_most = 1;
    unsigned e, t, head = 0, tail = 0;
    if (!word || !queue || !seen) return 1;
    seen[0] = 1, queue[tail++] = 0;
    while (head < tail) {
        const uint32_t at = queue[head++];
        for (unsigned i = 0; i < PORTS; i++) {
            const uint32_t to = pulse(at, port[i], &e, &t);
            if (seen[to]) continue;
            seen[to] = 1, reached++, queue[tail++] = to;
            memcpy(word[to], word[at], sizeof *word), word[to][i]++;
        }
    }
    for (uint32_t st = 0; st < states; st++) {
        uint32_t at = 0;
        unsigned long long order = 0;
        do {
            for (unsigned i = 0; i < PORTS; i++) for (unsigned k = 0; k < word[st][i]; k++) at = pulse(at, port[i], &e, &t);
            order++;
        } while (at);
        if (order & (order - 1)) return 1;
        of_order[twos(order)]++;
    }
    printf("group %ux%u states %u reached %llu parts-of-at-least", W, H, states, reached);
    for (unsigned j = 1; j <= MAXSITES + 1; j++) {
        unsigned long long now = at_most + of_order[j];
        unsigned parts = 0;
        if (!of_order[j]) break;
        while (now > at_most << parts) parts++;
        printf(" 2^%u:%u", j, parts);
        at_most = now;
    }
    printf("\n");
    free(word), free(queue), free(seen);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 4 || shape(argv[2], argv[3])) { fprintf(stderr, "usage: grid set|divide|pairs|group W H | grid witness|dump W H N\n"); return 2; }
    if (!strcmp(argv[1], "set") && argc == 4) return set();
    if (!strcmp(argv[1], "divide") && argc == 4) return divide();
    if (!strcmp(argv[1], "pairs") && argc == 4 && S <= 12) return pairs();
    if (!strcmp(argv[1], "witness") && argc == 5 && S <= 12) return witness(argv[4], 0);
    if (!strcmp(argv[1], "dump") && argc == 5 && S <= 12) return witness(argv[4], 1);
    if (!strcmp(argv[1], "group") && argc == 4 && S <= 12) return group();
    return 2;
}
