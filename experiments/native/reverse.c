/* For journal/native_reverse.md: running the machine backwards. Its own few lines apply the rule forwards and backwards; the runtime and a
 * Python simulator check them.
 *
 *   reverse inverse W H         the backward rule against the forward rule, every state and port
 *   reverse mirror W H          sixteen transformations: which turn a backward pulse into a forward one, and which carry forward to forward
 *   reverse undo W H            undo by more pulses into the same port, and by the shortest sequence into the other ports; which is cheaper
 *   reverse witness-mirror W H  through the runtime, every state and port: the forward pulse, its undo in the complemented grid and in the
 *                               transposed one; REVERSE_BACKEND=scalar for scalar
 *   reverse witness-undo W H N  through the runtime, every state and port (N = 0) or N drawn: a pulse and its undo in one program, both ways
 *   reverse dump W H N          N drawn cases of all five kinds of program, in words, for reverse.py
 *   reverse adder W all|N       the column adder adds and then takes it back in one program: every case, or N drawn and eight named
 *   reverse adder-limit         the widest such program the runtime builds
 *   reverse adder-gap W         every case, the undo started at every tick from 1 to W + 3
 *   reverse adder-dump W N      N drawn cases of the adder, in words, for reverse.py
 *   reverse rule                reads the tame wires that LOOP_WIRES=1 loop machine W H prints, and says which the rule says keep every port
 *                               one-to-one
 *
 * Sites are numbered from the south-west, east along each row. Exits are numbered north first, west to east, then east, south to north. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXSITES = 18, MAXEDGE = 24, MAXSEQ = 320, NONE = 0xffff, NORTH = 0, EAST = 1, SOUTH = 2, WEST = 3 };
static unsigned W, H, S, PORTS, port[MAXEDGE];
static uint64_t rng;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }

/* Forwards. One pulse in at a site: the state after, the exit and the ticks. */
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
/* Backwards. From the state after and the site the pulse went in at: the state before, the exit and the ticks. A site that holds 1 now
 * held 0 and sent the pulse north; one that holds 0 now held 1 and sent it east. */
static inline uint32_t unpulse(uint32_t st, unsigned site, unsigned *exit, unsigned *ticks) {
    unsigned x = site % W, y = site / W, t = 0;
    for (;;) {
        const unsigned s = y * W + x, b = st >> s & 1;
        st ^= 1u << s, t++;
        if (!b) { if (x + 1 < W) x++; else { *exit = W + y; break; } }
        else { if (y + 1 < H) y++; else { *exit = x; break; } }
    }
    *ticks = t;
    return st;
}
static int shape(const char *w, const char *h) {
    W = (unsigned)atoi(w), H = (unsigned)atoi(h), S = W * H, PORTS = 0;
    if (!(W == 1 || W == 2 || W == 3 || W == 6) || !H || S > MAXSITES) return 1;
    for (unsigned s = 0; s < S; s++) if (s % W == 0 || s / W == 0) port[PORTS++] = s;
    rng = 20261226u + 100 * W + H;
    return 0;
}
static sg_runtime *open_runtime(const char **name) {
    const char *asked = getenv("REVERSE_BACKEND");
    sg_runtime *rt = NULL;
#ifdef __aarch64__
    const sg_backend backend = asked && !strcmp(asked, "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
    (void)asked;
#endif
    *name = sg_backend_name(backend);
    return sg_open(&rt, backend) ? NULL : rt;
}
static void done(sg_program *sp) { if (sp) sg_program_free(sp); }

static int inverse(void) {
    unsigned long long cases = 0, back = 0, forth = 0;
    unsigned e, t, e2, t2;
    for (unsigned i = 0; i < PORTS; i++)
        for (uint32_t st = 0; st < 1u << S; st++) {
            const uint32_t after = pulse(st, port[i], &e, &t);
            cases++, back += unpulse(after, port[i], &e2, &t2) == st && e2 == e && t2 == t;
            const uint32_t before = unpulse(st, port[i], &e, &t);
            forth += pulse(before, port[i], &e2, &t2) == st && e2 == e && t2 == t;
        }
    printf("inverse %ux%u ports %u cases %llu forward-then-backward-is-the-start %llu backward-then-forward-is-the-start %llu\n", W, H, PORTS, cases, back, forth);
    return 0;
}

/* ---- the mirror ---- */
static const char *const MAP[8] = {"as-it-is", "west-to-east", "south-to-north", "both", "transposed", "west-to-east-then-transposed", "south-to-north-then-transposed",
                                   "both-then-transposed"};
static uint8_t TO[8][MAXSITES], BACK[8][MAXSITES];
static void maps(void) {
    for (unsigned m = 0; m < 8; m++)
        for (unsigned s = 0; s < S; s++) {
            const unsigned x = m & 1 ? W - 1 - s % W : s % W, y = m & 2 ? H - 1 - s / W : s / W, to = m & 4 ? x * H + y : y * W + x;
            TO[m][s] = (uint8_t)to, BACK[m][to] = (uint8_t)s;
        }
}
/* One forward pulse in the grid that map m makes, in at site from of that grid, each bit read through the map from st and complemented
 * if asked. 1 if the sites it visits are exactly the images of path. Where it leaves from, as a site of the first grid, and which way. */
static inline int walk(unsigned m, unsigned comp, uint32_t st, uint32_t path, unsigned from, unsigned *last, unsigned *dir) {
    const unsigned w = m & 4 ? H : W, h = m & 4 ? W : H;
    unsigned x = from % w, y = from / w, n = 0;
    for (;;) {
        const unsigned z = BACK[m][y * w + x];
        if (!(path >> z & 1)) return 0;
        n++, *last = z;
        if ((st >> z & 1) ^ comp) { if (x + 1 < w) x++; else { *dir = EAST; break; } }
        else { if (y + 1 < h) y++; else { *dir = NORTH; break; } }
    }
    return n == (unsigned)__builtin_popcount(path);
}
static int mirror(void) {
    unsigned e, t, last = 0, dir = 0;
    maps();
    for (unsigned m = 0; m < 8; m++)
        for (unsigned comp = 0; comp < 2; comp++) {
            const unsigned w = m & 4 ? H : W, turned[2] = {(m & 2 ? SOUTH : NORTH) ^ (m >> 2), (m & 1 ? WEST : EAST) ^ (m >> 2)};
            const int same_sites = w == W && !memcmp(TO[m], TO[0], S), same_transposed = w == H && !memcmp(TO[m], TO[4], S);
            unsigned long long cases = 0, back = 0, back_exit = 0, forth = 0, forth_exit = 0, at_a_port = 0;
            for (unsigned i = 0; i < PORTS; i++) {
                const unsigned from = TO[m][port[i]];
                const int is_port = from % w == 0 || from / w == 0;
                for (uint32_t st = 0; st < 1u << S; st++) {
                    const uint32_t after = pulse(st, port[i], &e, &t), path = st ^ after;
                    const unsigned left_from = e < W ? (H - 1) * W + e : (e - W) * W + W - 1, way = turned[e < W ? 0 : 1];
                    cases++, at_a_port += (unsigned)is_port;
                    if (walk(m, comp, after, path, from, &last, &dir)) back++, back_exit += last == left_from && dir == way;
                    if (walk(m, comp, st, path, from, &last, &dir)) forth++, forth_exit += last == left_from && dir == way;
                }
            }
            printf("mirror %ux%u map %s complemented %s cases %llu backward-is-forward %llu and-the-exit %llu forward-is-forward %llu and-the-exit %llu image-of-the-port-is-a-port %llu "
                   "same-map-as-complementing %s same-map-as-transposing %s same-map-as-nothing %s same-map-as-transposing-and-complementing %s\n", W, H, MAP[m], comp ? "yes" : "no",
                   cases, back, back_exit, forth, forth_exit, at_a_port, comp && same_sites ? "yes" : "no", !comp && same_transposed ? "yes" : "no",
                   !comp && same_sites ? "yes" : "no", comp && same_transposed ? "yes" : "no");
        }
    return 0;
}

/* ---- undo by the machine ---- */
static uint32_t *NEXT, *BEST, *PREV, *QUEUE;
static uint16_t *DIST;
static uint8_t *TOOK, *VIA;
static int tables(void) {
    const uint32_t states = 1u << S;
    unsigned e, t;
    NEXT = malloc(PORTS * states * sizeof *NEXT), TOOK = malloc(PORTS * states), DIST = malloc(states * sizeof *DIST), VIA = malloc(states);
    BEST = malloc(states * sizeof *BEST), PREV = malloc(states * sizeof *PREV), QUEUE = malloc(states * sizeof *QUEUE);
    if (!NEXT || !TOOK || !DIST || !VIA || !BEST || !PREV || !QUEUE) return 1;
    for (unsigned i = 0; i < PORTS; i++)
        for (uint32_t st = 0; st < states; st++) NEXT[i * states + st] = pulse(st, port[i], &e, &t), TOOK[i * states + st] = (uint8_t)t;
    return 0;
}
/* The shortest sequence of pulses into ports other than skip that takes from to target, and the least ticks among the shortest: every
 * state such pulses reach is visited, nearest first, until the target comes up. If it never does: how many were reached and which sites
 * held the same bit in all of them. */
typedef struct { int found; unsigned length; uint32_t ticks, reached, still; } hunt;
static hunt search(unsigned skip, uint32_t from, uint32_t target) {
    const uint32_t states = 1u << S;
    hunt r = {0, 0, 0, 0, 0};
    uint32_t head = 0, tail = 0, moved = 0;
    memset(DIST, 0xff, states * sizeof *DIST);
    DIST[from] = 0, BEST[from] = 0, QUEUE[tail++] = from;
    while (head < tail) {
        const uint32_t u = QUEUE[head++];
        if (u == target) { r.found = 1, r.length = DIST[u], r.ticks = BEST[u]; break; }
        moved |= u ^ from;
        for (unsigned j = 0; j < PORTS; j++) {
            if (j == skip) continue;
            const uint32_t v = NEXT[j * states + u], cost = BEST[u] + TOOK[j * states + u];
            if (DIST[v] == NONE) DIST[v] = (uint16_t)(DIST[u] + 1), QUEUE[tail++] = v;
            else if (DIST[v] != DIST[u] + 1 || cost >= BEST[v]) continue;
            BEST[v] = cost, VIA[v] = (uint8_t)j, PREV[v] = u;
        }
    }
    r.reached = tail, r.still = ~moved & (states - 1);
    return r;
}
static int undo(void) {
    const uint32_t states = 1u << S, tried = S <= 12 ? states : 16;
    uint32_t *len = malloc(states * sizeof *len), *round = malloc(states * sizeof *round);
    if (tables() || !len || !round) return 1;
    for (unsigned i = 0; i < PORTS; i++) {
        const uint32_t *next = NEXT + i * states;
        const uint8_t *took = TOOK + i * states;
        unsigned long long a_pulses = 0, a_ticks = 0, b_pulses = 0, b_ticks = 0, undone = 0, blocked = 0, pulses[3] = {0}, ticks[3] = {0};
        uint32_t a_least = ~0u, a_most = 0, at_least = ~0u, at_most = 0, b_least = ~0u, b_most = 0, bt_least = ~0u, bt_most = 0, r_least = ~0u, r_most = 0, still = states - 1;
        /* (a) the same port: the cycle each state is on, its length and its ticks */
        memset(len, 0, states * sizeof *len);
        for (uint32_t st = 0; st < states; st++) {
            uint32_t n = 0, sum = 0, at = st;
            if (len[st]) continue;
            do n++, sum += took[at], at = next[at]; while (at != st && n <= states);
            if (at != st) return 1;
            do len[at] = n, round[at] = sum, at = next[at]; while (at != st);
        }
        for (uint32_t st = 0; st < states; st++) {
            const uint32_t n = len[st] - 1, tk = round[st] - took[st];
            a_pulses += n, a_ticks += tk;
            if (n < a_least) a_least = n;
            if (n > a_most) a_most = n;
            if (tk < at_least) at_least = tk;
            if (tk > at_most) at_most = tk;
        }
        printf("same %ux%u port %u states %u pulses-least %u most %u total %llu ticks-least %u most %u total %llu\n", W, H, port[i], states, a_least, a_most, a_pulses, at_least,
               at_most, a_ticks);
        /* (b) the other ports */
        for (uint32_t k = 0; k < tried; k++) {
            const uint32_t st = tried == states ? k : (uint32_t)(draw() & (states - 1));
            const hunt r = search(i, next[st], st);
            if (!r.found) {
                blocked++, still &= r.still;
                if (r.reached < r_least) r_least = r.reached;
                if (r.reached > r_most) r_most = r.reached;
                continue;
            }
            const uint32_t n = len[st] - 1, tk = round[st] - took[st];
            undone++, b_pulses += r.length, b_ticks += r.ticks;
            if (r.length < b_least) b_least = r.length;
            if (r.length > b_most) b_most = r.length;
            if (r.ticks < bt_least) bt_least = r.ticks;
            if (r.ticks > bt_most) bt_most = r.ticks;
            pulses[r.length < n ? 0 : r.length == n ? 1 : 2]++, ticks[r.ticks < tk ? 0 : r.ticks == tk ? 1 : 2]++;
        }
        printf("other %ux%u port %u tried %u %s undone %llu not %llu", W, H, port[i], tried, tried == states ? "every" : "drawn", undone, blocked);
        if (undone) printf(" shortest-least %u most %u total %llu ticks-least %u most %u total %llu", b_least, b_most, b_pulses, bt_least, bt_most, b_ticks);
        if (blocked) printf(" reached-least %u most %u sites-never-changed %u the-port-among-them %s", r_least, r_most, (unsigned)__builtin_popcount(still), still >> port[i] & 1 ? "yes" : "no");
        if (W == 1 || H == 1) {
            const unsigned said = i ? S - i + 1 : 0;
            printf(" said %u as-said %s", said, (said ? undone == tried && b_least == said && b_most == said : !undone) ? "yes" : "no");
        }
        printf("\n");
        if (undone) printf("against %ux%u port %u cases %llu other-fewer-pulses %llu equal %llu more %llu other-fewer-ticks %llu equal %llu more %llu\n", W, H, port[i], undone,
                           pulses[0], pulses[1], pulses[2], ticks[0], ticks[1], ticks[2]);
    }
    return 0;
}

/* ---- witnesses: a program as the runtime and Python are given it, and what the tool says it does ---- */
typedef struct { unsigned w, h, ticks, n, busy; uint16_t at[MAXSEQ], site[MAXSEQ], exits[MAXEDGE]; uint32_t start, final; } prog;
static void single(prog *c, unsigned w, unsigned h, unsigned site, uint32_t start, uint32_t final, unsigned exit, unsigned busy) {
    c->w = w, c->h = h, c->ticks = w + h + 1, c->n = 1, c->busy = busy, c->at[0] = 0, c->site[0] = (uint16_t)site, c->start = start, c->final = final;
    memset(c->exits, 0, sizeof c->exits), c->exits[exit] = 1;
}
/* A pulse into p and then n more into the sites of seq, each after the one before has left. 0 if that does not fit in a program. */
static int sequence(prog *c, uint32_t st, unsigned p, const uint8_t *seq, unsigned n) {
    unsigned e, t = 0;
    if (n + 1 > MAXSEQ || (n + 1) * (W + H) + 1 > SG_TICKS) return 0;
    c->w = W, c->h = H, c->n = n + 1, c->ticks = (n + 1) * (W + H) + 1, c->start = st;
    memset(c->exits, 0, sizeof c->exits);
    for (unsigned k = 0; k <= n; k++) {
        const unsigned site = k ? seq[k - 1] : p;
        c->at[k] = (uint16_t)(k * (W + H)), c->site[k] = (uint16_t)site, st = pulse(st, site, &e, &t), c->exits[e]++;
    }
    c->final = st, c->busy = n * (W + H) + t;
    return 1;
}
static sg_program *build(const prog *c) {
    sg_program *sp = sg_program_new(c->ticks);
    sg_error rc = sp ? sg_grid(sp, c->w, c->h) : SG_LIMIT;
    for (unsigned k = 0; !rc && k < c->n; k++) rc = sg_drive(sp, c->at[k], c->site[k]);
    if (rc) done(sp), sp = NULL;
    return sp;
}
static sg_step TRACE[SG_TICKS];
/* 0 if the runtime ends where the tool says, with the same exits, the last pulse leaving on the same tick. */
static int ran(sg_runtime *rt, const sg_program *sp, const prog *c) {
    const sg_plane first = {{c->start}};
    uint16_t got[MAXEDGE] = {0};
    uint32_t before = c->start;
    unsigned busy = 0;
    if (!sp || sg_execute(rt, sp, &first, TRACE, SG_TICKS, NULL)) return 1;
    for (unsigned t = 0; t < c->ticks; t++) {
        if (TRACE[t].active.w[0]) busy = t + 1;
        for (uint32_t u = (uint32_t)TRACE[t].active.w[0]; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u), x = s % c->w, y = s / c->w;
            if (before >> s & 1) { if (x + 1 == c->w) got[c->w + y]++; } else if (y + 1 == c->h) got[x]++;
        }
        before = (uint32_t)TRACE[t].bits.w[0];
    }
    return before != c->final || busy != c->busy || memcmp(got, c->exits, sizeof got);
}
static uint32_t transposed(uint32_t st) {
    uint32_t r = 0;
    for (; st; st &= st - 1) r |= 1u << TO[4][__builtin_ctz(st)];
    return r;
}
/* The three programs of one pulse: forwards; its undo in the same grid with every bit complemented; its undo in the transposed grid. */
static void three(prog c[3], uint32_t st, unsigned p) {
    unsigned e, t;
    const uint32_t after = pulse(st, p, &e, &t), all = (1u << S) - 1;
    single(&c[0], W, H, p, st, after, e, t);
    single(&c[1], W, H, p, ~after & all, ~st & all, e, t);
    single(&c[2], H, W, TO[4][p], transposed(after), transposed(st), e < W ? H + e : e - W, t);
}
static int witness_mirror(void) {
    const char *name;
    sg_runtime *rt = open_runtime(&name);
    const int builds = H == 1 || H == 2 || H == 3 || H == 6;
    unsigned long long cases = 0, agree[3] = {0};
    prog c[3];
    if (!rt) return 1;
    maps();
    for (unsigned i = 0; i < PORTS; i++) {
        three(c, 0, port[i]);
        sg_program *here = build(&c[0]), *there = builds ? build(&c[2]) : NULL;
        if (!here || (builds && !there)) return 1;
        for (uint32_t st = 0; st < 1u << S; st++) {
            three(c, st, port[i]);
            cases++, agree[0] += !ran(rt, here, &c[0]), agree[1] += !ran(rt, here, &c[1]);
            if (builds) agree[2] += !ran(rt, there, &c[2]);
        }
        done(here), done(there);
    }
    printf("witness-mirror %ux%u %s cases %llu forward-agrees %llu complemented-agrees %llu transposed-shape-builds %s transposed-agrees %llu\n", W, H, name, cases, agree[0], agree[1],
           builds ? "yes" : "no", agree[2]);
    sg_close(rt);
    return 0;
}
/* The two undos by the machine as programs: 1 if there is one that fits. kind 0 is more pulses into the same port, 1 the other ports. */
static int undo_program(prog *c, int kind, uint32_t st, unsigned i) {
    uint8_t seq[MAXSEQ];
    unsigned e, t, n = 0;
    if (!kind) {
        for (uint32_t at = pulse(st, port[i], &e, &t); at != st && n < MAXSEQ; at = pulse(at, port[i], &e, &t)) seq[n++] = (uint8_t)port[i];
        return n < MAXSEQ && sequence(c, st, port[i], seq, n);
    }
    const hunt r = search(i, NEXT[i * (1u << S) + st], st);
    if (!r.found || r.length >= MAXSEQ) return 0;
    for (uint32_t k = r.length, at = st; k--; at = PREV[at]) seq[k] = (uint8_t)port[VIA[at]];
    return sequence(c, st, port[i], seq, r.length);
}
static void say(const char *kind, const prog *c) {
    printf("run %s %u %u %x %u %x", kind, c->w, c->h, (unsigned)c->start, c->ticks, (unsigned)c->final);
    for (unsigned x = 0; x < c->w + c->h; x++) printf(" %u", (unsigned)c->exits[x]);
    printf(" :");
    for (unsigned k = 0; k < c->n; k++) printf(" %u.%u", (unsigned)c->at[k], (unsigned)c->site[k]);
    printf("\n");
}
static int witness_undo(const char *count, int dump) {
    static const char *const KIND[2] = {"same-port", "other-ports"};
    const unsigned long long n = strtoull(count, NULL, 10), total = n ? n : (unsigned long long)PORTS << S;
    const char *name = "";
    sg_runtime *rt = dump ? NULL : open_runtime(&name);
    unsigned long long made[2] = {0}, restored[2] = {0}, agree[2] = {0};
    prog c[3];
    if ((!dump && !rt) || tables()) return 1;
    maps();
    for (unsigned long long k = 0; k < total; k++) {
        const uint32_t st = (uint32_t)(n ? draw() : k) & ((1u << S) - 1);
        const unsigned i = n ? (unsigned)(draw() % PORTS) : (unsigned)(k >> S);
        if (dump) three(c, st, port[i]), say("forward", &c[0]), say("complemented", &c[1]), say("transposed", &c[2]);
        for (int kind = 0; kind < 2; kind++) {
            if (!undo_program(&c[0], kind, st, i)) continue;
            made[kind]++, restored[kind] += c[0].final == st;
            if (dump) { say(KIND[kind], &c[0]); continue; }
            sg_program *sp = build(&c[0]);
            agree[kind] += !ran(rt, sp, &c[0]);
            done(sp);
        }
    }
    if (!dump) printf("witness-undo %ux%u %s %s cases %llu same-port-programs %llu the-tool-says-restored %llu the-runtime-agrees %llu other-ports-programs %llu the-tool-says-restored %llu "
                      "the-runtime-agrees %llu\n", W, H, name, n ? "drawn" : "every", total, made[0], restored[0], agree[0], made[1], restored[1], agree[1]);
    if (rt) sg_close(rt);
    return 0;
}

/* ---- the column adder, and its undo ---- */
static unsigned bit(const sg_plane *p, unsigned i) { return (unsigned)(p->w[i / 64] >> i % 64 & 1); }
static void flip(sg_plane *p, unsigned i) { p->w[i / 64] ^= 1ull << i % 64; }
static void keep(sg_plane *p, unsigned n) { for (unsigned k = 0; k < SG_WORDS; k++) if (64 * k + 64 > n) p->w[k] &= 64 * k < n ? ~0ull >> (64 * k + 64 - n) : 0; }
static sg_plane plus(const sg_plane *x, const sg_plane *y, unsigned carry, unsigned n) {
    sg_plane r;
    for (unsigned k = 0; k < SG_WORDS; k++) {
        const uint64_t s = x->w[k] + y->w[k], t = s + carry;
        carry = (s < x->w[k]) | (t < s), r.w[k] = t;
    }
    keep(&r, n);
    return r;
}
static sg_plane opposite(const sg_plane *x, unsigned n) {
    sg_plane r;
    for (unsigned k = 0; k < SG_WORDS; k++) r.w[k] = ~x->w[k];
    keep(&r, n);
    return r;
}
/* The amount that, added on n bits after b and the carry, comes round to nothing. */
static sg_plane takes_back(const sg_plane *b, unsigned carry, unsigned n) {
    const sg_plane none = {{0}}, amount = plus(b, &none, carry, n), inv = opposite(&amount, n);
    return plus(&inv, &none, 1, n);
}
static unsigned ones(const sg_plane *p) { unsigned n = 0; for (unsigned k = 0; k < SG_WORDS; k++) n += (unsigned)__builtin_popcountll(p->w[k]); return n; }
static sg_plane drawn(unsigned n) {
    sg_plane r;
    for (unsigned k = 0; k < SG_WORDS; k++) r.w[k] = draw();
    keep(&r, n);
    return r;
}
/* What a column of n sites does in each half: exits[half][0] counts pulses off the top, exits[half][1 + i] pulses leaving east at site i. */
typedef struct { sg_plane mid, final; uint8_t exits[2][SG_SITES + 1]; unsigned visits[2], last[2]; } told;
/* The rule in a column, one pulse: up through the sites holding 0, flipping each, and out east at the first holding 1, or off the top. */
static unsigned climb(sg_plane *st, unsigned i, unsigned n, uint8_t *exits) {
    unsigned visits = 0;
    for (;; i++) {
        const unsigned b = bit(st, i);
        flip(st, i), visits++;
        if (b) { exits[1 + i]++; break; }
        if (i + 1 == n) { exits[0]++; break; }
    }
    return visits;
}
/* One pulse after another, by the rule. */
static void by_rule(told *r, const sg_plane *start, const sg_plane *b, unsigned c, const sg_plane *back, unsigned n) {
    sg_plane st = *start;
    memset(r, 0, sizeof *r);
    for (unsigned i = 0; i < n; i++) if (bit(b, i)) r->visits[0] += climb(&st, i, n, r->exits[0]);
    if (c) r->visits[0] += climb(&st, 0, n, r->exits[0]);
    r->mid = st;
    for (unsigned i = 0; i < n; i++) if (bit(back, i)) r->visits[1] += climb(&st, i, n, r->exits[1]);
    r->final = st;
}
/* The one program: b at tick 0, the carry at tick 1, the amount that takes it back at tick then. */
static sg_error adder_program(sg_program **out, unsigned w, const sg_plane *b, unsigned c, const sg_plane *back, unsigned then, unsigned ticks, const char **call) {
    sg_program *sp = sg_program_new(ticks);
    sg_error rc = sp ? SG_OK : SG_LIMIT;
    *call = "sg_program_new";
    if (!rc) *call = "sg_grid", rc = sg_grid(sp, 1, w + 1);
    if (!rc) *call = "sg_drive";
    for (unsigned i = 0; !rc && i < w; i++) if (bit(b, i)) rc = sg_drive(sp, 0, i);
    if (!rc && c) rc = sg_drive(sp, 1, 0);
    for (unsigned i = 0; !rc && i <= w; i++) if (bit(back, i)) rc = sg_drive(sp, then, i);
    if (rc) done(sp), sp = NULL;
    *out = sp;
    return rc;
}
typedef struct { unsigned long long cases, failed, sum, restored, as_rule, something, top_as_said, pulses[2], visits[2], top[2]; unsigned last[2]; } tally;
static void adder_case(sg_runtime *rt, const sg_program *sp, unsigned w, const sg_plane *a, const sg_plane *b, unsigned c, const sg_plane *back, tally *T) {
    const unsigned n = w + 1, half = w + 3, words = (n + 63) / 64;
    const sg_plane start = opposite(a, n), sum = plus(a, b, c, n), want = opposite(&sum, n);
    const sg_plane *before = &start;
    told rule, got;
    by_rule(&rule, &start, b, c, back, n);
    memset(&got, 0, sizeof got);
    T->cases++, T->pulses[0] += ones(b) + c, T->pulses[1] += ones(back), T->something += ones(back) > 0;
    if (sg_execute(rt, sp, &start, TRACE, SG_TICKS, NULL)) { T->failed++; return; }
    for (unsigned t = 0; t < 2 * half; t++) {
        const unsigned h = t >= half;
        for (unsigned k = 0; k < words; k++)
            for (uint64_t u = TRACE[t].active.w[k]; u; u &= u - 1) {
                const unsigned i = 64 * k + (unsigned)__builtin_ctzll(u);
                got.visits[h]++, got.last[h] = t + 1 - h * half;
                if (bit(before, i)) got.exits[h][1 + i]++; else if (i + 1 == n) got.exits[h][0]++;
            }
        before = &TRACE[t].bits;
    }
    got.mid = TRACE[half - 1].bits, got.final = TRACE[2 * half - 1].bits;
    T->sum += !memcmp(&got.mid, &want, sizeof want), T->restored += !memcmp(&got.final, &start, sizeof start);
    T->as_rule += !memcmp(&got.mid, &rule.mid, sizeof rule.mid) && !memcmp(&got.final, &rule.final, sizeof rule.final) && !memcmp(got.exits, rule.exits, sizeof rule.exits) &&
                  got.visits[0] == rule.visits[0] && got.visits[1] == rule.visits[1];
    T->top_as_said += !got.exits[0][0] && got.exits[1][0] == (ones(back) > 0);
    for (unsigned h = 0; h < 2; h++) { T->visits[h] += got.visits[h], T->top[h] += got.exits[h][0]; if (got.last[h] > T->last[h]) T->last[h] = got.last[h]; }
}
static int adder(const char *width, const char *how) {
    const unsigned w = (unsigned)atoi(width), n = w + 1;
    const int every = !strcmp(how, "all");
    const unsigned long long count = every ? 1ull << w : strtoull(how, NULL, 10) + 8;
    const char *name, *call;
    sg_runtime *rt = open_runtime(&name);
    sg_program *sp;
    tally T = {0};
    if (!rt || !w || w > SG_SITES - 1 || (every && w > 10)) return 1;
    rng = 20261226u + 1000 * w;
    for (unsigned long long k = 0; k < count; k++)
        for (unsigned c = 0; c < (every ? 2u : 1u); c++) {
            const sg_plane none = {{0}}, full = opposite(&none, w);
            const unsigned carry = every ? c : k < 8 ? (unsigned)(k >> 2 & 1) : (unsigned)(draw() & 1);
            const sg_plane b = every ? (sg_plane){{k}} : k < 8 ? (k & 1 ? full : none) : drawn(w), back = takes_back(&b, carry, n);
            if (adder_program(&sp, w, &b, carry, &back, w + 3, 2 * (w + 3), &call)) return 1;
            for (unsigned long long j = 0; j < (every ? 1ull << w : 1ull); j++) {
                const sg_plane a = every ? (sg_plane){{j}} : k < 8 ? (k & 2 ? full : none) : drawn(w);
                adder_case(rt, sp, w, &a, &b, carry, &back, &T);
            }
            done(sp);
        }
    printf("adder width %u %s %s sites %u ticks %u cases %llu failed %llu sum-right %llu restored %llu as-the-rule-says %llu something-added %llu top-exits-as-said %llu "
           "add-pulses %llu undo-pulses %llu add-visits %llu undo-visits %llu add-off-the-top %llu undo-off-the-top %llu add-busy-ticks-most %u undo-busy-ticks-most %u", w, name,
           every ? "every" : "drawn", n, 2 * (w + 3), T.cases, T.failed, T.sum, T.restored, T.as_rule, T.something, T.top_as_said, T.pulses[0], T.pulses[1], T.visits[0], T.visits[1],
           T.top[0], T.top[1], T.last[0], T.last[1]);
    if (every) printf(" said-add-pulses %llu said-undo-pulses %llu", ((w + 1ull) << w) << w, (((w + 2ull) << w) - 1) << w);
    printf("\n");
    sg_close(rt);
    return 0;
}
static int adder_limit(void) {
    const sg_plane none = {{0}};
    const char *call = "";
    sg_program *sp;
    sg_error rc;
    unsigned w = 1;
    for (;; w++) {
        const sg_plane b = opposite(&none, w), back = takes_back(&b, 1, w + 1);
        if ((rc = adder_program(&sp, w, &b, 1, &back, w + 3, 2 * (w + 3), &call))) break;
        done(sp);
    }
    printf("adder-limit builds to %u refused at %u by %s: %s (%u ticks asked, %u sites)\n", w - 1, w, call, sg_error_text(rc), 2 * (w + 3), w + 1);
    return 0;
}
static int adder_gap(const char *width) {
    const unsigned w = (unsigned)atoi(width), n = w + 1;
    const char *name, *call;
    sg_runtime *rt = open_runtime(&name);
    sg_program *sp;
    if (!rt || !w || w > 6) return 1;
    for (unsigned gap = 1; gap <= w + 3; gap++) {
        unsigned long long t[6] = {0};
        for (uint64_t k = 0; k < 2ull << w; k++) {
            const sg_plane b = {{k >> 1}}, back = takes_back(&b, (unsigned)(k & 1), n);
            const sg_error made = adder_program(&sp, w, &b, (unsigned)(k & 1), &back, gap, gap + w + 3, &call);
            if (made && made != SG_COLLISION) return 1;
            for (uint64_t j = 0; j < 1ull << w; j++) {
                const sg_plane a = {{j}}, start = opposite(&a, n);
                t[0]++;
                if (made) { t[1]++; continue; }
                const sg_error rc = sg_execute(rt, sp, &start, TRACE, SG_TICKS, NULL);
                if (rc == SG_COLLISION) t[2]++;
                else if (rc) t[5]++;
                else t[3]++, t[4] += !memcmp(&TRACE[gap + w + 2].bits, &start, sizeof start);
            }
            done(sp);
        }
        printf("adder-gap width %u %s undo-starts-at-tick %u cases %llu refused-when-built %llu refused-when-run %llu ran %llu restored %llu failed-otherwise %llu\n", w, name, gap, t[0],
               t[1], t[2], t[3], t[4], t[5]);
    }
    sg_close(rt);
    return 0;
}
static void hex(const sg_plane *p) {
    unsigned k = SG_WORDS - 1;
    while (k && !p->w[k]) k--;
    printf(" %llx", (unsigned long long)p->w[k]);
    while (k--) printf("%016llx", (unsigned long long)p->w[k]);
}
static int adder_dump(const char *width, const char *count) {
    const unsigned w = (unsigned)atoi(width), n = w + 1;
    told r;
    if (!w || w > 317) return 1;
    rng = 20261226u + 1000 * w + 1;
    for (unsigned long long k = strtoull(count, NULL, 10); k--;) {
        const sg_plane a = drawn(w), b = drawn(w), start = opposite(&a, n);
        const unsigned c = (unsigned)(draw() & 1);
        const sg_plane back = takes_back(&b, c, n);
        by_rule(&r, &start, &b, c, &back, n);
        printf("run adder 1 %u", n), hex(&start), printf(" %u", 2 * (w + 3)), hex(&r.final);
        for (unsigned x = 0; x <= n; x++) printf(" %u", (unsigned)(r.exits[0][x] + r.exits[1][x]));
        printf(" :");
        for (unsigned i = 0; i < w; i++) if (bit(&b, i)) printf(" 0.%u", i);
        if (c) printf(" 1.0");
        for (unsigned i = 0; i <= w; i++) if (bit(&back, i)) printf(" %u.%u", w + 3, i);
        printf("\n");
    }
    return 0;
}

/* ---- wires ---- */
/* The rule: a wire keeps every port one-to-one unless its destination is at or west of its source and at or south of it; and then the
 * ports it spoils are those at or west and at or south of the source. */
static int rule(void) {
    unsigned w, h, src, dest, delay, bad, ports, last_w = 0, last_h = 0;
    unsigned long long t[5] = {0};
    for (;;) {
        const int got = scanf(" wire %ux%u source %u destination %u delay %u ports-not-one-to-one %u of %u", &w, &h, &src, &dest, &delay, &bad, &ports);
        if ((got != 7 || w != last_w || h != last_h) && t[0]) {
            printf("rule %ux%u tame %llu keep-every-port-one-to-one-in-the-list %llu by-rule-A %llu rule-A-right %llu rule-B-right %llu\n", last_w, last_h, t[0], t[1], t[2], t[3], t[4]);
            memset(t, 0, sizeof t);
        }
        if (got != 7) return got != EOF;
        const int loses = dest % w <= src % w && dest / w <= src / w;
        unsigned spoiled = 0;
        for (unsigned s = 0; loses && s < w * h; s++) spoiled += (s % w == 0 || s / w == 0) && s % w <= src % w && s / w <= src / w;
        last_w = w, last_h = h, t[0]++, t[1] += !bad, t[2] += !loses, t[3] += !bad == !loses, t[4] += bad == spoiled;
    }
}

int main(int argc, char **argv) {
    const char *usage = "usage: reverse inverse|mirror|undo|witness-mirror W H | reverse witness-undo|dump W H N |\n"
                        "       reverse adder W all|N | reverse adder-limit | reverse adder-gap W | reverse adder-dump W N | reverse rule < wires\n";
    if (argc == 2 && !strcmp(argv[1], "rule")) return rule();
    if (argc == 2 && !strcmp(argv[1], "adder-limit")) return adder_limit();
    if (argc == 4 && !strcmp(argv[1], "adder")) return adder(argv[2], argv[3]);
    if (argc == 3 && !strcmp(argv[1], "adder-gap")) return adder_gap(argv[2]);
    if (argc == 4 && !strcmp(argv[1], "adder-dump")) return adder_dump(argv[2], argv[3]);
    if (argc < 4 || shape(argv[2], argv[3])) { fputs(usage, stderr); return 2; }
    if (!strcmp(argv[1], "inverse") && argc == 4) return inverse();
    if (!strcmp(argv[1], "mirror") && argc == 4) return mirror();
    if (!strcmp(argv[1], "undo") && argc == 4) return undo();
    if (!strcmp(argv[1], "witness-mirror") && argc == 4) return witness_mirror();
    if (!strcmp(argv[1], "witness-undo") && argc == 5) return witness_undo(argv[4], 0);
    if (!strcmp(argv[1], "dump") && argc == 5) return witness_undo(argv[4], 1);
    fputs(usage, stderr);
    return 2;
}
