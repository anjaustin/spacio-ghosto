/* For journal/native_reset.md: deliberate forgetting. Can a grid be brought to one known state from every state? Its own few lines apply
 * the rule and the wires; the runtime and a Python simulator check them.
 *
 *   reset bare W H         no wire: what one pulse into each port does to the whole set of states (at most 12 sites)
 *   reset one W H          every standing wire: the fewest states any sequence of pulses leaves, by the shortest sequence (at most 9 sites)
 *   reset two W H          the same for every two standing wires with different destinations (at most 6 sites)
 *   reset lift W H         one wire that stands or is lifted for each pulse (at most 6 sites)
 *   reset move W H         any one wire, or none, for each pulse (at most 9 sites)
 *   reset line W H         the design rule on a column or a row: reset, a chosen state, part of the line, counting after
 *   reset pulse K W H N    one pulse with K standing wires through the runtime: every case (N = 0, K = 1) or N drawn
 *   reset dump W H N       N drawn one-pulse cases and, for a line, N drawn programs of the rule, in words, for reset.py
 *
 * Sites are numbered from the south-west, east along each row. The corner is the last site, in the north-east. A phase is one pulse
 * into a port and the time given it to come to rest; a wire of a phase is written into the runtime as one link for every tick of the
 * phase whose delivery still falls inside it. Every sequence the tool finds is run as such a program. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXS = 64, MAXSTATES = 512, WORDS = MAXSTATES / 64, MAXLETTERS = 4096, CAP = 1 << 19, MAXWORD = 4096, MAXPHASE = 256, REST = 0, FOREVER = 1, REFUSED = 2, PENDING = 3 };
static const char *const KIND[] = {"rest", "forever", "refused", "pending"};
typedef struct { unsigned src, dest, d; } wire;
typedef struct { unsigned port, len, nw; wire w[2]; } phase;
typedef struct { uint64_t st, pend; uint32_t q[2]; } cfg; /* switches, pulses arriving, deliveries on the way: bit k is k ticks ahead */
typedef struct { int kind, met; uint64_t state; unsigned ticks; } end;
static unsigned W, H, S, PORTS, port[MAXS], N;
static uint64_t ALL, LOW;
static uint64_t rng;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }
static sg_runtime *RT[2];
static unsigned NRT;
static int DUMP;
static struct { unsigned long long ran, agree, toolong, unbuilt; } RUN;

/* One tick. 1 if a delivery or a driven pulse is refused. Wire k of the phase fires only if bit k of fire is set. */
static inline int step(cfg *c, uint64_t drive, const phase *ph, unsigned fire, int *met) {
    uint64_t in = drive, next = 0;
    for (unsigned k = 0; k < ph->nw; k++) {
        if (c->q[k] & 1) { if (in >> ph->w[k].dest & 1) return 1; in |= 1ull << ph->w[k].dest; }
        c->q[k] >>= 1;
    }
    if (in & c->pend) return 1;
    const uint64_t here = c->pend | in;
    for (uint64_t u = here; u; u &= u - 1) {
        const unsigned s = (unsigned)__builtin_ctzll(u);
        unsigned to = S;
        if (c->st >> s & 1) { if (s % W + 1 < W) to = s + 1; } else if (s / W + 1 < H) to = s + W;
        if (to < S) { if (next >> to & 1) *met = 1; next |= 1ull << to; }
    }
    for (unsigned k = 0; k < ph->nw; k++) if ((fire >> k & 1) && (here >> ph->w[k].src & 1)) c->q[k] |= 1u << (ph->w[k].d - 1);
    c->st ^= here, c->pend = next;
    return 0;
}
/* One pulse with the wires of the phase standing for ever, until the grid rests or its whole condition repeats. */
static end run(uint64_t st, const phase *ph) {
    end r = {0};
    cfg c = {st, 0, {0, 0}}, saved = c;
    unsigned long power = 1, lam = 0;
    unsigned t = 0;
    for (;; t++) {
        if (t) {
            if (!c.pend && !c.q[0] && !c.q[1]) break;
            if (t == 1) saved = c;
            else {
                lam++;
                if (c.st == saved.st && c.pend == saved.pend && c.q[0] == saved.q[0] && c.q[1] == saved.q[1]) { r.kind = FOREVER; break; }
                if (lam == power) saved = c, power <<= 1, lam = 0;
            }
        }
        if (step(&c, t ? 0 : 1ull << ph->port, ph, 3, &r.met)) { r.kind = REFUSED; break; }
    }
    r.ticks = t, r.state = c.st;
    return r;
}
/* A program of phases, as the runtime has it: a wire fires only where its delivery falls inside its phase. */
static end play(uint64_t st, const phase *ph, unsigned n) {
    end r = {0};
    cfg c = {st, 0, {0, 0}};
    for (unsigned k = 0; k < n; k++)
        for (unsigned t = 0; t < ph[k].len; t++) {
            unsigned fire = 0;
            for (unsigned i = 0; i < ph[k].nw; i++) fire |= (unsigned)(t + ph[k].w[i].d < ph[k].len) << i;
            if (step(&c, t ? 0 : 1ull << ph[k].port, &ph[k], fire, &r.met)) { r.kind = REFUSED; return r; }
        }
    r.kind = c.pend ? PENDING : REST, r.state = c.st;
    return r;
}
/* The same program through the runtime, on every backend open: -1 if it is longer than the runtime allows, -2 if it will not build for
 * any other reason, else 0 if each says what the tool says. */
static int by_runtime(uint64_t st, const phase *ph, unsigned n, const end *a) {
    static sg_step trace[SG_TICKS];
    const sg_plane first = {{st}};
    unsigned ticks = 0, at = 0;
    int bad = 0;
    for (unsigned k = 0; k < n; k++) ticks += ph[k].len;
    if (ticks > SG_TICKS) return -1;
    sg_program *prog = sg_program_new(ticks);
    sg_error rc = prog ? sg_grid(prog, W, H) : SG_LIMIT;
    for (unsigned k = 0; !rc && k < n; at += ph[k++].len) {
        rc = sg_drive(prog, at, ph[k].port);
        for (unsigned i = 0; i < ph[k].nw; i++)
            for (unsigned t = 0; !rc && t + ph[k].w[i].d < ph[k].len; t++) rc = sg_wire(prog, at + t, ph[k].w[i].src, at + t + ph[k].w[i].d, ph[k].w[i].dest);
    }
    for (unsigned b = 0; !rc && b < NRT; b++) {
        const sg_error got = sg_execute(RT[b], prog, &first, trace, SG_TICKS, NULL);
        bad |= got == SG_COLLISION ? a->kind != REFUSED : got == SG_PENDING ? a->kind != PENDING : got || a->kind != REST || trace[ticks - 1].bits.w[0] != a->state;
    }
    if (prog) sg_program_free(prog);
    return rc ? -2 : bad;
}
/* One program from one state: through the runtime, or in words for reset.py. Returns what the tool says. */
static end witness(uint64_t st, const phase *ph, unsigned n) {
    const end a = play(st, ph, n);
    if (!DUMP) {
        const int r = by_runtime(st, ph, n, &a);
        if (r < 0) RUN.toolong += r == -1, RUN.unbuilt += r == -2; else RUN.ran++, RUN.agree += !r;
        return a;
    }
    unsigned at = 0, ticks = 0;
    for (unsigned k = 0; k < n; k++) ticks += ph[k].len;
    printf("case %u %u %llx %u %s %llx D", W, H, (unsigned long long)st, ticks, KIND[a.kind], (unsigned long long)a.state);
    for (unsigned k = 0; k < n; at += ph[k++].len) printf(" %u:%u", at, ph[k].port);
    printf(" L"), at = 0;
    for (unsigned k = 0; k < n; at += ph[k++].len)
        for (unsigned i = 0; i < ph[k].nw; i++)
            for (unsigned t = 0; t + ph[k].w[i].d < ph[k].len; t++) printf(" %u:%u:%u:%u", at + t, ph[k].w[i].src, at + t + ph[k].w[i].d, ph[k].w[i].dest);
    printf("\n");
    return a;
}
static int shape(const char *w, const char *h) {
    W = (unsigned)atoi(w), H = (unsigned)atoi(h), S = W * H, PORTS = 0;
    if (!(W == 1 || W == 2 || W == 3 || W == 6) || !H || S > MAXS) return 1;
    for (unsigned s = 0; s < S; s++) if (s % W == 0 || s / W == 0) port[PORTS++] = s;
    ALL = S == 64 ? ~0ull : (1ull << S) - 1, LOW = ALL >> 1, N = S <= 9 ? 1u << S : 0;
    rng = 20261223u + 100 * W + H;
    return 0;
}

/* The grid as a machine: letter l is one pulse, MAP[l] what it does to each state, LET[l] the phase that does it. */
static uint16_t MAP[MAXLETTERS][MAXSTATES];
static phase LET[MAXLETTERS];
static unsigned NL;
/* A new letter, if the pulse comes to rest from every state with nothing refused and no two arriving together. */
static int letter(unsigned p, const wire *w, unsigned nw, int fresh) {
    phase ph = {p, 0, nw, {{0, 0, 0}, {0, 0, 0}}};
    for (unsigned k = 0; k < nw; k++) ph.w[k] = w[k];
    for (uint32_t st = 0; st < N; st++) {
        const end r = run(st, &ph);
        if (r.kind != REST || r.met) return 0;
        MAP[NL][st] = (uint16_t)r.state;
        if (r.ticks > ph.len) ph.len = r.ticks;
    }
    for (unsigned l = 0; fresh && l < NL; l++) if (!memcmp(MAP[l], MAP[NL], N * sizeof **MAP)) return 0;
    LET[NL++] = ph;
    return 1;
}
static unsigned letters(const wire *w, unsigned nw) {
    unsigned n = 0;
    for (unsigned i = 0; i < PORTS; i++) n += (unsigned)letter(port[i], w, nw, 0);
    return n;
}

typedef struct { uint64_t b[WORDS]; } set;
typedef struct { unsigned rank, len, word[MAXWORD], state, none; int capped; } best;
static set *node;
static uint32_t *parent, *table;
static uint16_t *via, *depth;
static unsigned count(const set *a) { unsigned n = 0; for (unsigned k = 0; k < WORDS; k++) n += (unsigned)__builtin_popcountll(a->b[k]); return n; }
static unsigned lowest(const set *a) { for (unsigned k = 0; k < WORDS; k++) if (a->b[k]) return 64 * k + (unsigned)__builtin_ctzll(a->b[k]); return 0; }
static void image(const set *a, unsigned l, unsigned n, set *im) {
    memset(im, 0, sizeof *im);
    for (unsigned k = 0; k < WORDS; k++)
        for (uint64_t u = a->b[k]; u; u &= u - 1) { const unsigned t = MAP[l][64 * k + (unsigned)__builtin_ctzll(u)] & (n - 1); im->b[t / 64] |= 1ull << t % 64; }
}
static void spell(uint32_t at, best *b) {
    b->len = depth[at];
    for (unsigned k = b->len; k; at = parent[at]) { k--; if (k < MAXWORD) b->word[k] = via[at]; }
}
/* Every image of the first n states under every sequence of letters, breadth first, so the first image of each size is by a shortest
 * sequence. n is all the states, or half: the states with the corner at 0, the corner dropped from every result. With stop, ends at
 * the first image of one state. capped: images were dropped; then all that is claimed is that no sequence of at most none pulses
 * leaves one state. */
static best squeeze(unsigned n, int stop) {
    best b = {n, 0, {0}, 0, 0, 0};
    unsigned nodes = 1, found = 0, cut = ~0u;
    memset(table, 0xff, 4 * CAP * sizeof *table);
    memset(&node[0], 0, sizeof *node);
    for (unsigned s = 0; s < n; s++) node[0].b[s / 64] |= 1ull << s % 64;
    depth[0] = 0;
    for (unsigned at = 0; at < nodes && depth[at] <= cut && !(stop && b.rank == 1); at++)
        for (unsigned l = 0; l < NL; l++) {
            set im;
            image(&node[at], l, n, &im);
            uint64_t h = 1469598103934665603ull;
            for (unsigned k = 0; k < WORDS; k++) h = (h ^ im.b[k]) * 1099511628211ull, h ^= h >> 29;
            unsigned slot = (unsigned)(h % (4 * CAP));
            while (table[slot] != ~0u && memcmp(&node[table[slot]], &im, sizeof im)) slot = (slot + 1) % (4 * CAP);
            if (table[slot] != ~0u) continue;
            const unsigned c = count(&im);
            if (stop && c == 1) { spell(at, &b); if (b.len < MAXWORD) b.word[b.len] = l; b.len++, b.rank = 1, b.state = lowest(&im); break; }
            if (nodes == CAP) { if (cut == ~0u) cut = depth[at], b.capped = 1; continue; }
            table[slot] = nodes, node[nodes] = im, parent[nodes] = at, via[nodes] = (uint16_t)l, depth[nodes] = (uint16_t)(depth[at] + 1);
            if (c < b.rank) b.rank = c, found = nodes;
            nodes++;
        }
    if (b.capped && stop && b.rank == 1) b.capped = 0;
    if (b.capped) b.none = cut + 1;
    if (!(stop && b.rank == 1)) spell(found, &b), b.state = lowest(&node[found]);
    return b;
}
/* Pairs of states, the corner dropped, that no sequence brings together. JOINS is one more than the fewest pulses that bring a pair
 * together, TOWARD the first of them. */
static uint16_t JOINS[MAXSTATES / 2][MAXSTATES / 2];
static uint16_t TOWARD[MAXSTATES / 2][MAXSTATES / 2];
static unsigned apart(void) {
    const unsigned n = N / 2;
    unsigned bad = 0;
    memset(JOINS, 0, sizeof JOINS);
    for (unsigned a = 0; a < n; a++) JOINS[a][a] = 1;
    for (unsigned round = 2, grew = 1; grew; round++) {
        grew = 0;
        for (unsigned a = 0; a < n; a++)
            for (unsigned b = a + 1; b < n; b++)
                for (unsigned l = 0; !JOINS[a][b] && l < NL; l++) {
                    const unsigned x = MAP[l][a] & (n - 1), y = MAP[l][b] & (n - 1), near = JOINS[x < y ? x : y][x < y ? y : x];
                    if (near && near < round) JOINS[a][b] = (uint16_t)round, TOWARD[a][b] = (uint16_t)l, grew = 1;
                }
    }
    for (unsigned a = 0; a < n; a++) for (unsigned b = a + 1; b < n; b++) bad += !JOINS[a][b];
    return bad;
}
/* A sequence built two states at a time, when every pair can be brought together. Not the shortest. 0 if longer than MAXWORD. */
static unsigned build(unsigned *word) {
    const unsigned n = N / 2;
    set at = {{0}}, im;
    unsigned len = 0;
    for (unsigned s = 0; s < n; s++) at.b[s / 64] |= 1ull << s % 64;
    while (count(&at) > 1) {
        unsigned a = lowest(&at), b;
        at.b[a / 64] ^= 1ull << a % 64, b = lowest(&at), at.b[a / 64] ^= 1ull << a % 64;
        while (a != b) {
            const unsigned lo = a < b ? a : b, hi = a < b ? b : a, l = TOWARD[lo][hi];
            if (len == MAXWORD) return 0;
            word[len++] = l, image(&at, l, n, &im), at = im, a = MAP[l][lo] & (n - 1), b = MAP[l][hi] & (n - 1);
        }
    }
    return len;
}
/* Run a sequence of letters as a program from every state: how many states are left, the corner dropped; and some through the runtime. */
static unsigned rerun(const unsigned *word, unsigned len, unsigned sample, int *clean) {
    static phase ph[MAXWORD];
    static uint8_t seen[MAXSTATES];
    unsigned left = 0;
    memset(seen, 0, sizeof seen), *clean = 1;
    for (unsigned k = 0; k < len; k++) ph[k] = LET[word[k]];
    for (uint32_t st = 0; st < N; st++) {
        const end r = play(st, ph, len);
        if (r.kind != REST || r.met) *clean = 0;
        left += !seen[r.state & (N / 2 - 1)], seen[r.state & (N / 2 - 1)] = 1;
    }
    for (unsigned k = 0; k < sample; k++) witness(sample >= N ? k : (uint32_t)(draw() & ALL), ph, len);
    return left;
}
static void spellout(const unsigned *word, unsigned len) {
    for (unsigned k = 0; k < len && k < 48; k++) {
        const phase *ph = &LET[word[k]];
        printf(" %u", ph->port);
        for (unsigned i = 0; i < ph->nw; i++) printf("[%u>%u]", ph->w[i].src, ph->w[i].dest);
    }
    if (len > 48) printf(" ...");
}
static int every_pair_commutes(void) {
    for (unsigned a = 0; a < NL; a++) for (unsigned b = a + 1; b < NL; b++) for (unsigned s = 0; s < N; s++) if (MAP[a][MAP[b][s]] != MAP[b][MAP[a][s]]) return 0;
    return 1;
}
static int corner_never_matters(void) {
    for (unsigned l = 0; l < NL; l++) for (unsigned s = 0; s < N / 2; s++) if (MAP[l][s | N / 2] != (MAP[l][s] ^ N / 2)) return 0;
    return 1;
}

static int bare(void) {
    uint8_t *seen = malloc((size_t)1 << S);
    const phase none = {0, 0, 0, {{0, 0, 0}, {0, 0, 0}}};
    unsigned onto = 0, smallest = ~0u, rest = 0;
    if (!seen) return 1;
    for (unsigned i = 0; i < PORTS; i++) {
        phase ph = none;
        unsigned images = 0;
        ph.port = port[i], memset(seen, 0, (size_t)1 << S);
        for (uint64_t st = 0; st <= ALL; st++) { const end r = run(st, &ph); rest += r.kind == REST && !r.met; images += !seen[r.state], seen[r.state] = 1; }
        onto += images == 1u << S;
        if (images < smallest) smallest = images;
    }
    printf("bare %ux%u sites %u states %u ports %u cases %u at-rest %u ports-that-take-the-whole-set-onto-itself %u smallest-image-of-one-pulse %u\n", W, H, S, 1u << S, PORTS,
           PORTS << S, rest, onto, smallest);
    free(seen);
    return 0;
}

/* nw wires standing; or, lifted, one wire that stands or not for each pulse. */
static int sweep(unsigned nw, int lifted) {
    unsigned long long sets = 0, tame = 0, commute = 0, corner = 0, capped = 0, resets = 0, upto = 0, dead = 0, reran = 0, rerun_same = 0, rerun_clean = 0, joinable = 0, forgets = 0;
    static unsigned long long full_left[MAXSTATES + 1], fold_left[MAXSTATES + 1], lengths[MAXWORD + 1];
    static uint16_t told[MAXS][MAXS];
    wire w[2];
    for (w[0].src = 0; w[0].src < S; w[0].src++) for (unsigned ja = 0; ja < PORTS; ja++) for (w[0].d = 1; w[0].d <= W + H; w[0].d++)
        for (w[1].src = 0; w[1].src < (nw == 2 ? S : 1); w[1].src++) for (unsigned jb = nw == 2 ? ja + 1 : 0; jb < (nw == 2 ? PORTS : 1); jb++) for (w[1].d = 1; w[1].d <= (nw == 2 ? W + H : 1); w[1].d++) {
            w[0].dest = port[ja], w[1].dest = port[jb], NL = 0, sets++;
            if (letters(w, nw) < PORTS) continue;
            tame++;
            for (unsigned l = 0; !lifted && nw == 1 && l < NL; l++) { /* one pulse that sets some sites and leaves every other site but the corner as it was */
                unsigned to1 = N - 1, to0 = N - 1, kept = N - 1;
                for (unsigned s = 0; s < N; s++) to1 &= MAP[l][s], to0 &= ~MAP[l][s], kept &= ~(MAP[l][s] ^ s);
                if (!((to1 | to0) & (N / 2 - 1)) || ((to1 | to0 | kept) & (N / 2 - 1)) != N / 2 - 1) continue;
                forgets++;
                if (told[w[0].src][w[0].dest] >> l & 1) continue;
                told[w[0].src][w[0].dest] |= (uint16_t)(1u << l);
                printf("forget %ux%u wire %u>%u delay %u pulse into %u sets sites %x to %x\n", W, H, w[0].src, w[0].dest, w[0].d, LET[l].port, (to1 | to0) & (N / 2 - 1), to1 & (N / 2 - 1));
            }
            if (lifted) letters(w, 0);
            commute += (unsigned)every_pair_commutes(), corner += (unsigned)corner_never_matters();
            best fold;
            if (!lifted) {
                const best full = squeeze(N, 0);
                fold = squeeze(N / 2, 0);
                capped += full.capped || fold.capped, full_left[full.rank]++, fold_left[fold.rank]++, resets += full.rank == 1;
                if (fold.rank == 1) {
                    int fixed = 1;
                    for (unsigned l = 0; l < NL; l++) fixed &= !((MAP[l][fold.state] ^ fold.state) & (N / 2 - 1));
                    upto++, dead += (unsigned)fixed;
                    printf("reset-up-to-the-corner %ux%u wire %u>%u delay %u", W, H, w[0].src, w[0].dest, w[0].d);
                    if (nw == 2) printf(" and %u>%u delay %u", w[1].src, w[1].dest, w[1].d);
                    printf(" leads to %x by", fold.state), spellout(fold.word, fold.len), printf("\n");
                }
            } else {
                const unsigned bad = apart();
                fold = squeeze(N / 2, 1);
                joinable += !bad;
                if (bad) continue;
                upto++;
                if (fold.rank != 1) capped++, fold.rank = 1, fold.len = build(fold.word); else lengths[fold.len]++;
                if (w[0].d == 1) printf("lifted %ux%u wire %u>%u delay 1 by %u pulses, %s:", W, H, w[0].src, w[0].dest, fold.len, fold.capped ? "built and not the shortest" : "the shortest"), spellout(fold.word, fold.len), printf("\n");
            }
            if (fold.len && fold.len <= MAXWORD) {
                int clean;
                reran++, rerun_same += rerun(fold.word, fold.len, 2, &clean) == fold.rank, rerun_clean += (unsigned)clean;
            }
        }
    printf("%s %ux%u wires-or-pairs %llu tame %llu every-two-pulses-commute %llu corner-never-matters %llu not-searched-to-the-end %llu resets %llu resets-up-to-the-corner %llu",
           lifted ? "lift" : nw == 2 ? "two" : "one", W, H, sets, tame, commute, corner, capped, resets, upto);
    if (!lifted) {
        printf(" of-them-state-unmoved-by-any-pulse %llu one-pulse-forgets %llu\nstates-left %ux%u %s all", dead, forgets, W, H, nw == 2 ? "two" : "one");
        for (unsigned k = 0; k <= N; k++) if (full_left[k]) printf(" %u:%llu", k, full_left[k]);
        printf(" corner-dropped");
        for (unsigned k = 0; k <= N; k++) if (fold_left[k]) printf(" %u:%llu", k, fold_left[k]);
    } else {
        printf(" every-pair-joins %llu\nshortest %ux%u lift", joinable, W, H);
        for (unsigned k = 0; k <= MAXWORD; k++) if (lengths[k]) printf(" %u:%llu", k, lengths[k]);
    }
    printf("\nrerun %ux%u %s sequences %llu as-programs-leave-the-same-number %llu nothing-refused-or-together %llu runtime-programs %llu agree %llu longer-than-640-ticks %llu not-built-otherwise %llu\n", W, H,
           lifted ? "lift" : nw == 2 ? "two" : "one", reran, rerun_same, rerun_clean, RUN.ran, RUN.agree, RUN.toolong, RUN.unbuilt);
    return 0;
}

/* Any one wire, or none, for each pulse. */
static int move(void) {
    static unsigned word[MAXWORD], seen[MAXSTATES / 2];
    unsigned most = 0, bound = 0, left = 0, built_left = 0;
    int clean = 1, built_clean = 1;
    wire w;
    NL = 0, letters(NULL, 0);
    for (w.src = 0; w.src < S; w.src++) for (unsigned j = 0; j < PORTS; j++) for (w.d = 1; w.d <= W + H; w.d++) { w.dest = port[j]; for (unsigned i = 0; i < PORTS; i++) letter(port[i], &w, 1, 1); }
    for (unsigned l = 0; l < NL; l++) {
        memset(seen, 0, sizeof seen);
        for (unsigned s = 0; s < N / 2; s++) { const unsigned c = ++seen[MAP[l][s] & (N / 2 - 1)]; if (c > most) most = c; }
    }
    for (unsigned long long reach = 1; reach < N / 2; reach *= most > 1 ? most : 2) bound++;
    const unsigned bad = apart(), len = bad ? 0 : build(word);
    const best b = squeeze(N / 2, 1);
    if (len) built_left = rerun(word, len, S <= 6 ? N : 64, &built_clean);
    if (b.rank == 1 && b.len) left = rerun(b.word, b.len, S <= 6 ? N : 64, &clean);
    printf("move %ux%u pulses-that-differ %u corner-never-matters %d most-states-one-pulse-joins %u so-at-least %u pairs-never-joined %u built-sequence %u leaves %u clean %d ", W, H, NL,
           corner_never_matters(), most, bound, bad, len, built_left, built_clean);
    if (len) printf("built"), spellout(word, len), printf(" ; ");
    if (b.rank == 1) printf("shortest %u leaves %u clean %d leads to %x by", b.len, b.len ? left : 1, clean, b.state), spellout(b.word, b.len);
    else printf("shortest not-found none-of-at-most %u", b.none);
    printf("\nrerun %ux%u move runtime-programs %llu agree %llu longer-than-640-ticks %llu not-built-otherwise %llu\n", W, H, RUN.ran, RUN.agree, RUN.toolong, RUN.unbuilt);
    return 0;
}

/* The design rule, for a line. For each site from first to the one under the far end, in order: a wire from the next site back to it,
 * delay 1, and one pulse into it. That sets a column's site to 0 and a row's to 1. For a chosen state, a bare pulse into the site
 * straight after where the other value is wanted. */
static unsigned rule(phase *ph, unsigned first, int chosen, uint64_t target) {
    unsigned n = 0;
    for (unsigned j = first; j + 1 < S; j++) {
        ph[n++] = (phase){j, S - j > 3 ? S - j : 3, 1, {{j + 1, j, 1}, {0, 0, 0}}};
        if (chosen && (target >> j & 1) != (H == 1)) ph[n++] = (phase){j, S - j, 0, {{0, 0, 0}, {0, 0, 0}}};
    }
    return n;
}
static unsigned count_on(phase *ph, unsigned n, unsigned m) {
    for (unsigned k = 0; k < m; k++) ph[n++] = (phase){0, S, 0, {{0, 0, 0}, {0, 0, 0}}};
    return n;
}
/* What a line reads after its reset and m pulses into its first site. */
static uint64_t counted(unsigned long long m) {
    const uint64_t digits = (LOW + m) & LOW;
    return H == 1 ? digits : ~digits & LOW;
}
static uint64_t start(unsigned long long i, int every) { return every ? i : i < 2 ? (i ? ALL : 0) : draw() & ALL; }
static void told_runtime(const char *what) {
    printf("%s runtime-programs %llu agree %llu longer-than-640-ticks %llu not-built-otherwise %llu\n", what, RUN.ran, RUN.agree, RUN.toolong, RUN.unbuilt);
    RUN.ran = RUN.agree = RUN.toolong = RUN.unbuilt = 0;
}
static int line(void) {
    static phase ph[MAXPHASE];
    const uint64_t home = H == 1 ? LOW : 0;
    const int all = S <= 16, most = S <= 12;
    const unsigned long long starts = all ? 1ull << S : 20000, some = most ? 1ull << S : 4096;
    unsigned long long ok = 0, clean = 0, cases = 0;
    unsigned n = rule(ph, 0, 0, 0), ticks = 0, links = 0;
    for (unsigned k = 0; k < n; k++) ticks += ph[k].len, links += ph[k].len - 1;
    for (unsigned long long i = 0; i < starts; i++) {
        const uint64_t st = start(i, all);
        const end r = most || i < 2000 ? witness(st, ph, n) : play(st, ph, n);
        clean += r.kind == REST && !r.met, ok += (r.state & LOW) == home;
    }
    printf("reset %ux%u sites %u pulses %u ticks %u links %u starts %llu %s at-rest-nothing-refused-or-together %llu every-site-but-the-far-end-at-%d %llu\n",
           W, H, S, n, ticks, links, starts, all ? "every" : "drawn", clean, H == 1, ok);
    told_runtime("reset");

    ok = cases = 0;
    for (unsigned k = 0; k < 16; k++) {
        const uint64_t target = k == 0 ? LOW & ~home : k == 1 ? 0x5555555555555555ull & LOW : draw() & LOW;
        n = rule(ph, 0, 1, target);
        for (unsigned long long i = 0; i < some; i++) {
            const uint64_t st = start(i, most);
            const end r = i < 100 ? witness(st, ph, n) : play(st, ph, n);
            cases++, ok += r.kind == REST && !r.met && (r.state & LOW) == target;
        }
        for (unsigned j = ticks = 0; k == 0 && j < n; j++) ticks += ph[j].len;
        if (k == 0) printf("farthest %ux%u pulses %u ticks %u\n", W, H, n, ticks);
    }
    printf("chosen %ux%u targets 16 cases %llu at-the-chosen-state %llu\n", W, H, cases, ok);
    told_runtime("chosen");

    ok = cases = 0;
    for (unsigned first = 1; first + 1 < S; first++) {
        const uint64_t below = (1ull << first) - 1;
        n = rule(ph, first, 0, 0);
        for (unsigned long long i = 0; i < some; i++) {
            const uint64_t st = start(i, most);
            const end r = i < 100 ? witness(st, ph, n) : play(st, ph, n);
            cases++, ok += r.kind == REST && !r.met && (r.state & LOW & ~below) == (home & ~below) && (r.state & below) == (st & below);
        }
    }
    printf("part %ux%u cases %llu upper-sites-reset-and-lower-sites-as-they-were %llu\n", W, H, cases, ok);
    told_runtime("part");

    ok = cases = 0;
    const unsigned long long round = LOW + 1, upto = round + 2 < 40 ? round + 2 : 40;
    for (unsigned long long m = 0; m <= upto; m++) {
        n = count_on(ph, rule(ph, 0, 0, 0), (unsigned)m);
        for (unsigned long long i = 0; i < some; i++) {
            const uint64_t st = start(i, most);
            const end r = i < 20 ? witness(st, ph, n) : play(st, ph, n);
            cases++, ok += r.kind == REST && !r.met && (r.state & LOW) == counted(m);
        }
    }
    printf("count %ux%u pulses-after 0..%llu cases %llu reads-as-a-bare-line-counts %llu\n", W, H, upto, cases, ok);
    told_runtime("count");

    ok = cases = 0;
    for (unsigned m = 0; m <= 8; m++) {
        n = count_on(ph, rule(ph, 0, 0, 0), 5);
        n = count_on(ph, n + rule(ph + n, 0, 0, 0), m);
        for (unsigned long long i = 0; i < some; i++) {
            const uint64_t st = start(i, most);
            const end r = i < 20 ? witness(st, ph, n) : play(st, ph, n);
            cases++, ok += r.kind == REST && !r.met && (r.state & LOW) == counted(m);
        }
    }
    printf("again %ux%u reset-5-pulses-reset-then 0..8 cases %llu reads-as-after-one-reset %llu\n", W, H, cases, ok);
    told_runtime("again");
    return 0;
}

/* One pulse with nw standing wires, as a program of one phase long enough to hold it, through the runtime or in words. */
static void one_pulse(uint64_t st, unsigned p, const wire *w, unsigned nw, unsigned long long *whole_kinds, unsigned long long *kinds) {
    phase ph = {p, 0, nw, {w[0], w[1]}};
    const end whole = run(st, &ph);
    ph.len = whole.kind == FOREVER ? 64 : whole.ticks + 2;
    whole_kinds[whole.kind]++, kinds[witness(st, &ph, 1).kind]++;
}
static int pulse(unsigned nw, unsigned long long n, int with_rule) {
    static phase ph[MAXPHASE];
    unsigned long long whole[4] = {0}, kinds[4] = {0};
    wire w[2] = {{0, 0, 1}, {0, 0, 1}};
    if (!n)
        for (uint64_t st = 0; st <= ALL; st++) for (unsigned i = 0; i < PORTS; i++) for (w[0].src = 0; w[0].src < S; w[0].src++) for (unsigned j = 0; j < PORTS; j++)
            for (w[0].d = 1; w[0].d <= W + H; w[0].d++) w[0].dest = port[j], one_pulse(st, port[i], w, 1, whole, kinds);
    for (unsigned long long k = 0; S <= 9 && k < n; k++) {
        const unsigned many = nw ? nw : 1 + (PORTS > 1 && (k & 1)), a = (unsigned)(draw() % PORTS), b = many == 2 ? (a + 1 + (unsigned)(draw() % (PORTS - 1))) % PORTS : a;
        w[0] = (wire){(unsigned)(draw() % S), port[a], 1 + (unsigned)(draw() % (W + H))}, w[1] = (wire){(unsigned)(draw() % S), port[b], 1 + (unsigned)(draw() % (W + H))};
        one_pulse(draw() & ALL, port[draw() % PORTS], w, many, whole, kinds);
    }
    for (unsigned long long k = 0; with_rule && k < n; k++) {
        const unsigned what = (unsigned)(draw() % 4), m = (unsigned)(draw() % 9);
        unsigned len = rule(ph, what == 1 ? 1 + (unsigned)(draw() % (S - 2)) : 0, what == 2, draw() & LOW);
        if (what == 3) len = count_on(ph, len, m);
        kinds[witness(draw() & ALL, ph, len).kind]++;
    }
    if (!DUMP) printf("pulse %ux%u wires %u %s cases %llu whole-rest %llu whole-forever %llu whole-refused %llu as-a-program-rest %llu pending %llu refused %llu runtime-programs %llu agree %llu longer-than-640-ticks %llu not-built-otherwise %llu\n",
                      W, H, nw, n ? "drawn" : "every", whole[REST] + whole[FOREVER] + whole[REFUSED], whole[REST], whole[FOREVER], whole[REFUSED], kinds[REST], kinds[PENDING], kinds[REFUSED],
                      RUN.ran, RUN.agree, RUN.toolong, RUN.unbuilt);
    return 0;
}

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "";
    const int ok = argc == 4 + (!strcmp(mode, "pulse") ? 2 : !strcmp(mode, "dump")) && !shape(argv[argc == 6 ? 3 : 2], argv[argc == 6 ? 4 : 3]);
    int rc = 2;
    node = malloc(CAP * sizeof *node), parent = malloc(CAP * sizeof *parent), table = malloc(4 * CAP * sizeof *table), via = malloc(CAP * sizeof *via), depth = malloc(CAP * sizeof *depth);
    if (!node || !parent || !table || !via || !depth || sg_open(&RT[NRT++], SG_SCALAR)) return 1;
#ifdef __aarch64__
    if (sg_open(&RT[NRT++], SG_NEON)) return 1;
#endif
    if (ok && !strcmp(mode, "bare") && S <= 12) rc = bare();
    else if (ok && !strcmp(mode, "one") && S <= 9) rc = sweep(1, 0);
    else if (ok && !strcmp(mode, "two") && S <= 6 && S > 1) rc = sweep(2, 0);
    else if (ok && !strcmp(mode, "lift") && S <= 6) rc = sweep(1, 1);
    else if (ok && !strcmp(mode, "move") && S <= 9) rc = move();
    else if (ok && !strcmp(mode, "line") && (W == 1 || H == 1) && S >= 2) rc = line();
    else if (ok && !strcmp(mode, "pulse") && S <= 9 && atoi(argv[2]) >= 1 && atoi(argv[2]) <= 2 && (atoi(argv[2]) == 1 || PORTS > 1)) rc = pulse((unsigned)atoi(argv[2]), strtoull(argv[5], NULL, 10), 0);
    else if (ok && !strcmp(mode, "dump") && (S <= 9 || W == 1 || H == 1)) DUMP = 1, rc = pulse(0, strtoull(argv[4], NULL, 10), (W == 1 || H == 1) && S >= 3);
    else fprintf(stderr, "usage: reset bare|one|two|lift|move|line W H | reset pulse K W H N | reset dump W H N\n");
    for (unsigned b = 0; b < NRT; b++) sg_close(RT[b]);
    free(node), free(parent), free(table), free(via), free(depth);
    return rc;
}
