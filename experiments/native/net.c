/* For journal/native_net.md, native_work.md, native_contract.md, native_interface.md, native_count.md, native_flip.md, native_fallback.md, native_search.md, native_starts.md and native_cut.md: a net laid out and run
 * with nothing refused.
 *
 *   net FILE              lay the net out, run it on the runtime, and say what happened
 *   net --line FILE       the same, as one line for a script
 *   net --shake N FILE    the same, and then N more runs, each with a drawn choice of the maybe pulses and drawn switches in the bare grids
 *   net --every FILE      the same, and then one more run for every choice of the maybe pulses, 16 of them at most, the switches as built
 *   net --starts FILE     the same, and then a run from every start: every setting of the switches of the bare grids with every choice of
 *                         the maybe pulses, 16 switches and maybe pulses at most
 *   net --dump FILE       the whole run as one program in words, for layout.py
 *
 * The lines of a net ("#" starts a comment):
 *   ticks T                              the length of the run, at most 65,536; if not given, 640, or 640 past the last input if that is later
 *   grid NAME W H [start HEX]            a bare grid, 1, 2, 3 or 6 wide
 *   column NAME H [start HEX]            a grid 1 wide
 *   counter NAME N [from K]              a counter to N: NAME.in takes pulses, NAME.carry is active on every Nth; it starts at 0, or at K
 *   clock NAME P                         a site wired to itself: once a pulse is put in at NAME.in it is active every P ticks
 *   share NAME P Q                       NAME.in takes pulses, NAME.out is active on P of every Q, never a whole pulse out
 *   governor NAME H P                    a store of H switches let out one pulse every P ticks: NAME.in on ticks all even or all odd, NAME.out
 *   wire FROM -> TO [delay D]            whenever FROM is active a pulse is put in at TO; the tool chooses the delay unless one is given
 *   input TO at T [[every S] times K]    K pulses put in at TO from tick T, S ticks apart; without S, as close as the part takes them
 *   maybe TO at T [[every S] times K]    the same, but each pulse may come or not: the timetable must hold either way
 *   reset NAME at T                      a bare column or row: from tick T, every site but the far end is brought to 0 (a row: to 1)
 *   flip NAME at T                       every switch of the part turned over at tick T. This is done from outside, between two programs,
 *                                        so nothing may be on its way then; a counter that is flipped is laid out without its contract
 * A place is NAME.K for site K (numbered from the south-west, east along each row), or NAME.in, NAME.out, NAME.top, NAME.carry.
 *
 * It exits 0 if the net ran, 1 if it could not be laid out, 2 if the file could not be read as a net, 3 if a run went wrong.
 *
 * The phase of a pulse is its tick less its column and row. It keeps it while it is in a grid, and two pulses in one grid can share a
 * site and tick only with the same phase. The tool works out every tick each wire could deliver on, from the inputs alone, and chooses
 * delays so that no two pulses that could be put into one grid have the same phase. It writes a link only where one could be needed.
 * A timetable found so is safe whatever the switches hold and whichever pulses come. Where there is none, the tool runs the net from
 * its start with one choice of delays after another, the short delays first and every choice where they are few enough. A choice
 * will do if nothing collides and every flip comes with nothing on its way; it does well if the run can also be cut into programs
 * and ends with no pulse inside a grid. The tool keeps the choice that does best, and of those the one with the most rest before a
 * flip: that timetable is safe from this start and with these inputs only. Where the starts are few enough it then runs every one with those delays. A start is a setting of the switches
 * of the bare grids with a choice of the maybe pulses; a counter, a share, a governor and a clock start as they are written, and no
 * other start of theirs is run. If every start is safe and can be cut into programs, and one layout can hold the links of them all,
 * the timetable is safe whatever the switches of the bare grids hold and whichever pulses come, found by running each; if not, the
 * tool says how many starts are.
 *
 * A governor's contract is its interface. What it takes: pulses at NAME.in on ticks all even or all odd, never one that would reach
 * its gate as a lap comes home, never more held than its store counts. What it gives: each pulse out once, the first H + 1 ticks after
 * it went in, each later one a period after the one before or H + 1 after it went in, whichever is later. The tool tries every choice
 * of the pulses that may or may not come. An input is sure to come; a maybe, or a pulse a wire brings, is not.
 *
 * A counter and a share count, and that is part of their contracts. A counter to N gives a carry for every Nth pulse in and no other,
 * and a share its outputs for pulses a known number apart at least; the pulses in are a gap apart; so two carries, or two outputs,
 * closer than that many gaps are never both there, and none comes before the pulses it takes to bring the first have had time to go in.
 *
 * A run longer than one program of the runtime is cut where no pulse is inside any grid: the runtime takes no program that ends with
 * one inside. The switches the runtime ends one program with start the next, and a wire's pulse that is on its way across the cut is
 * driven into the next program. So a start that has a pulse inside a grid at every tick of some 640, or at the end of the run, cannot
 * be run. The first way cuts where no pulse could be inside a grid whatever the switches hold, if the end of the run is such a place
 * too: then every start is cut in the same places and ends at rest, and the programs of two starts differ only in the pulses put in,
 * those that may or may not come and those a wire has on its way across a cut. Where there are no such places it cuts the run from
 * the net's own start where that is at rest, and says so; if the starts are few enough it runs each one first and says how many can
 * be cut and end at rest. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXP = 32, MAXS = 64, MAXW = 250, MAXIN = 256, MAXFL = 32, MAXWORD = 16, MAXT = 65536, MAXD = 64, PH = MAXT + 2 * MAXS, MAXEV = 1 << 24, BUDGET = 2000000, RUNS = MAXD * MAXD * MAXD,
       /* the kinds of clash from ODD on are a governor's contract */
       GRID = 0, COUNTER = 1, CLOCK = 2, INNER = 3, SHARE = 0, GOVERNOR = 1, REST = 0, REFUSED = 1, PENDING = 2, PHASE = 0, SAME = 1, CLOSE = 2, FULL = 3, UNREST = 4, ODD = 5, GATE = 6, OVER = 7, LONG = 8, MOSTHELD = 1023, MOSTWORK = 1 << 26, MOSTMAYBE = 16, MOSTSTARTS = 16,
       /* what running every start came to: not done; some will not do; all do, but their links clash, or are too many to cut; all do */
       UNTRIED = 0, SOME = 1, NO_LAYOUT = 2, NO_ROOM = 3, ALL = 4 };
_Static_assert(MAXWORD <= 16, "GOT has a bit for each share or governor");
/* bound: under a contract, with head the grid its pulses go into; settle and when are that contract, and once has a bit for each site
 * that no one pulse makes active twice. rare: for the grid a counter's carry or a share's output is on, the least number of pulses in
 * from one of them to the next; lead is which pulse in brings the first, counted from 1, and carry is that site. gov: the grid a governor under contract takes its pulses in, and which governor, counted from 1. */
typedef struct { char name[32]; int kind; unsigned w, h, n, base, entry, carry, settle, gap, head, bound, gov, rare, lead; unsigned long count_to, from; uint64_t start, once, when[MAXS]; } part;
/* inside: 1 the own wire of a part under contract, 2 a clock's, 3 the own wire of a part with no contract, or a reset's. only: for a single link, the tick of its source and one more. */
typedef struct { unsigned sp, ss, dp, ds, d, want, fixed, line, inside, only; } wire;
/* nth: for a maybe, how many maybe pulses the lines before it have. */
typedef struct { unsigned p, s, first, count, spacing, line, maybe, nth; } input;
typedef struct { unsigned p, t, line; } turn;
/* hold: for a governor under contract, the most pulses that may be in it and not yet out when one more goes in. */
typedef struct { char name[24]; int kind; unsigned long a, b; unsigned ip, is, op, os, hold; } word;
static part P[MAXP];
static wire W[MAXW];
static input IN[MAXIN];
static turn FL[MAXFL];
static word WD[MAXWORD];
static unsigned NP, NW, NI, NFL, NWD, T = 640, TSET, LINE, SINGLE;
static uint64_t START[MAXP], SHAKE, CHOICE;
static int EVERY;
static const char *FILE_NAME;

static int fail(const char *what, const char *more) {
    fprintf(stderr, "%s:%u: %s%s%s\n", FILE_NAME, LINE, what, more ? ": " : "", more ? more : "");
    return 2;
}
static inline unsigned diag(const part *p, unsigned s) { return s % p->w + s / p->w; }
/* The most ticks a pulse put in at site s can still be in the grid after. */
static inline unsigned longest(const part *p, unsigned s) { return p->w + p->h - 2 - diag(p, s); }
static inline uint64_t all_of(const part *p) { return p->n < 64 ? (1ull << p->n) - 1 : ~0ull; }
static uint64_t mix(uint64_t z) { z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9ull, z = (z ^ z >> 27) * 0x94d049bb133111ebull; return z ^ z >> 31; }
/* Whether pulse k of input i comes in this run. A sure pulse always does. A maybe does in the first run; in a shaken run a drawn half
 * of them do; in a run of every choice, the ones the choice names. */
static inline int came(unsigned i, unsigned k) {
    if (!IN[i].maybe) return 1;
    if (EVERY) return (int)(CHOICE >> (IN[i].nth + k) & 1);
    return !SHAKE || mix(SHAKE * 0x9e3779b97f4a7c15ull + i * 1000003ull + k) >> 17 & 1;
}
static inline int pulse_at(unsigned i, unsigned t) {
    return t >= IN[i].first && (t - IN[i].first) % IN[i].spacing == 0 && (t - IN[i].first) / IN[i].spacing < IN[i].count && came(i, (t - IN[i].first) / IN[i].spacing);
}

/* Pulses one at a time with no clock: each wire's pulse put in after the pulse that set it off. 0 if it does not come to rest. */
typedef struct { uint64_t state[MAXP]; uint32_t exits[MAXP][MAXS + 1], visits[MAXP][MAXS]; } tally;
static uint8_t QUEUE[1 << 20][2];
static int settle(tally *r, unsigned count) {
    unsigned head = 0, tail = count;
    while (head < tail) {
        const unsigned p = QUEUE[head][0];
        const part *g = &P[p];
        unsigned x = QUEUE[head][1] % g->w, y = QUEUE[head][1] / g->w;
        head++;
        for (;;) {
            const unsigned s = y * g->w + x, b = (unsigned)(r->state[p] >> s & 1);
            for (unsigned i = 0; i < NW; i++)
                if (W[i].sp == p && W[i].ss == s) { if (tail == 1 << 20) return 0; QUEUE[tail][0] = (uint8_t)W[i].dp, QUEUE[tail++][1] = (uint8_t)W[i].ds; }
            r->state[p] ^= 1ull << s, r->visits[p][s]++;
            if (b) { if (x + 1 < g->w) x++; else { r->exits[p][g->w + y]++; break; } }
            else { if (y + 1 < g->h) y++; else { r->exits[p][x]++; break; } }
        }
    }
    return 1;
}

/* Reading the net. */
static int add_part(const char *name, int kind, unsigned w, unsigned h, uint64_t start) {
    if (NP == MAXP) return fail("more than 32 grids", NULL);
    if (strlen(name) > 23 || strchr(name, '.')) return fail("a name is at most 23 letters with no dot", name);
    for (unsigned i = 0; i < NP; i++) if (!strcmp(P[i].name, name)) return fail("this name is already used", name);
    for (unsigned i = 0; i < NWD; i++) if (!strcmp(WD[i].name, name)) return fail("this name is already used", name);
    if (!(w == 1 || w == 2 || w == 3 || w == 6) || !h) return fail("a grid is 1, 2, 3 or 6 wide and at least 1 tall", NULL);
    if (w * h > MAXS) return fail("a part is at most 64 sites", name);
    part *p = &P[NP];
    memset(p, 0, sizeof *p);
    strcpy(p->name, name), p->kind = kind, p->w = w, p->h = h, p->n = w * h, p->base = NP ? P[NP - 1].base + P[NP - 1].n : 0, p->start = start, p->gap = 1, p->head = NP;
    if (p->base + p->n > SG_SITES) return fail("the runtime holds 384 sites", NULL);
    if (p->n < 64 && start >> p->n) return fail("the start has more switches than the grid", name);
    NP++;
    return 0;
}
static int add_wire(unsigned sp, unsigned ss, unsigned dp, unsigned ds, unsigned want, unsigned fixed) {
    if (NW == MAXW) return fail("more than 250 wires", NULL);
    if (ds % P[dp].w && ds / P[dp].w) return fail("a wire ends at a port: a site of the west column or the south row", NULL);
    if (!want || want > MAXD) return fail("a delay is from 1 to 64", NULL);
    W[NW++] = (wire){sp, ss, dp, ds, want, want, fixed, LINE, 0, 0};
    return 0;
}
/* A counter's contract, measured here and not assumed: alone, from all switches at 0, one pulse to start it and then twice its number,
 * each left to come to rest. Nothing may be refused, the carry must come on every Nth pulse and no other, and the start must come
 * back. It gives the longest any pulse takes, and for every site the ticks after a pulse on which it can be active. */
static int contract(unsigned p) {
    part *g = &P[p];
    uint64_t st = 0, first = 0;
    g->once = ~0ull;
    for (unsigned long k = 0; k <= 2 * g->count_to; k++) {
        uint64_t due[64 + MAXD + 1] = {0}, pend = 0, seen = 0;
        unsigned last = 0, carries = 0;
        due[0] = 1ull << g->entry;
        for (unsigned t = 0; t <= last || pend; t++) {
            if (t >= 64 || due[t] & pend) return fail("this counter's design fails alone", g->name);
            const uint64_t here = pend | due[t];
            pend = 0;
            for (uint64_t u = here; u; u &= u - 1) {
                const unsigned s = (unsigned)__builtin_ctzll(u);
                g->when[s] |= 1ull << t;
                if (!(st >> s & 1) && s + 1 < g->n) pend |= 1ull << (s + 1);
                for (unsigned i = 0; i < NW; i++) {
                    if (W[i].sp != p || W[i].ss != s) continue;
                    if (due[t + W[i].d] >> W[i].ds & 1) return fail("this counter's design fails alone", g->name);
                    due[t + W[i].d] |= 1ull << W[i].ds;
                    if (t + W[i].d > last) last = t + W[i].d;
                }
            }
            carries += (unsigned)(here >> g->carry & 1), st ^= here, g->once &= ~(here & seen), seen |= here;
            if (t > g->settle) g->settle = t;
        }
        if (k == g->from) g->start = st;
        if (!k) first = st;
        if (k && carries != (k % g->count_to ? 0u : 1u)) return fail("this counter's carry does not come on every Nth pulse and no other", g->name);
    }
    if (st != first) return fail("this counter does not come back to its start", g->name);
    g->gap = g->settle + 1, g->bound = 1, g->rare = (unsigned)g->count_to, g->lead = (unsigned)(g->count_to - g->from % g->count_to);
    return 0;
}
/* The any-wire rule of journal/native_modulus.md, with one more site on top to be the carry, started one pulse on. Its own wires keep
 * the delays of that rule, which its contract is measured with. */
static int add_counter(const char *name, unsigned long n, unsigned long from) {
    unsigned v = 0, digits = 0, e = 1;
    if (n < 2 || n > 65536) return fail("a counter counts to at least 2 and at most 65,536", NULL);
    while (!(n >> v & 1)) v++;
    const unsigned long odd = n >> v;
    while (odd >> digits) digits++;
    const unsigned long gap = (1ul << digits) - 1 - odd;
    while (gap >> e & 1) e++;
    const unsigned h = odd == 1 ? v : digits + e + v, p = NP;
    if (h + 1 > MAXS) return fail("this counter is more than 64 sites", name);
    if (add_part(name, COUNTER, 1, h + 1, 0)) return 2;
    P[p].count_to = n, P[p].from = from, P[p].carry = h, P[p].entry = odd == 1 ? 0 : e;
    const unsigned before = NW;
    if (odd != 1) {
        if (add_wire(p, digits, p, 0, 1, 1)) return 2;
        for (unsigned j = 1; j < digits; j++) if (gap >> j & 1) if (add_wire(p, 0, p, j, j == 1 ? 2 : 1, 1)) return 2;
    }
    for (unsigned i = before; i < NW; i++) W[i].inside = 1;
    return contract(p);
}
static int add_word(const char *name, int kind, unsigned long a, unsigned long b) {
    if (NWD == MAXWORD) return fail("more than 16 shares and governors", NULL);
    if (strlen(name) > 19 || strchr(name, '.') || strchr(name, '~')) return fail("this name is at most 19 letters with no dot", name);
    memset(&WD[NWD], 0, sizeof WD[NWD]);
    strcpy(WD[NWD].name, name), WD[NWD].kind = kind, WD[NWD].a = a, WD[NWD].b = b;
    return 0;
}
/* One pulse into a word alone, with no clock, from the switches given: how often the place watched was active. */
static unsigned long one_pulse(tally *r, unsigned p, unsigned s, unsigned wp, unsigned ws) {
    const uint32_t before = r->visits[wp][ws];
    QUEUE[0][0] = (uint8_t)p, QUEUE[0][1] = (uint8_t)s;
    return settle(r, 1) ? r->visits[wp][ws] - before : ~0ul;
}
/* A contract for a word of grids first to last, its pulses going in at site 0 of the first: alone, on a clock, one pulse from each of
 * the states it passes through. 1 if nothing is refused, no two pulses meet, every pulse is over within 63 ticks and the switches
 * come back; it then has the longest a pulse takes and the ticks after a pulse on which each site can be active. */
static int measure(unsigned first, unsigned last, unsigned long pulses) {
    enum { MOST = 4 };
    static uint64_t when[MOST][MAXS];
    uint64_t st[MOST], once[MOST] = {~0ull, ~0ull, ~0ull, ~0ull};
    unsigned settle = 0;
    const unsigned grids = last - first + 1;
    memset(when, 0, sizeof when);
    for (unsigned g = 0; g < grids; g++) st[g] = P[first + g].start;
    for (unsigned long k = 0; k < pulses; k++) {
        uint64_t due[MOST][64 + MAXD + 1] = {{0}}, pend[MOST] = {0}, seen[MOST] = {0};
        unsigned until = 0, moving = 0;
        due[0][0] = 1;
        for (unsigned t = 0; t <= until || moving; t++) {
            if (t >= 64) return 0;
            moving = 0;
            for (unsigned g = 0; g < grids; g++) if (due[g][t] & pend[g]) return 0;
            for (unsigned g = 0; g < grids; g++) {
                const part *p = &P[first + g];
                const uint64_t here = pend[g] | due[g][t];
                uint64_t next = 0;
                for (uint64_t u = here; u; u &= u - 1) {
                    const unsigned s = (unsigned)__builtin_ctzll(u), x = s % p->w, y = s / p->w;
                    unsigned to = p->n;
                    when[g][s] |= 1ull << t;
                    if (st[g] >> s & 1) { if (x + 1 < p->w) to = s + 1; }
                    else if (y + 1 < p->h) to = s + p->w;
                    if (to < p->n) { if (next >> to & 1) return 0; next |= 1ull << to; }
                    for (unsigned i = 0; i < NW; i++) {
                        if (W[i].sp != first + g || W[i].ss != s) continue;
                        if (due[W[i].dp - first][t + W[i].d] >> W[i].ds & 1) return 0;
                        due[W[i].dp - first][t + W[i].d] |= 1ull << W[i].ds;
                        if (t + W[i].d > until) until = t + W[i].d;
                    }
                }
                st[g] ^= here, pend[g] = next, moving |= next != 0, once[g] &= ~(here & seen[g]), seen[g] |= here;
            }
            if (t > settle) settle = t;
        }
    }
    for (unsigned g = 0; g < grids; g++) if (st[g] != P[first + g].start) return 0;
    for (unsigned g = 0; g < grids; g++) memcpy(P[first + g].when, when[g], sizeof when[g]), P[first + g].once = once[g], P[first + g].head = first, P[first + g].bound = 1;
    P[first].settle = settle;
    return 1;
}
/* The even rule of journal/native_anyshare.md: an entry site, an accumulator, and a hub where P and the amount put back share a digit.
 * It is started past its warm-up, and tried alone, a pulse at a time, before it is let into the net. */
static int add_share(const char *name, unsigned long p, unsigned long q) {
    static tally r;
    char inner[32];
    unsigned t = 0;
    if (q < 2 || q > 16384 || !p || p >= q) return fail("a share is P of every Q, with Q from 2 to 16,384 and P from 1 to Q - 1", NULL);
    while ((1ul << t) < q) t++;
    const unsigned long back = (1ul << t) - q, both = p & back;
    const unsigned first = NW, in = NP, acc = NP + 1, hub = NP + 2, line = LINE;
    if (add_word(name, SHARE, p, q) || add_part(name, INNER, 1, 1, 0)) return 2;
    snprintf(inner, sizeof inner, "%s~acc", name);
    if (add_part(inner, INNER, 1, t + 1, 0)) return 2;
    snprintf(inner, sizeof inner, "%s~hub", name);
    if (both && add_part(inner, INNER, 1, 3, 0)) return 2;
    for (unsigned j = 0; j < t; j++) {
        if (p >> j & 1 && !(both >> j & 1) && add_wire(in, 0, acc, j, 2, 1)) return 2;
        if (back >> j & 1 && !(both >> j & 1) && add_wire(acc, t, acc, j, t, 1)) return 2;
        if (both >> j & 1 && add_wire(hub, 2, acc, j, 1, 1)) return 2;
    }
    if (both && (add_wire(in, 0, hub, 2, 1, 1) || add_wire(acc, t, hub, 1, 2 * t - 2, 1) || add_wire(hub, 1, hub, 0, 1, 1))) return 2;
    for (unsigned i = first; i < NW; i++) W[i].inside = 3;
    WD[NWD].ip = in, WD[NWD].is = 0, WD[NWD].op = acc, WD[NWD].os = t, P[in].gap = 4 * t + 6;
    const unsigned long warm = both ? ((1ul << t) + p - 1) / p + (both + p - 1) / p : (back + p - 1) / p;
    memset(&r, 0, sizeof r);
    for (unsigned long k = 0; k < warm; k++) if (one_pulse(&r, in, 0, acc, t) == ~0ul) return fail("this share's design fails alone", name);
    for (unsigned g = in; g < NP; g++) P[g].start = r.state[g];
    /* rare and lead, for the contract: the switches come back after 2 Q pulses, so the last output and the first are that far apart
     * too. A share that gave two outputs for one pulse would not count in this sense, and gets no rare. */
    unsigned long rare = q, lead = 0, twice = 0;
    for (unsigned long k = 1, out = 0, last = 0; k <= 2 * q; k++) {
        const unsigned long now = one_pulse(&r, in, 0, acc, t);
        if (now == ~0ul) return fail("this share's design fails alone", name);
        if (now > 1) twice = 1;
        if (now && last && k - last < rare) rare = k - last;
        if (now && !lead) lead = k;
        if (now) last = k;
        if (k == 2 * q && lead + 2 * q - last < rare) rare = lead + 2 * q - last;
        out += now;
        if (out * q + q <= k * p || out * q >= k * p + q || (k == 2 * q && out != 2 * p)) return fail("this share's design fails alone", name);
    }
    if (measure(in, NP - 1, 2 * q)) { for (unsigned i = first; i < NW; i++) W[i].inside = 1; P[acc].rare = twice ? 0 : (unsigned)rare, P[acc].lead = (unsigned)lead, P[acc].carry = t; }
    LINE = line, NWD++;
    return 0;
}
/* A governor, by the design rule of journal/native_governor.md. Its first grid is a column: Y, X, the store of h switches from GOV_IN
 * up, the gate, the output. Its second is a column of two, GOV_TOP its upper site. gov_b is the delay that keeps the step, the pulse X
 * sends into the store after each output, off the parity of the intake. After an output on tick o the sources of the governor's own
 * wires are active on no other tick but these: GOV_TOP on o + 1 and o + 3, and GOV_IN, by the step, on o + gov_step. */
enum { GOV_IN = 2, GOV_TOP = 1, GOV_TOP_ONCE = 1, GOV_TOP_TWICE = 3 };
static inline unsigned gov_gate(unsigned h) { return h + 2; }
static inline unsigned gov_out(unsigned h) { return h + 3; }
static inline unsigned gov_b(unsigned h) { return h % 2 ? 1 : 2; }
static inline unsigned gov_step(unsigned h) { return gov_b(h) + 2; }
/* What a governor's interface promises, as journal/native_governor.md has it. Pulses in at ticks in[0], in[1], and on: the first is out
 * h + 1 ticks after it went in, and each later one a period after the one before or h + 1 after it went in, whichever is later. If
 * those two are the same tick the pulse reaches the gate as a lap comes home, and nothing is promised: 0. */
static int promised(unsigned h, unsigned period, const unsigned *in, unsigned n, unsigned long *out) {
    for (unsigned k = 0; k < n; k++) {
        const unsigned long own = (unsigned long)in[k] + h + 1, lap = k ? out[k - 1] + period : 0;
        if (k && own == lap) return 0;
        out[k] = k && lap > own ? lap : own;
    }
    return 1;
}
/* After the n pulses already in in[], pulses 2 ticks apart from tick from, for as long as none goes in with more than hold before it
 * not yet out: the governor filled to the limit its contract would give it, and no further. The number of pulses then. */
static unsigned fill(unsigned h, unsigned period, unsigned hold, unsigned from, unsigned *in, unsigned long *out, unsigned n) {
    for (unsigned gone = 0; n < 2 * MOSTHELD; n++, from += 2) {
        in[n] = from;
        if (!promised(h, period, in, n + 1, out)) break;
        while (gone < n && out[gone] <= from) gone++;
        if (n - gone > hold) break;
    }
    return n;
}
/* The governor of grids col and col + 1 alone, with its wires standing, given n pulses: 1 if nothing is refused, its output is active
 * on the ticks its interface promises and no other, and the sources of its wires are active only where the contract says they can be. */
static int alone(unsigned col, unsigned first, unsigned h, unsigned period, const unsigned *in, const unsigned long *out, unsigned n) {
    uint64_t st[2] = {P[col].start, P[col + 1].start}, pend[2] = {0, 0}, due[2][MAXD] = {{0}};
    unsigned ki = 0, ko = 0;
    unsigned long last = 0;
    for (unsigned long t = 0; t <= out[n - 1] + period + 1; t++) {
        uint64_t inj[2] = {due[0][t % MAXD], due[1][t % MAXD]};
        const int pulse = ki < n && in[ki] == t;
        due[0][t % MAXD] = due[1][t % MAXD] = 0;
        if (pulse) { if (inj[0] >> GOV_IN & 1) return 0; inj[0] |= 1ull << GOV_IN, ki++; }
        if (inj[0] & pend[0] || inj[1] & pend[1]) return 0;
        for (unsigned g = 0; g < 2; g++) {
            const uint64_t here = pend[g] | inj[g];
            uint64_t next = 0;
            for (uint64_t u = here; u; u &= u - 1) {
                const unsigned s = (unsigned)__builtin_ctzll(u);
                if (!g && s == gov_out(h)) { if (ko == n || out[ko] != t) return 0; ko++, last = t; }
                if (g && s == GOV_TOP && !(ko && (t == last + GOV_TOP_ONCE || t == last + GOV_TOP_TWICE))) return 0;
                if (!g && s == GOV_IN && !pulse && !(ko && t == last + gov_step(h))) return 0;
                if (!(st[g] >> s & 1) && s + 1 < P[col + g].n) next |= 1ull << (s + 1);
                for (unsigned i = first; i < NW; i++) {
                    if (W[i].sp != col + g || W[i].ss != s) continue;
                    uint64_t *slot = &due[W[i].dp - col][(t + W[i].d) % MAXD];
                    if (*slot >> W[i].ds & 1) return 0;
                    *slot |= 1ull << W[i].ds;
                }
            }
            st[g] ^= here, pend[g] = next;
        }
    }
    if (ko != n || pend[0] || pend[1]) return 0;
    for (unsigned k = 0; k < MAXD; k++) if (due[0][k] || due[1][k]) return 0;
    return 1;
}
/* The design rule of journal/native_governor.md. The governor is tried alone before it is let into the net: filled to the limit of its
 * contract as fast as it takes pulses, from rest and again one output on. If it does as its interface promises both times, the
 * interface is its contract. A store of 10 or more counts past MOSTHELD; its contract stops there, so that the trial stays short. */
static int add_governor(const char *name, unsigned long h, unsigned long period) {
    static unsigned in[2 * MOSTHELD + 1];
    static unsigned long gives[2 * MOSTHELD + 1];
    char inner[32];
    if (h < 1 || period % 2 || period < 3 * h + 6 || period > MAXD) return fail("a governor has a store of 1 to 19 and a period that is even, at least 3 x store + 6 and at most 64", NULL);
    const unsigned first = NW, col = NP, two = NP + 1, out = gov_out((unsigned)h), b = gov_b((unsigned)h), hold = h < 10 ? (1u << h) - 1 : MOSTHELD;
    if (add_word(name, GOVERNOR, h, period) || add_part(name, INNER, 1, (unsigned)h + 4, 1)) return 2;
    snprintf(inner, sizeof inner, "%s~two", name);
    if (add_part(inner, INNER, 1, 2, 0)) return 2;
    if (add_wire(col, out, two, GOV_TOP, 1, 1) || add_wire(col, out, two, 0, 2, 1) || add_wire(col, out, col, 0, b + 4, 1)) return 2;
    for (unsigned j = 1; j < h; j++) if (add_wire(col, out, col, GOV_IN + j, b + 2 + 3 * j, 1)) return 2;
    if (add_wire(col, out, col, gov_gate((unsigned)h), (unsigned)period - 1, 1) || add_wire(two, GOV_TOP, col, 1, b, 1)) return 2;
    for (unsigned i = first; i < NW; i++) W[i].inside = 3;
    WD[NWD].ip = col, WD[NWD].is = GOV_IN, WD[NWD].op = col, WD[NWD].os = out, P[col].gap = 2;
    unsigned n = fill((unsigned)h, (unsigned)period, hold, 0, in, gives, 0);
    int kept = alone(col, first, (unsigned)h, (unsigned)period, in, gives, n);
    /* Again with one pulse through first, and the governor long at rest before the rest go in. */
    n = fill((unsigned)h, (unsigned)period, hold, 4 * (unsigned)period, in, gives, 1);
    kept = kept && alone(col, first, (unsigned)h, (unsigned)period, in, gives, n);
    if (kept) { for (unsigned i = first; i < NW; i++) W[i].inside = 1; P[col].gov = NWD + 1, WD[NWD].hold = hold; }
    NWD++;
    return 0;
}
static int place(char *text, unsigned *p, unsigned *s) {
    char *dot = strchr(text, '.'), *end;
    if (!dot) return fail("a place is NAME.SITE", text);
    *dot++ = 0;
    for (unsigned i = 0; i < NWD; i++)
        if (!strcmp(WD[i].name, text)) {
            if (!strcmp(dot, "in")) *p = WD[i].ip, *s = WD[i].is;
            else if (!strcmp(dot, "out")) *p = WD[i].op, *s = WD[i].os;
            else return fail("a share or a governor has .in and .out", dot);
            return 0;
        }
    for (*p = 0; *p < NP && strcmp(P[*p].name, text); ++*p) {}
    if (*p == NP || P[*p].kind == INNER) return fail("no part of this name", text);
    const part *g = &P[*p];
    if (!strcmp(dot, "in")) *s = g->entry;
    else if (!strcmp(dot, "top")) *s = g->n - 1;
    else if (!strcmp(dot, "carry")) { if (g->kind != COUNTER) return fail("only a counter has a carry", text); *s = g->carry; }
    else { *s = (unsigned)strtoul(dot, &end, 10); if (*end || end == dot || *s >= g->n) return fail("no such site in this part", dot); }
    return 0;
}
static int number(const char *text, unsigned long lo, unsigned long hi, unsigned long *out) {
    char *end;
    if (!text) return fail("a number is missing", NULL);
    *out = strtoul(text, &end, 10);
    if (*end || end == text || *out < lo || *out > hi) return fail("not a number in range", text);
    return 0;
}
static int a_part(const char *name, unsigned *p) {
    for (*p = 0; *p < NP && strcmp(P[*p].name, name); ++*p) {}
    return *p == NP ? fail("no part of this name", name) : 0;
}
static int read_net(FILE *f) {
    char text[512], *w[12];
    for (LINE = 1; fgets(text, sizeof text, f); LINE++) {
        unsigned n = 0;
        unsigned long a, b, c;
        char *hash = strchr(text, '#');
        if (hash) *hash = 0;
        for (char *t = strtok(text, " \t\r\n"); t && n < 12; t = strtok(NULL, " \t\r\n")) w[n++] = t;
        if (!n) continue;
        for (unsigned k = n; k < 12; k++) w[k] = NULL;
        if (!strcmp(w[0], "ticks") && n == 2) { if (number(w[1], 2, MAXT, &a)) return 2; T = (unsigned)a, TSET = 1; }
        else if ((!strcmp(w[0], "grid") && (n == 4 || n == 6)) || (!strcmp(w[0], "column") && (n == 3 || n == 5))) {
            const int column = w[0][0] == 'c';
            uint64_t start = 0;
            if (column) a = 1; else if (number(w[2], 1, 6, &a)) return 2;
            if (number(w[column ? 2 : 3], 1, MAXS, &b)) return 2;
            if (n > 4 - (unsigned)column) {
                char *end;
                if (strcmp(w[n - 2], "start")) return fail("expected start", w[n - 2]);
                start = strtoull(w[n - 1], &end, 16);
                if (*end || end == w[n - 1]) return fail("a start is written in hexadecimal", w[n - 1]);
            }
            if (add_part(w[1], GRID, (unsigned)a, (unsigned)b, start)) return 2;
        } else if (!strcmp(w[0], "counter") && (n == 3 || (n == 5 && !strcmp(w[3], "from")))) {
            b = 0;
            if (number(w[2], 2, 65536, &a) || (n == 5 && number(w[4], 0, a - 1, &b)) || add_counter(w[1], a, b)) return 2;
        } else if (!strcmp(w[0], "clock") && n == 3) {
            if (number(w[2], 1, MAXD, &a) || add_part(w[1], CLOCK, 1, 1, 0) || add_wire(NP - 1, 0, NP - 1, 0, (unsigned)a, 1)) return 2;
            W[NW - 1].inside = 2;
        } else if (!strcmp(w[0], "share") && n == 4) { if (number(w[2], 1, 16384, &a) || number(w[3], 2, 16384, &b) || add_share(w[1], a, b)) return 2; }
        else if (!strcmp(w[0], "governor") && n == 4) { if (number(w[2], 0, MAXT, &a) || number(w[3], 0, MAXT, &b) || add_governor(w[1], a, b)) return 2; }
        else if (!strcmp(w[0], "wire") && (n == 4 || n == 6) && !strcmp(w[2], "->")) {
            unsigned sp, ss, dp, ds;
            a = 1;
            if (place(w[1], &sp, &ss) || place(w[3], &dp, &ds)) return 2;
            if (n == 6 && (strcmp(w[4], "delay") || number(w[5], 1, MAXD, &a))) return fail("expected delay D, from 1 to 64", NULL);
            if (P[dp].kind == COUNTER && ds != P[dp].entry) return fail("pulses go into a counter only at its .in", P[dp].name);
            if (P[dp].kind == INNER && strcmp(strchr(w[3], 0) + 1, "in")) return fail("pulses go into a share or a governor only at its .in", w[3]);
            if (add_wire(sp, ss, dp, ds, (unsigned)a, n == 6)) return 2;
        } else if ((!strcmp(w[0], "input") || !strcmp(w[0], "maybe")) && (n == 4 || n == 6 || n == 8) && !strcmp(w[2], "at")) {
            unsigned p, s;
            b = 1, c = 1;
            if (NI == MAXIN) return fail("more than 256 inputs", NULL);
            if (place(w[1], &p, &s) || number(w[3], 0, MAXT - 1, &a)) return 2;
            if (n == 8 && (strcmp(w[4], "every") || strcmp(w[6], "times") || number(w[5], 1, MAXT, &b) || number(w[7], 1, MAXT, &c))) return fail("expected every S times K", NULL);
            if (n == 6 && (strcmp(w[4], "times") || number(w[5], 1, MAXT, &c))) return fail("expected times K", NULL);
            if (n == 6) b = P[p].gap;
            if (s % P[p].w && s / P[p].w) return fail("a pulse is put in at a port: a site of the west column or the south row", NULL);
            if (P[p].kind == COUNTER && s != P[p].entry) return fail("pulses go into a counter only at its .in", P[p].name);
            if (P[p].kind == INNER && strcmp(strchr(w[1], 0) + 1, "in")) return fail("pulses go into a share or a governor only at its .in", w[1]);
            IN[NI++] = (input){p, s, (unsigned)a, (unsigned)c, (unsigned)b, LINE, w[0][0] == 'm', 0};
        } else if (!strcmp(w[0], "reset") && n == 4 && !strcmp(w[2], "at")) {
            unsigned p;
            if (a_part(w[1], &p) || number(w[3], 0, MAXT - 1, &a)) return 2;
            if (P[p].kind != GRID || (P[p].w != 1 && P[p].h != 1) || P[p].n < 2) return fail("a reset is for a bare column or row of at least 2 sites", w[1]);
            for (unsigned j = 0; j + 1 < P[p].n; a += P[p].n - j > 4 ? P[p].n - j : 4, j++) {
                if (NI == MAXIN) return fail("more than 256 inputs", NULL);
                if (a + 2 >= MAXT) return fail("the reset runs past the last tick there can be", NULL);
                IN[NI++] = (input){p, j, (unsigned)a, 1, 1, LINE, 0, 0};
                if (add_wire(p, j + 1, p, j, 1, 1)) return 2;
                W[NW - 1].inside = 3, W[NW - 1].only = (unsigned)a + 2, SINGLE = 1;
            }
        } else if (!strcmp(w[0], "flip") && n == 4 && !strcmp(w[2], "at")) {
            unsigned p;
            if (NFL == MAXFL) return fail("more than 32 flips", NULL);
            if (a_part(w[1], &p) || number(w[3], 2, MAXT - 2, &a)) return 2;
            if (P[p].kind == INNER) return fail("a share or a governor cannot be flipped", w[1]);
            FL[NFL++] = (turn){p, (unsigned)a, LINE};
            /* A flipped counter is not the counter its contract measured: it is laid out as the grid and wires it is made of. It keeps
             * its gap as the spacing of an input line that names none. */
            if (P[p].bound) {
                P[p].bound = 0, P[p].rare = 0;
                for (unsigned i = 0; i < NW; i++) if (W[i].sp == p && W[i].inside == 1) W[i].inside = 3;
            }
        } else return fail("not a line of a net", w[0]);
    }
    LINE = 0;
    if (!NP) return fail("the net has no parts", NULL);
    if (!TSET) {
        unsigned last = 0;
        for (unsigned i = 0; i < NI; i++) if (IN[i].first + (IN[i].count - 1) * (unsigned long)IN[i].spacing > last) last = IN[i].first + (IN[i].count - 1) * IN[i].spacing;
        for (unsigned i = 0; i < NFL; i++) if (FL[i].t > last) last = FL[i].t;
        if (last > 576) T = last + 640 < MAXT ? last + 640 : MAXT;
    }
    /* A flip is where one program ends and the next starts, and a program is 2 ticks at least. */
    for (unsigned i = 0; i < NFL; i++) {
        LINE = FL[i].line;
        if (FL[i].t + 2 > T) return fail("a flip comes 2 ticks or more before the end of the run", NULL);
        for (unsigned j = 0; j < i; j++) if (FL[i].t + 1 == FL[j].t || FL[j].t + 1 == FL[i].t) return fail("two flips are on one tick, or 2 ticks or more apart", NULL);
    }
    LINE = 0;
    return 0;
}

/* The check. Every tick on which each wire could deliver, from the inputs' ticks alone. A source is an input, or a wire numbered after
 * the inputs. In a grid no two pulses that could be put in may have the same phase. A counter or a share is taken at its contract:
 * pulses into it must be further apart than the longest any pulse takes, and its sites can be active only on the ticks its contract
 * gives. A governor is taken at its interface: see govern. */
static uint8_t NSRC[SG_SITES][MAXT], COULD[MAXW][MAXT];
static uint16_t FIRST[SG_SITES][MAXT];
static uint32_t ORIGIN[SG_SITES][MAXT];
static uint32_t OWNER[MAXP][PH];
static struct { uint8_t p, s; uint16_t t; } LOG[MAXEV];
static struct { uint8_t w; uint16_t t; } WLOG[MAXEV];
static unsigned NLOG, NWLOG;
typedef struct { unsigned a, b, p, t, other; int kind; } clash;
static clash CLASH;
/* For each governor under contract: the ticks a pulse could go in (1) or does go in whatever happens (2), the ticks an output could
 * come that have been passed on, the parity of its intake, counted from 1, its first tick, and whether its outputs are to be done again. */
static uint8_t GIN[MAXWORD][MAXT], GOUT[MAXWORD][MAXT];
/* For each grid a counter or a share takes its pulses in: one more than the first tick a pulse could be put in, or 0. REDO: a first
 * tick has moved back since the last spread. */
static unsigned EARLY[MAXP], REDO;
/* For each wire: one more than the first tick its source could be active with the delivery past the end of the run, or 0. */
static unsigned LATE[MAXW];
static unsigned GPAR[MAXWORD], GFIRST[MAXWORD], GDIRTY[MAXWORD];
/* For the grid a counter's carry or a share's output is on: the least number of ticks from one carry or output to another that comes
 * count pulses in after it. The pulses in are a gap apart at least, and a carry or output comes one of a few ticks after its pulse. */
static unsigned sooner(const part *g, unsigned count) {
    const uint64_t after = g->when[g->carry];
    return count * (P[g->head].settle + 1) - ((63 - (unsigned)__builtin_clzll(after)) - (unsigned)__builtin_ctzll(after));
}
/* Whether two pulses that one wire could put into one place, on ticks u and t, can never both come. They cannot where the wire's
 * source is under a contract that says so. No two outputs of a governor are less than its period apart. One pulse into a counter or
 * a share makes a site active once at most, so two ticks for the same pulse, numbered by origin, are one or the other. And a counter
 * or a share counts: from one carry or output to the next it takes rare pulses in, each a gap after the one before; see sooner. */
static int never_both(unsigned src, unsigned u, unsigned origin_u, unsigned t, unsigned origin_t) {
    if (src < NI || u == t) return 0;
    const wire *v = &W[src - NI];
    const part *from = &P[v->sp];
    const unsigned between = u > t ? u - t : t - u;
    if (from->gov && v->ss == WD[from->gov - 1].os) return between < WD[from->gov - 1].b;
    if (from->rare && v->ss == from->carry && between < sooner(from, from->rare)) return 1;
    return origin_u == origin_t && from->once >> v->ss & 1;
}
/* One more pulse that could be put in: by source src, set off by the pulse numbered origin. */
static int put(unsigned p, unsigned s, unsigned t, unsigned src, unsigned origin) {
    const part *g = &P[p];
    const unsigned ph = t + 2 * MAXS - diag(g, s), at = g->base + s;
    if (NLOG == MAXEV) { CLASH = (clash){src, src, p, t, t, FULL}; return 0; }
    if (g->gov) {
        const unsigned w = g->gov - 1;
        if (NSRC[at][t]) { CLASH = (clash){FIRST[at][t], src, p, t, t, SAME}; return 0; }
        if (GPAR[w] && GPAR[w] - 1 != (t & 1)) { CLASH = (clash){FIRST[at][GFIRST[w]], src, p, t, GFIRST[w], ODD}; return 0; }
        if (!GPAR[w]) GPAR[w] = 1 + (t & 1), GFIRST[w] = t;
        GIN[w][t] = src < NI && !IN[src].maybe ? 2 : 1, GDIRTY[w] = 1;
    } else if (g->bound) {
        for (unsigned u = t > g->settle ? t - g->settle : 0; u <= t + g->settle && u < T; u++)
            if (NSRC[at][u]) {
                if (FIRST[at][u] == src && never_both(src, u, ORIGIN[at][u], t, origin)) continue;
                CLASH = (clash){FIRST[at][u], src, p, t, u, u == t ? SAME : CLOSE};
                return 0;
            }
    } else {
        if (NSRC[at][t]) { CLASH = (clash){FIRST[at][t], src, p, t, t, SAME}; return 0; }
        if (OWNER[p][ph]) { const unsigned was = OWNER[p][ph] - 1; CLASH = (clash){FIRST[g->base + was / MAXT][was % MAXT], src, p, t, was % MAXT, PHASE}; return 0; }
        OWNER[p][ph] = s * MAXT + t + 1;
    }
    if (g->bound && (!EARLY[p] || t + 1 < EARLY[p])) EARLY[p] = t + 1, REDO = 1;
    NSRC[at][t] = 1, FIRST[at][t] = (uint16_t)src, ORIGIN[at][t] = origin;
    LOG[NLOG].p = (uint8_t)p, LOG[NLOG].s = (uint8_t)s, LOG[NLOG].t = (uint16_t)t, NLOG++;
    return 1;
}
static int deliver(unsigned i, unsigned at, unsigned origin) {
    if (W[i].only && W[i].only - 1 + W[i].d != at) return 1;
    if (at >= T) { if (!LATE[i] || at - W[i].d + 1 < LATE[i]) LATE[i] = at - W[i].d + 1; return 1; }
    if (COULD[i][at]) return 1;
    if (NWLOG == MAXEV) { CLASH = (clash){NI + i, NI + i, W[i].dp, at, at, FULL}; return 0; }
    COULD[i][at] = 1, WLOG[NWLOG].w = (uint8_t)i, WLOG[NWLOG].t = (uint16_t)at, NWLOG++;
    return W[i].inside == 1 || put(W[i].dp, W[i].ds, at, NI + i, origin);
}
static void forget(void) {
    for (unsigned k = 0; k < NLOG; k++) {
        NSRC[P[LOG[k].p].base + LOG[k].s][LOG[k].t] = 0, OWNER[LOG[k].p][LOG[k].t + 2 * MAXS - diag(&P[LOG[k].p], LOG[k].s)] = 0;
        if (P[LOG[k].p].gov) GIN[P[LOG[k].p].gov - 1][LOG[k].t] = 0;
    }
    for (unsigned w = 0; w < NWD; w++) if (GPAR[w]) memset(GOUT[w], 0, T), GPAR[w] = 0, GDIRTY[w] = 0;
    memset(EARLY, 0, sizeof EARLY), memset(LATE, 0, sizeof LATE), REDO = 0;
    for (unsigned k = 0; k < NWLOG; k++) COULD[WLOG[k].w][WLOG[k].t] = 0;
    NLOG = NWLOG = 0;
}
/* One more pulse has been passed by: every "how many pulses ago" is one more, and the oldest joins those too old to matter. */
static inline uint64_t older(uint64_t ages) { return (ages & ~1ull) << 1 | (ages & 1) | ages >> 63; }
/* A governor under contract, from the ticks pulses could go into it: 0 if some choice of them breaks its interface, by putting a pulse
 * at its gate as a lap comes home or by putting in more than it holds. Else every tick an output could come on is passed to its wires.
 * live[o] is not 0 if the last output could have been on tick o, over every choice of the pulses so far that are not sure to come; all
 * such o are from lo to hi. Its bits say which pulse was the last one taken in such a choice: bit j the jth before this one, bit 0 one
 * too long ago to matter. A choice never takes two pulses that can never both come. idle is the same for the case that no output is
 * recent enough to matter. out is what is promised if every pulse comes: leaving pulses out never makes an output later, so the store
 * is fullest then. */
static int govern(unsigned w, unsigned wires) {
    static uint64_t live[MAXT];
    static uint8_t fresh[MAXT];
    static unsigned in[MAXT];
    static unsigned long out[MAXT];
    const unsigned h = (unsigned)WD[w].a, period = (unsigned)WD[w].b, col = WD[w].ip, at = P[col].base + WD[w].is;
    unsigned lo = 0, hi = 0, n = 0;
    uint64_t idle = 1;
    unsigned long work = 0;
    memset(live, 0, T * sizeof *live), memset(fresh, 0, T);
    for (unsigned a = 0; a < T; a++) {
        if (!GIN[w][a]) continue;
        const unsigned own = a + h + 1, sure = GIN[w][a] == 2;
        uint64_t barred = 0;
        for (unsigned j = 1; j < 64 && j <= n; j++)
            if (FIRST[at][in[n - j]] == FIRST[at][a] && never_both(FIRST[at][a], in[n - j], ORIGIN[at][in[n - j]], a, ORIGIN[at][a])) barred |= 1ull << j;
        for (; lo + period < own && lo <= hi; lo++) idle |= live[lo], live[lo] = 0;
        if (own >= period && live[own - period] & ~barred) { CLASH = (clash){FIRST[at][a], FIRST[at][a], col, a, own - period, GATE}; return 0; }
        if ((work += hi - lo + 1) > MOSTWORK) { CLASH = (clash){FIRST[at][a], FIRST[at][a], col, a, a, LONG}; return 0; }
        for (unsigned o = hi + 1; o-- > lo;) {
            const uint64_t was = live[o];
            if (!was) continue;
            live[o] = sure ? 0 : older(was);
            if (was & ~barred && o + period < T) live[o + period] |= 2, fresh[o + period] = 1;
        }
        if (idle & ~barred && own < T) live[own] |= 2, fresh[own] = 1;
        idle = sure ? 0 : older(idle);
        if (sure) lo = own < lo + period ? own : lo + period;
        else if (own < lo) lo = own;
        hi = hi + period > own ? hi + period : own;
        if (hi >= T) hi = T - 1;
        if (lo > hi) lo = hi;
        in[n] = a, out[n] = n && out[n - 1] + period > own ? out[n - 1] + period : own, n++;
    }
    for (unsigned k = 0, gone = 0; k < n; k++) {
        while (gone < k && out[gone] <= in[k]) gone++;
        if (k - gone > WD[w].hold) { CLASH = (clash){FIRST[at][in[k]], FIRST[at][in[k]], col, in[k], in[k], OVER}; return 0; }
    }
    for (unsigned k = 0; k < n; k++)
        for (unsigned i = 0; i < wires; i++) if (W[i].sp == col && W[i].ss == GOV_IN && !deliver(i, in[k] + W[i].d, 0)) return 0;
    for (unsigned o = 0; o < T; o++) {
        if (!fresh[o] || GOUT[w][o]) continue;
        GOUT[w][o] = 1;
        for (unsigned i = 0; i < wires; i++) {
            const wire *v = &W[i];
            if (v->sp == col && v->ss == gov_out(h)) { if (!deliver(i, o + v->d, 0)) return 0; }
            else if (v->sp == col && v->ss == GOV_IN) { if (!deliver(i, o + gov_step(h) + v->d, 0)) return 0; }
            else if (v->sp == col + 1 && v->ss == GOV_TOP) { if (!deliver(i, o + GOV_TOP_ONCE + v->d, 0) || !deliver(i, o + GOV_TOP_TWICE + v->d, 0)) return 0; }
        }
    }
    return 1;
}
/* Every pulse that could be put in, passed on along the wires that leave where it could go. A counter's carry or a share's output
 * is not passed on for a pulse too soon after the first that could go in to be the one that brings the first of them. If a first
 * tick has moved back, every pulse is passed on again: what was too soon may not be now. */
static int spread(unsigned wires, unsigned *from) {
    unsigned head = REDO ? 0 : *from;
    int clean = 1;
    REDO = 0;
    while (clean && head < NLOG) {
        const unsigned p = LOG[head].p, q = LOG[head].s, t = LOG[head].t;
        const part *g = &P[p];
        head++;
        if (g->gov) continue;
        for (unsigned i = 0; clean && i < wires; i++) {
            const wire *w = &W[i];
            if (g->bound) {
                const part *out = &P[w->sp];
                if (!out->bound || out->head != p) continue;
                if (out->rare && w->ss == out->carry && t + 1 < EARLY[p] + (out->lead - 1) * (g->settle + 1)) continue;
                for (uint64_t o = out->when[w->ss]; clean && o; o &= o - 1) clean = deliver(i, t + (unsigned)__builtin_ctzll(o) + w->d, head);
            } else if (w->sp != p) continue;
            else if (w->ss % g->w >= q % g->w && w->ss / g->w >= q / g->w) clean = deliver(i, t + diag(g, w->ss) - diag(g, q) + w->d, head);
        }
    }
    *from = head;
    return clean;
}
/* Whether every flip comes with nothing on its way, whichever pulses come. A flip is done between two programs, where the run is at
 * rest. A pulse a wire carries is on its way from the tick after its source was active, whether or not the run is long enough to see
 * it delivered. A pulse put into a grid moves north or east each tick, so it has left as many ticks later as there are sites north
 * and east of it, or sooner. The clash names the pulse, its tick, and in other the number of the flip. */
static int at_rest(void) {
    for (unsigned f = 0; f < NFL; f++) {
        const unsigned flip = FL[f].t;
        for (unsigned i = 0; i < NI; i++) {
            /* a pulse put in on tick t is still inside on the tick of the flip if from <= t < flip; k is the line's first at or after from */
            const unsigned stay = longest(&P[IN[i].p], IN[i].s), from = flip > stay ? flip - stay : 0;
            const unsigned k = IN[i].first >= from ? 0 : (from - IN[i].first + IN[i].spacing - 1) / IN[i].spacing, t = IN[i].first + k * IN[i].spacing;
            if (k < IN[i].count && t < flip) { CLASH = (clash){i, i, IN[i].p, t, f, UNREST}; return 0; }
        }
        for (unsigned k = 0; k < NWLOG; k++) {
            const wire *v = &W[WLOG[k].w];
            const unsigned t = WLOG[k].t;
            if (t - v->d < flip && flip <= t + longest(&P[v->dp], v->ds)) { CLASH = (clash){NI + WLOG[k].w, NI + WLOG[k].w, v->dp, t, f, UNREST}; return 0; }
        }
        for (unsigned i = 0; i < NW; i++) if (LATE[i] && LATE[i] - 1 < flip) { CLASH = (clash){NI + i, NI + i, W[i].dp, LATE[i] - 1 + W[i].d, f, UNREST}; return 0; }
    }
    return 1;
}
/* The whole check: the inputs, then what they could set off, then what each governor could give for what could go into it, and round
 * again until nothing new could be put in anywhere. */
static int check(unsigned wires) {
    unsigned head = 0;
    int clean = 1;
    forget();
    for (unsigned i = 0; clean && i < NI; i++)
        for (unsigned k = 0; clean && k < IN[i].count && IN[i].first + k * IN[i].spacing < T; k++) clean = put(IN[i].p, IN[i].s, IN[i].first + k * IN[i].spacing, i, 0);
    for (int more = 1; clean && more;) {
        clean = spread(wires, &head), more = REDO;
        for (unsigned w = 0; clean && w < NWD; w++) if (GDIRTY[w]) GDIRTY[w] = 0, more = 1, clean = govern(w, wires);
    }
    return clean && at_rest();
}
/* The search: a delay for each wire that has none fixed, the one its design names first. */
static unsigned long TRIES, MOST_TRIES, MOST_RUNS;
static unsigned DEEPEST;
static clash WORST;
static int timed(unsigned i) {
    if (i == NW) return 1;
    for (unsigned k = 0; k <= MAXD; k++) {
        const unsigned d = k ? k : W[i].want;
        if ((k && d == W[i].want) || (W[i].fixed && k)) continue;
        W[i].d = d;
        if (++TRIES > MOST_TRIES) return 0;
        if (check(i + 1)) { if (timed(i + 1)) return 1; }
        else if (i >= DEEPEST) DEEPEST = i, WORST = CLASH;
    }
    return 0;
}
/* The second way: run it. Every wire delivers whenever its source is active. 1 if no two pulses are put into one port on one tick,
 * none is put onto a site a pulse is arriving at, no two meet, and every flip comes with nothing on its way. With record, the ticks
 * on which the wires delivered are added to the links; forget() first for the links of this run alone.
 * What a run that will not do says of itself: collided, with the wire to blame, or NW if none is, and the run stops there; if not,
 * flip, the line of the first flip that came with something on its way. With halt the run stops at that flip; without, it goes on,
 * to see whether it collides. fated: at that flip the pulse was where no choice of delays reaches, so every run that gets so far has
 * it there.
 * What a run that will do says: slack, the fewest ticks of rest there were before a flip, or NONE with no flip; inside, whether a
 * pulse was inside a grid when the run ended; and links, how many pulses its wires delivered. */
enum { NONE = ~0u };
typedef struct { unsigned blame, flip, slack, links; int collided, fated, inside; } fault;
static uint64_t ACT[MAXT][MAXP];
/* SWAYED has a bit for each grid that a pulse from a wire with a delay still to choose could get to, by that wire or on from it. A
 * grid without its bit takes the same pulses on the same ticks in every run. */
static uint64_t SWAYED;
static void sway(void) {
    SWAYED = 0;
    for (unsigned i = 0; i < NW; i++) if (!W[i].fixed) SWAYED |= 1ull << W[i].dp;
    for (int more = 1; more;) {
        more = 0;
        for (unsigned i = 0; i < NW; i++) if (SWAYED >> W[i].sp & 1 && !(SWAYED >> W[i].dp & 1)) SWAYED |= 1ull << W[i].dp, more = 1;
    }
}
static int exact(int record, int halt, fault *why) {
    uint64_t st[MAXP], pend[MAXP] = {0};
    unsigned busy = 0; /* the tick after the last one a pulse was in a grid */
    *why = (fault){NW, 0, NONE, 0, 0, 0, 0};
    for (unsigned p = 0; p < NP; p++) st[p] = START[p];
    for (unsigned t = 0; t < T; t++) {
        uint64_t in[MAXP] = {0};
        for (unsigned f = 0; f < NFL; f++) {
            if (FL[f].t != t) continue;
            if (!why->flip) {
                /* on its way: a pulse in a grid, or in a wire, its source active on one of the last d ticks */
                for (unsigned p = 0; p < NP; p++) if (pend[p]) why->flip = FL[f].line, why->fated |= !(SWAYED >> p & 1);
                for (unsigned i = 0; i < NW; i++)
                    for (unsigned s = t > W[i].d ? t - W[i].d : 0; s < t; s++)
                        if (ACT[s][W[i].sp] >> W[i].ss & 1 && (!W[i].only || W[i].only - 1 == s))
                            why->flip = FL[f].line, why->fated |= W[i].fixed && !(SWAYED >> W[i].sp & 1);
                if (halt && why->flip) return 0;
                if (!why->flip && t - busy < why->slack) why->slack = t - busy;
            }
            st[FL[f].p] ^= all_of(&P[FL[f].p]);
        }
        for (unsigned i = 0; i < NI; i++)
            if (pulse_at(i, t)) {
                if (in[IN[i].p] >> IN[i].s & 1) { why->collided = 1, why->blame = NW; return 0; }
                in[IN[i].p] |= 1ull << IN[i].s;
            }
        for (unsigned i = 0; i < NW; i++)
            if (t >= W[i].d && ACT[t - W[i].d][W[i].sp] >> W[i].ss & 1 && (!W[i].only || W[i].only - 1 == t - W[i].d)) {
                if (in[W[i].dp] >> W[i].ds & 1 || pend[W[i].dp] >> W[i].ds & 1) {
                    if (record && !COULD[i][t] && NWLOG < MAXEV) COULD[i][t] = 1, WLOG[NWLOG].w = (uint8_t)i, WLOG[NWLOG].t = (uint16_t)t, NWLOG++;
                    why->collided = 1, why->blame = i;
                    return 0;
                }
                in[W[i].dp] |= 1ull << W[i].ds, why->links++;
                if (record && !COULD[i][t]) { if (NWLOG == MAXEV) { why->collided = 1, why->blame = NW; return 0; } COULD[i][t] = 1, WLOG[NWLOG].w = (uint8_t)i, WLOG[NWLOG].t = (uint16_t)t, NWLOG++; }
            }
        for (unsigned p = 0; p < NP; p++) {
            const part *g = &P[p];
            const uint64_t here = pend[p] | in[p];
            uint64_t next = 0;
            if (in[p] & pend[p]) { why->collided = 1, why->blame = NW; return 0; }
            for (uint64_t u = here; u; u &= u - 1) {
                const unsigned s = (unsigned)__builtin_ctzll(u), x = s % g->w, y = s / g->w;
                unsigned to = g->n;
                if (st[p] >> s & 1) { if (x + 1 < g->w) to = s + 1; }
                else if (y + 1 < g->h) to = s + g->w;
                if (to < g->n) { if (next >> to & 1) { why->collided = 1, why->blame = NW; return 0; } next |= 1ull << to; }
            }
            if (here) busy = t + 1;
            ACT[t][p] = here, st[p] ^= here, pend[p] = next;
        }
    }
    for (unsigned p = 0; p < NP; p++) why->inside |= pend[p] != 0;
    return !why->flip;
}
static void name_source(char *out, size_t size, unsigned src) {
    if (src < NI) snprintf(out, size, "the %s on line %u", IN[src].maybe ? "maybe" : "input", IN[src].line);
    else snprintf(out, size, "the %s on line %u", W[src - NI].inside == 2 ? "clock" : W[src - NI].inside ? "part" : "wire", W[src - NI].line);
}
static void say(const clash *c) {
    char one[48], two[48];
    name_source(one, sizeof one, c->a), name_source(two, sizeof two, c->b);
    if (c->kind == UNREST) printf("the flip on line %u is done on tick %u, and a pulse could be on its way then: one that %s could put into %s on tick %u.\n", FL[c->other].line, FL[c->other].t, one, P[c->p].name, c->t);
    else if (c->kind == LONG) printf("too many pulses could go into %s for the tool to follow every choice of them.\n", P[c->p].name);
    else if (c->kind == FULL) printf("the run is too long and too busy for the tool: more than %d pulses could be put in.\n", MAXEV);
    else if (c->kind == SAME) printf("%s and %s both put a pulse into one port of %s on tick %u.\n", one, two, P[c->p].name, c->t);
    else if (c->kind == CLOSE)
        printf("%s and %s put pulses into %s on ticks %u and %u. It needs %u ticks between pulses.\n", one, two, P[c->p].name, c->other < c->t ? c->other : c->t,
               c->other < c->t ? c->t : c->other, P[c->p].settle + 1);
    else if (c->kind == ODD) printf("%s and %s could put pulses into %s on ticks %u and %u. A governor takes its pulses on even ticks only, or on odd ticks only.\n", one, two, P[c->p].name, c->other, c->t);
    else if (c->kind == GATE) printf("a pulse into %s on tick %u, from %s, could reach its gate just as a lap comes home from an output on tick %u.\n", P[c->p].name, c->t, two, c->other);
    else if (c->kind == OVER) printf("%s could be holding more than its contract allows when %s puts a pulse in on tick %u.\n", P[c->p].name, two, c->t);
    else printf("%s and %s could put pulses on one site of %s on one tick (one pulse in on tick %u, the other on tick %u).\n", one, two, P[c->p].name, c->other, c->t);
}

/* The run by the tool's own lines, with the links as the runtime will have them. COULD must hold them. */
/* unlinked: how often a wire's source was active with no link written for it. */
typedef struct { int kind, met, cut; unsigned links, last, unrest, unlinked, at; uint64_t state[MAXP]; uint32_t exits[MAXP][MAXS + 1], visits[MAXP][MAXS], put[MAXP][MAXS]; } end;
static uint8_t EMPTY[MAXT];
/* GOT: for each tick, a bit for each share or governor that had a pulse put in at its .in. */
static uint16_t GOT[MAXT];
static void clocked(end *r) {
    uint64_t st[MAXP], pend[MAXP] = {0};
    unsigned long owed = 0, late = 0; /* pulses in wires: those to be delivered, and those the run ends before */
    memset(r, 0, sizeof *r);
    for (unsigned p = 0; p < NP; p++) st[p] = START[p];
    r->links = NWLOG;
    for (unsigned t = 0; t < T; t++) {
        uint64_t in[MAXP] = {0}, any = 0;
        for (unsigned i = 0; i < NFL; i++)
            if (FL[i].t == t) { if ((owed || late || !EMPTY[t - 1]) && !r->unrest) r->unrest = FL[i].line; st[FL[i].p] ^= all_of(&P[FL[i].p]); }
        for (unsigned i = 0; i < NI; i++) if (pulse_at(i, t)) in[IN[i].p] |= 1ull << IN[i].s;
        for (unsigned i = 0; i < NW; i++)
            if (COULD[i][t] && ACT[t - W[i].d][W[i].sp] >> W[i].ss & 1) {
                if (in[W[i].dp] >> W[i].ds & 1) { r->kind = REFUSED, r->at = t; return; } /* two put on one site on one tick */
                in[W[i].dp] |= 1ull << W[i].ds, owed--;
            }
        for (unsigned p = 0; p < NP; p++) if (in[p] & pend[p]) { r->kind = REFUSED, r->at = t; return; }
        GOT[t] = 0;
        for (unsigned w = 0; w < NWD; w++) GOT[t] |= (uint16_t)((in[WD[w].ip] >> WD[w].is & 1) << w);
        for (unsigned p = 0; p < NP; p++) {
            const part *g = &P[p];
            const uint64_t here = pend[p] | in[p];
            uint64_t next = 0;
            for (uint64_t u = in[p]; u; u &= u - 1) r->put[p][__builtin_ctzll(u)]++;
            for (uint64_t u = here; u; u &= u - 1) {
                const unsigned s = (unsigned)__builtin_ctzll(u), x = s % g->w, y = s / g->w;
                unsigned to = g->n;
                if (st[p] >> s & 1) { if (x + 1 < g->w) to = s + 1; else r->exits[p][g->w + y]++; }
                else { if (y + 1 < g->h) to = s + g->w; else r->exits[p][x]++; }
                if (to < g->n) { if (next >> to & 1) r->met = 1; next |= 1ull << to; }
                r->visits[p][s]++;
            }
            if (here) r->last = t;
            ACT[t][p] = here, st[p] ^= here, pend[p] = next, any |= next;
        }
        EMPTY[t] = !any;
        for (unsigned i = 0; i < NW; i++)
            if (ACT[t][W[i].sp] >> W[i].ss & 1 && (!W[i].only || W[i].only - 1 == t)) { if (t + W[i].d >= T) r->cut = 1, late++; else owed += COULD[i][t + W[i].d], r->unlinked += !COULD[i][t + W[i].d]; }
    }
    for (unsigned p = 0; p < NP; p++) { r->state[p] = st[p]; if (pend[p]) r->kind = PENDING; }
}
/* Whether governor w, in the run just made, gave its outputs on the ticks its interface promises for the pulses that went in. */
static int as_promised(unsigned w) {
    static unsigned in[MAXT];
    static unsigned long out[MAXT];
    unsigned n = 0, k = 0;
    for (unsigned t = 0; t < T; t++) if (GOT[t] >> w & 1) in[n++] = t;
    if (!promised((unsigned)WD[w].a, (unsigned)WD[w].b, in, n, out)) return 0;
    for (unsigned t = 0; t < T; t++) if (ACT[t][WD[w].op] >> WD[w].os & 1) { if (k == n || out[k] != t) return 0; k++; }
    return k == n || out[k] >= T;
}

/* CLEAR: for each tick, whether after it no pulse can be inside any grid, whatever the switches hold and whichever pulses come. A pulse
 * an input or a link could put in is counted as inside for as long as it could be. It needs the links of the first way, which are
 * every delivery there could be. */
static uint8_t CLEAR[MAXT];
static void clear_ticks(void) {
    static int32_t more[MAXT + 1];
    int32_t inside = 0;
    memset(more, 0, (T + 1) * sizeof *more);
    for (unsigned i = 0; i < NI; i++)
        for (unsigned k = 0; k < IN[i].count && IN[i].first + k * IN[i].spacing < T; k++) {
            const unsigned t = IN[i].first + k * IN[i].spacing, out = t + longest(&P[IN[i].p], IN[i].s);
            more[t]++, more[out < T ? out : T]--;
        }
    for (unsigned k = 0; k < NWLOG; k++) {
        const wire *w = &W[WLOG[k].w];
        const unsigned t = WLOG[k].t, out = t + longest(&P[w->dp], w->ds);
        more[t]++, more[out < T ? out : T]--;
    }
    for (unsigned t = 0; t < T; t++) inside += more[t], CLEAR[t] = !inside;
}
/* The run cut into programs: each ends where rest says no pulse is inside a grid, is at least 2 ticks and at most SG_TICKS long and
 * has at most SG_WIRES links, those delivered in it whose source is in it too; a flip comes where one program ends and the next
 * starts. rest is EMPTY, for the run just made, or CLEAR, for every run there could be. The end of the run ends the last program
 * whatever rest says: see ends_well. 0 if there is no such cutting, and stuck is then the tick the longest programs get to and no
 * further. Else each program is as long as it can be with the rest of the run still to be cut after it.
 * FAR[s]: the last tick a program from s could end on for its links. WAY[s]: whether the run from s on can be cut. NEXT[e]: the first
 * tick from e on that a program could end on with the run still to be cut after it, or past T. */
static uint32_t HEAD[MAXT + 2], ORDER[MAXEV], SHEAD[MAXT + 2], SORDER[MAXEV], CUTS[MAXT + 2], FAR[MAXT + 1], REACH[MAXT + 1], NEXT[MAXT + 3];
static uint8_t WAY[MAXT + 1];
static unsigned NCUTS;
static inline int rests(const uint8_t *rest, unsigned e) { return rest[e - 1] && T - e >= 2; }
static int cut_run(const uint8_t *rest, unsigned *stuck) {
    unsigned flips[MAXFL], nf = 0;
    memset(HEAD, 0, (T + 2) * sizeof *HEAD), memset(SHEAD, 0, (T + 2) * sizeof *SHEAD);
    for (unsigned k = 0; k < NWLOG; k++) HEAD[WLOG[k].t + 1]++, SHEAD[WLOG[k].t - W[WLOG[k].w].d + 1]++;
    for (unsigned t = 0; t < T; t++) HEAD[t + 1] += HEAD[t], SHEAD[t + 1] += SHEAD[t];
    for (unsigned k = 0; k < NWLOG; k++) ORDER[HEAD[WLOG[k].t]++] = k, SORDER[SHEAD[WLOG[k].t - W[WLOG[k].w].d]++] = k;
    for (unsigned t = T; t > 0; t--) HEAD[t] = HEAD[t - 1], SHEAD[t] = SHEAD[t - 1];
    HEAD[0] = SHEAD[0] = 0;
    /* links: those delivered before e whose source is at s or after */
    for (unsigned s = 0, e = 0, links = 0; s < T; s++) {
        if (e < s) e = s;
        while (e < T) {
            unsigned more = 0;
            for (unsigned k = HEAD[e]; k < HEAD[e + 1]; k++) more += WLOG[ORDER[k]].t >= W[WLOG[ORDER[k]].w].d + s;
            if (links + more > SG_WIRES) break;
            links += more, e++;
        }
        FAR[s] = e;
        for (unsigned k = SHEAD[s]; k < SHEAD[s + 1]; k++) links -= WLOG[SORDER[k]].t < e;
    }
    for (unsigned i = 0; i < NFL; i++) { /* the flips, the latest first */
        unsigned j = nf++;
        for (; j > 0 && flips[j - 1] < FL[i].t; j--) flips[j] = flips[j - 1];
        flips[j] = FL[i].t;
    }
    NEXT[T] = NEXT[T + 1] = T + 1;
    for (unsigned s = T, must = T, f = 0; s-- > 0;) {
        while (f < nf && flips[f] > s) must = flips[f++];
        unsigned reach = FAR[s] < must ? FAR[s] : must;
        if (reach > s + SG_TICKS) reach = s + SG_TICKS;
        REACH[s] = reach, WAY[s] = reach == T || NEXT[s + 2] <= reach;
        NEXT[s] = s > 0 && WAY[s] && rests(rest, s) ? s : NEXT[s + 1];
    }
    NCUTS = 0, CUTS[0] = 0;
    for (unsigned s = 0; s < T;) {
        unsigned e = REACH[s];
        if (WAY[0]) while (e < T && !(e >= s + 2 && WAY[e] && rests(rest, e))) e--;
        else while (e > s && !(e == T || (e >= s + 2 && rests(rest, e)))) e--;
        if (e == s) { *stuck = s; return 0; }
        CUTS[++NCUTS] = e, s = e;
    }
    return 1;
}
/* Whether the start that is set can be run to the end: run with the links there are, it can be cut into programs and no pulse is
 * inside a grid when the run ends. The runtime keeps nothing of a program that ends with one inside. */
static int ends_well(end *r, unsigned *stuck) {
    clocked(r);
    return r->kind == REST && cut_run(EMPTY, stuck);
}
/* What the search for delays came to. kept: how well the choice kept will do, as grade has it, or 0 if none will do; slack is its
 * slack and at the run it was made on. flip: the line of the flip not at rest in the first run in which nothing collided and a flip
 * was not at rest, or 0 if there was no such run. fated: that flip no choice of delays could leave at rest. upto: every choice of
 * delays from 1 to upto was run, which at MAXD is every choice there is. */
typedef struct { int kept, fated; unsigned slack, flip, upto; unsigned long at; } search;
/* RAN: the runs the search has made. FREE: the wires whose delays are the tool's to choose, and BEST their delays in the choice kept. */
static unsigned long RAN;
static unsigned NFREE, FREE[MAXW], BEST[MAXW];
/* How well a run that will do does, why being what it said: UNCUT if it cannot be cut into programs; INSIDE if it can and ends with
 * a pulse inside a grid, which the runtime keeps nothing of; else WELL. A run that one program cannot hold, for its ticks or its
 * links, is made again for its links, which are left as its own. */
enum { UNCUT = 1, INSIDE = 2, WELL = 3 };
static int grade(const fault *why) {
    static end run;
    unsigned stuck;
    fault again;
    if (T <= SG_TICKS && why->links <= SG_WIRES) return why->inside ? INSIDE : WELL;
    forget(), exact(1, 0, &again), clocked(&run);
    return !cut_run(EMPTY, &stuck) ? UNCUT : run.kind == PENDING ? INSIDE : WELL;
}
/* The delays there are, run from the start: whether they will do, which is that nothing collides and every flip comes with nothing
 * on its way. A run that will do is graded, unless it has no more slack than a choice kept that does WELL, and kept if it does
 * better than the choice kept, or as well with more slack. A run that will not do stops at the collision or the flip. Where it
 * stopped at a flip and whole is set, or no flip has been named yet, the run is made again to its end, which may collide after the
 * flip, and why is that run's; the first such run in which nothing collides names the flip and says whether it is fated. */
static int tried(search *all, fault *why, int whole) {
    RAN++;
    if (exact(0, 1, why)) {
        const int g = all->kept == WELL && why->slack <= all->slack ? 0 : grade(why);
        if (g > all->kept || (g && g == all->kept && why->slack > all->slack)) {
            all->kept = g, all->slack = why->slack, all->at = RAN;
            for (unsigned j = 0; j < NFREE; j++) BEST[j] = W[FREE[j]].d;
        }
        return 1;
    }
    if (!why->collided && (whole || !all->flip)) {
        exact(0, 0, why);
        if (!why->collided && !all->flip) all->flip = why->flip, all->fated = why->fated;
    }
    return 0;
}
/* A walk, for a net with more choices of delays than can all be run: one run after another, each with a new delay for the wire the
 * last one blamed, or for a drawn wire, until a run in which nothing collides or the limit of runs. */
static void walk(search *all) {
    uint64_t seed = 20261223;
    fault why;
    for (unsigned long k = 0; k < MOST_RUNS; k++) {
        if (tried(all, &why, 1) || !why.collided) return;
        seed += 0x9e3779b97f4a7c15ull;
        uint64_t z = seed;
        z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9ull, z = (z ^ z >> 27) * 0x94d049bb133111ebull, z ^= z >> 31;
        unsigned blame = why.blame;
        if (blame == NW || W[blame].fixed) { blame = (unsigned)(z % NW); while (W[blame].fixed) blame = (blame + 1) % NW; }
        W[blame].d = 1 + (unsigned)(z >> 32) % MAXD;
    }
}
/* The short delays first: every choice with no delay over 1, then those with one of 2 and none over, and so on for as long as the
 * runs made so are no more than the limit. It stops after the first of these rounds in which a choice will do WELL, or at a flip
 * that is fated. */
static void rounds(search *all) {
    static unsigned d[MAXW];
    fault why;
    for (unsigned most = 1; most <= MAXD && all->kept < WELL; most++) {
        double runs = 1;
        for (unsigned i = 0; i < NFREE && runs <= (double)MOST_RUNS; i++) runs *= most;
        if (runs > (double)MOST_RUNS) return;
        for (unsigned i = 0; i < NFREE; i++) d[i] = 1;
        for (int more = 1; more;) {
            unsigned longest = 0, i = 0;
            for (unsigned j = 0; j < NFREE; j++) if (d[j] > longest) longest = d[j];
            if (longest == most) {
                for (unsigned j = 0; j < NFREE; j++) W[FREE[j]].d = d[j];
                tried(all, &why, 0);
                if (all->fated) return;
            }
            while (i < NFREE && d[i] == most) d[i++] = 1;
            if (i < NFREE) d[i]++; else more = 0;
        }
        all->upto = most;
    }
}
/* The search by running. With no wire to choose a delay for, the one run there is. Where every choice of delays can be run within
 * the limit, the rounds, which then are every choice. Where they cannot, the walk first and, if it found no choice that will do
 * WELL, the rounds as far as the limit lets them go. The delays are left as the best choice run, and how well it will do is the
 * answer: 0 if none will do at all. */
static int by_running(search *all) {
    double choices = 1;
    fault why;
    NFREE = 0, RAN = 0, *all = (search){0, 0, 0, 0, 0, 0};
    for (unsigned i = 0; i < NW; i++) { W[i].d = W[i].want; if (!W[i].fixed) FREE[NFREE++] = i; }
    for (unsigned i = 0; i < NFREE && choices <= (double)MOST_RUNS; i++) choices *= MAXD;
    sway();
    if (!NFREE) { tried(all, &why, 1); return all->kept; }
    if (choices > (double)MOST_RUNS) walk(all);
    if (all->kept < WELL && !all->fated) rounds(all);
    for (unsigned j = 0; j < NFREE && all->kept; j++) W[FREE[j]].d = BEST[j];
    return all->kept;
}
/* The switches of the bare grids, which with a choice of the maybe pulses are what a start is: how many there are, and the start
 * numbered k put into START and CHOICE. */
static unsigned switches(void) {
    unsigned n = 0;
    for (unsigned p = 0; p < NP; p++) if (P[p].kind == GRID) n += P[p].n;
    return n;
}
static void start_at(unsigned long k, unsigned maybes) {
    uint64_t s = k >> maybes;
    CHOICE = k & ((1ul << maybes) - 1), EVERY = 1;
    for (unsigned p = 0; p < NP; p++) if (P[p].kind == GRID) START[p] = s & all_of(&P[p]), s = P[p].n < 64 ? s >> P[p].n : 0;
}
/* The net's own start again, every maybe pulse coming. */
static void own_start(void) {
    EVERY = 0, CHOICE = 0;
    for (unsigned p = 0; p < NP; p++) START[p] = P[p].start;
}
/* Whether the starts of a net with so many switches and maybe pulses are too many to run each. */
static int too_many(unsigned bits) { return bits > MOSTSTARTS || (1ull << bits) * T > (1ull << MOSTSTARTS) * 640; }
/* Whether the links there are can all be written into one layout: the runtime takes one pulse for a site on a tick, and checks that
 * as a program is written, so no two links may deliver to one site on one tick. A link on a site and tick an input pulse is put on
 * needs no look: the run that made the link has that pulse too, or is the same up to that tick as one that has, and is not safe. */
static int one_layout(void) {
    static uint64_t claimed[MAXT][MAXP];
    memset(claimed, 0, T * sizeof *claimed);
    for (unsigned k = 0; k < NWLOG; k++) {
        const wire *w = &W[WLOG[k].w];
        if (claimed[WLOG[k].t][w->dp] >> w->ds & 1) return 0;
        claimed[WLOG[k].t][w->dp] |= 1ull << w->ds;
    }
    return 1;
}
/* The third way: the delays of the second, run from every start there is and with every choice of the maybe pulses. UNTRIED if those
 * are too many to run, or the net's own start is the only one. Else runs is how many there are. If every run is safe, the links
 * become those of all the runs together, so that a wire delivers whenever its source is active, whichever the start, and the answer
 * is ALL if one layout can hold them and every start can be run to the end with them. If it is not ALL, the links are left as those
 * of the net's own start, and good is how many starts will do with links of their own: the run is safe and ends well. */
static int every_start(unsigned maybes, unsigned long *runs, unsigned long *good) {
    static end run;
    const unsigned bits = switches() + maybes;
    unsigned stuck;
    fault why;
    int fit = SOME;
    if (!bits || too_many(bits)) return UNTRIED;
    *runs = 1ul << bits, *good = 0;
    for (unsigned long k = 0; k < *runs; k++) start_at(k, maybes), *good += (unsigned long)exact(0, 0, &why);
    if (*good == *runs) {
        forget();
        for (unsigned long k = 0; k < *runs; k++) start_at(k, maybes), exact(1, 0, &why);
        fit = one_layout() ? ALL : NO_LAYOUT;
        for (unsigned long k = 0; fit == ALL && k < *runs; k++) {
            start_at(k, maybes);
            if (!ends_well(&run, &stuck)) fit = NO_ROOM;
        }
    }
    if (fit != ALL) {
        *good = 0;
        for (unsigned long k = 0; k < *runs; k++) {
            start_at(k, maybes), forget();
            if (exact(1, 0, &why)) *good += (unsigned long)ends_well(&run, &stuck);
        }
        if (*good < *runs) fit = SOME; /* safe, each one, but some do not end well even with links of their own */
        forget();
    }
    own_start();
    exact(1, 0, &why); /* the run that is shown */
    return fit;
}
/* For a net of the first way that CLEAR gives no cut: every start run with its links and cut where that run is at rest. 0 if the
 * starts are too many to run, or there is one. Else runs is how many there are and good how many end well. */
static int every_cut(unsigned maybes, unsigned long *runs, unsigned long *good) {
    static end run;
    const unsigned bits = switches() + maybes;
    unsigned stuck;
    if (!bits || too_many(bits)) return 0;
    *runs = 1ul << bits, *good = 0;
    for (unsigned long k = 0; k < *runs; k++) start_at(k, maybes), *good += (unsigned long)ends_well(&run, &stuck);
    own_start();
    return 1;
}
static uint64_t bits_of(const sg_plane *plane, const part *g) {
    const unsigned at = g->base / 64, shift = g->base % 64;
    uint64_t v = plane->w[at] >> shift;
    if (shift && at + 1 < SG_WORDS) v |= plane->w[at + 1] << (64 - shift);
    return v & all_of(g);
}
static void bits_to(sg_plane *plane, const part *g, uint64_t v) {
    const unsigned at = g->base / 64, shift = g->base % 64;
    plane->w[at] = (plane->w[at] & ~(all_of(g) << shift)) | v << shift;
    if (shift && at + 1 < SG_WORDS) plane->w[at + 1] = (plane->w[at + 1] & ~(all_of(g) >> (64 - shift))) | v >> (64 - shift);
}
/* The programs through the runtime: 1 if it says what the tool says, every site on every tick and every switch at the end. */
static int through(sg_backend backend, const end *a) {
    static sg_step trace[SG_TICKS];
    sg_runtime *rt = NULL;
    sg_plane now = {{0}};
    int same = 1;
    if (sg_open(&rt, backend)) return 0;
    for (unsigned p = 0; p < NP; p++) bits_to(&now, &P[p], START[p]);
    for (unsigned c = 0; same && c < NCUTS; c++) {
        const unsigned s = CUTS[c], e = CUTS[c + 1];
        sg_program *prog = sg_program_new(e - s);
        sg_error rc = prog ? SG_OK : SG_LIMIT;
        for (unsigned i = 0; i < NFL; i++) if (FL[i].t == s) bits_to(&now, &P[FL[i].p], bits_of(&now, &P[FL[i].p]) ^ all_of(&P[FL[i].p]));
        for (unsigned p = 0; !rc && p < NP; p++) rc = sg_grid(prog, P[p].w, P[p].h);
        for (unsigned i = 0; !rc && i < NI; i++)
            for (unsigned k = 0; !rc && k < IN[i].count && IN[i].first + k * IN[i].spacing < e; k++)
                if (IN[i].first + k * IN[i].spacing >= s && came(i, k)) rc = sg_drive(prog, IN[i].first + k * IN[i].spacing - s, P[IN[i].p].base + IN[i].s);
        for (unsigned t = s; !rc && t < e; t++)
            for (unsigned k = HEAD[t]; !rc && k < HEAD[t + 1]; k++) {
                const wire *w = &W[WLOG[ORDER[k]].w];
                if (t >= w->d + s) rc = sg_wire(prog, t - w->d - s, P[w->sp].base + w->ss, t - s, P[w->dp].base + w->ds);
                else if (ACT[t - w->d][w->sp] >> w->ss & 1) rc = sg_drive(prog, t - s, P[w->dp].base + w->ds); /* on its way across the cut: ACT is the runtime's own up to here, or same is 0 */
            }
        if (!rc) rc = sg_execute(rt, prog, &now, trace, SG_TICKS, NULL);
        sg_program_free(prog);
        if (rc == SG_COLLISION) { sg_close(rt); return a->kind == REFUSED; }
        if (rc == SG_PENDING) { sg_close(rt); return a->kind == PENDING && e == T; }
        if (rc) { sg_close(rt); return 0; }
        for (unsigned t = s; t < e; t++) for (unsigned p = 0; p < NP; p++) same &= bits_of(&trace[t - s].active, &P[p]) == ACT[t][p];
        now = trace[e - s - 1].bits;
    }
    sg_close(rt);
    if (a->kind != REST) return 0;
    for (unsigned p = 0; p < NP; p++) same &= bits_of(&now, &P[p]) == a->state[p];
    return same;
}

static int dump(const end *a) {
    unsigned drives = 0;
    printf("case 0 net %u %u", T, NP);
    for (unsigned p = 0; p < NP; p++) printf(" %u %u %llx", P[p].w, P[p].h, (unsigned long long)START[p]);
    for (unsigned i = 0; i < NI; i++) for (unsigned k = 0; k < IN[i].count; k++) drives += IN[i].first + k * IN[i].spacing < T;
    printf(" %u", drives);
    for (unsigned i = 0; i < NI; i++) for (unsigned k = 0; k < IN[i].count && IN[i].first + k * IN[i].spacing < T; k++) printf(" %u %u", IN[i].first + k * IN[i].spacing, P[IN[i].p].base + IN[i].s);
    printf(" %u", NWLOG);
    for (unsigned k = 0; k < NWLOG; k++) { const wire *w = &W[WLOG[k].w]; printf(" %u %u %u %u", WLOG[k].t - w->d, P[w->sp].base + w->ss, (unsigned)WLOG[k].t, P[w->dp].base + w->ds); }
    printf(" %s", a->kind == REST ? "rest" : a->kind == REFUSED ? "refused" : "pending");
    if (a->kind == REST) for (unsigned p = 0; p < NP; p++) { printf(" %llx", (unsigned long long)a->state[p]); for (unsigned e = 0; e < P[p].w + P[p].h; e++) printf(" %u", (unsigned)a->exits[p][e]); }
    printf("\n");
    return 0;
}

/* The same pulses one at a time, with each flip between those before it and those after. */
static int one_at_a_time(tally *ref) {
    unsigned from = 0;
    memset(ref, 0, sizeof *ref);
    for (unsigned p = 0; p < NP; p++) ref->state[p] = START[p];
    for (;;) {
        unsigned to = T, count = 0;
        for (unsigned i = 0; i < NFL; i++) if (FL[i].t > from && FL[i].t < to) to = FL[i].t;
        for (unsigned i = 0; i < NI; i++)
            for (unsigned k = 0; k < IN[i].count && IN[i].first + k * IN[i].spacing < to; k++)
                if (IN[i].first + k * IN[i].spacing >= from && came(i, k)) QUEUE[count][0] = (uint8_t)IN[i].p, QUEUE[count++][1] = (uint8_t)IN[i].s;
        if (!settle(ref, count)) return 0;
        if (to == T) return 1;
        for (unsigned i = 0; i < NFL; i++) if (FL[i].t == to) ref->state[FL[i].p] ^= all_of(&P[FL[i].p]);
        from = to;
    }
}

static const char *broken(int kind) { return kind == ODD ? "both-parities" : kind == GATE ? "gate" : kind == OVER ? "over" : "too-long"; }
/* A net a governor's contract turned away, run as it is written: 0 if a delay is still the tool's to choose or the run is not refused,
 * else the tick it is refused on. asked: whether the runtime could be asked, which needs the run cut into programs. scalar and neon:
 * whether that backend runs every tick before that one just as the tool does, and refuses the run that goes one tick further. */
static unsigned as_written(int *asked, int *scalar, int *neon) {
    static end run;
    const unsigned whole = T;
    unsigned stuck;
    fault why;
    *asked = 0;
    for (unsigned i = 0; i < NW; i++) if (!W[i].fixed) return 0;
    forget(), exact(1, 0, &why), clocked(&run);
    if (run.kind != REFUSED) return 0;
    const unsigned at = run.at;
    *scalar = *neon = 1;
    for (unsigned stop = at > 1 ? at : at + 1; stop <= at + 1; stop++) {
        T = stop, clocked(&run);
        if (!cut_run(EMPTY, &stuck)) { T = whole; return at; }
        *scalar &= through(SG_SCALAR, &run);
#ifdef __aarch64__
        *neon &= through(SG_NEON, &run);
#else
        *neon = *scalar;
#endif
    }
    T = whole, *asked = 1;
    return at;
}

int main(int argc, char **argv) {
    const int every = argc == 3 && !strcmp(argv[1], "--every"), starts = argc == 3 && !strcmp(argv[1], "--starts");
    const int shaking = every || starts || (argc == 4 && !strcmp(argv[1], "--shake"));
    const int line = argc == 3 && !strcmp(argv[1], "--line"), dumping = argc == 3 && !strcmp(argv[1], "--dump");
    static end a, b;
    static tally ref;
    unsigned stuck = 0, maybes = 0, shown = 0;
    unsigned long all_starts = 0, good_starts = 0;
    int fit = UNTRIED; /* what running every start came to */
    fault none;
    if (argc != 2 && !line && !dumping && !shaking) { fprintf(stderr, "usage: net [--line|--dump|--shake N|--every|--starts] FILE\n"); return 2; }
    FILE_NAME = argv[argc - 1];
    FILE *f = fopen(FILE_NAME, "r");
    if (!f) { fprintf(stderr, "%s: cannot be opened\n", FILE_NAME); return 2; }
    const int unread = read_net(f);
    fclose(f);
    if (unread) return 2;
    for (unsigned p = 0; p < NP; p++) START[p] = P[p].start, shown += P[p].kind != INNER;
    for (unsigned i = 0; i < NI; i++) /* a maybe pulse past the end of the run is no choice */
        if (IN[i].maybe) { IN[i].nth = maybes; for (unsigned k = 0; k < IN[i].count && IN[i].first + k * IN[i].spacing < T; k++) maybes++; }
    if (starts && too_many(switches() + maybes)) { fprintf(stderr, "%s: more than %d switches and maybe pulses, or too long a run for so many: too many starts to run each one\n", FILE_NAME, MOSTSTARTS); return 2; }
    if (every && maybes > MOSTMAYBE) { fprintf(stderr, "%s: more than %d maybe pulses: too many choices to run each one\n", FILE_NAME, MOSTMAYBE); return 2; }
    shown += NWD;
    MOST_TRIES = T > 640 ? (unsigned long)(BUDGET * 640ull / T) : BUDGET, MOST_RUNS = T > 640 ? (unsigned long)(RUNS * 640ull / T) : RUNS;
    if (MOST_RUNS < MAXD * MAXD) MOST_RUNS = MAXD * MAXD; /* every choice for two wires is always run */

    search all = {0, 0, 0, 0, 0, 0};
    const int phase = check(0) && timed(0);
    clash barred = {0, 0, 0, 0, 0, PHASE};
    if (phase) check(NW);
    else {
        const int inputs = !check(0);
        const clash why = inputs ? CLASH : WORST;
        barred = why;
        const unsigned long tries = TRIES > MOST_TRIES ? MOST_TRIES : TRIES;
        if ((inputs && why.kind == SAME) || !by_running(&all)) {
            if (all.flip) { /* a choice of delays at which nothing collides was found, and none that leaves the flips at rest too */
                if (line || shaking) printf("net flip-not-at-rest line %u runs %lu%s", all.flip, RAN, all.fated ? " fated" : "");
                if ((line || shaking) && all.upto) printf(" delays-up-to %u", all.upto);
                if (line || shaking) printf("\n");
                else {
                    printf("Cannot be run: in the first run in which nothing collided, the flip on line %u came while a pulse was still on its way.\n", all.flip);
                    if (all.fated) printf("No choice of delays moves a pulse that is on its way at a flip. Move the flip later, or the pulse.\n");
                    else if (all.upto == MAXD) printf("Every choice of delays was run from its start, and none has every flip at rest and nothing colliding. Move the flip later, or the pulse.\n");
                    else if (RAN > 1) printf("Running it from its start %lu times, with every choice of delays that has none over %u among them, did not find one with every flip at rest and nothing colliding. Move the flip later, or the pulse.\n", RAN, all.upto);
                    else printf("Move the flip later, or the pulse.\n");
                }
                return 1;
            }
            int asked = 0, scalar = 0, neon = 0;
            const unsigned refused_on = why.kind >= ODD ? as_written(&asked, &scalar, &neon) : 0;
            if (line || shaking) {
                if (inputs && why.kind == UNREST) printf("net flip-not-surely-at-rest line %u part %s tick %u runs %lu", IN[why.a].line, P[why.p].name, why.t, RAN);
                else if (inputs) printf("net inputs-clash lines %u %u part %s tick %u runs %lu", IN[why.a].line, IN[why.b].line, P[why.p].name, why.t, RAN);
                else printf("net no-timetable tries %lu out-of-tries %d stuck-at-wire-line %u runs %lu", tries, TRIES > MOST_TRIES, W[DEEPEST].line, RAN);
                if (why.kind >= ODD) printf(" contract %s", broken(why.kind));
                if (why.kind == UNREST) printf(" flip-line %u", FL[why.other].line);
                if (refused_on) printf(" as-written refused-on-tick %u", refused_on);
                if (asked) printf(" scalar %s neon %s", scalar ? "agrees" : "DIFFERS", neon ? "agrees" : "DIFFERS");
                if (all.upto) printf(" delays-up-to %u", all.upto);
                printf("\n");
            } else {
                if (inputs && why.kind >= ODD) printf("Cannot be laid out: the inputs do not keep to a governor's contract.\n");
                else if (inputs && why.kind == UNREST) printf("Cannot be laid out: a flip comes while a pulse could be on its way.\n");
                else if (inputs) printf("Cannot be laid out: two inputs are in each other's way.\n");
                else printf("Cannot be laid out: no timetable found in %lu tries%s.\nThe search got no further than the %s on line %u. At the last delay it tried there:\n", tries,
                            TRIES > MOST_TRIES ? ", where the search stops" : ", which is every delay from 1 to 64", W[DEEPEST].inside == 2 ? "clock" : W[DEEPEST].inside ? "part" : "wire", W[DEEPEST].line);
                say(&why);
                if (all.upto == MAXD) printf("Every choice of delays was run from its start, and none works.\n");
                else if (all.upto) printf("Running it from its start %lu times, with every choice of delays that has none over %u among them, did not find one that works either.\n", RAN, all.upto);
                else if (RAN) printf("Running it from its start as it is written does not work either.\n");
                if (refused_on) printf("Run as it is written, it is refused on tick %u%s.\n", refused_on, !asked ? "" : scalar && neon ? ", and the runtime refuses it on that tick too" : ". THE RUNTIME DISAGREES; please report the net");
                printf("%s\n", why.kind == GATE ? "Move that pulse by two ticks or more, or make the pulses before it sure to come." : why.kind == OVER ? "Put fewer pulses in at once, or give it a bigger store." : why.kind == LONG ? "Put fewer pulses into it, or shorten the run."
                       : why.kind == ODD ? "Move one of them by one tick." : why.kind == UNREST ? "Moving the flip later, or the pulse, opens the first way. The run from its start may have failed for another reason." : inputs ? why.a == why.b ? "Space its pulses further apart." : "Move one of them." : "Move an input, or give the net more ticks.");
            }
            return 1;
        }
        forget(), exact(1, 0, &none);
        fit = every_start(maybes, &all_starts, &good_starts);
    }
    clocked(&a);
    if (a.unrest) { /* a check on the tool, not a part of it: at_rest() keeps the first way from this and exact() the second */
        if (line || shaking) printf("net FLIP-NOT-AT-REST line %u\n", a.unrest);
        else printf("THE TOOL LAID OUT A RUN IN WHICH THE FLIP ON LINE %u COMES WHILE A PULSE IS ON ITS WAY. Please report the net.\n", a.unrest);
        return 3;
    }
    if (dumping) {
        if (NFL) { fprintf(stderr, "%s: a net with a flip is more than one program\n", FILE_NAME); return 2; }
        return dump(&a);
    }
    const int sure = phase || fit == ALL;
    /* the first way cuts where no start can have a pulse inside a grid, the end of the run too, so that every start is cut in the
     * same places and ends at rest; if there are no such places it runs every start, where they are few enough, to see which end
     * well, and cuts this run where it is at rest */
    if (phase) clear_ticks();
    const int proved = phase && CLEAR[T - 1] && cut_run(CLEAR, &stuck);
    unsigned long cut_starts = 0, cut_good = 0;
    const int cut_tried = phase && !proved && every_cut(maybes, &cut_starts, &cut_good);
    if (cut_tried) clocked(&a);
    if (!proved && !cut_run(EMPTY, &stuck)) {
        if (line || shaking) {
            printf("net cannot-cut tick %u", stuck);
            if (cut_tried) printf(" cut-starts %lu cut-good %lu", cut_starts, cut_good);
            if (!phase) printf(" runs %lu", RAN);
            if (all.upto) printf(" delays-up-to %u", all.upto);
            printf("\n");
        } else {
            printf("Cannot be run in pieces: no program can start at tick %u. A program ends where no pulse is inside a grid%s, and is at least 2 ticks, at most %d ticks and at most %d links.\n",
                   stuck, NFL ? " and a flip comes between two" : "", SG_TICKS, SG_WIRES);
            if (!phase && all.upto == MAXD) printf("  Every choice of delays was run from its start, and none in which nothing collides and every flip is at rest can be cut so.\n");
            else if (!phase && all.upto) printf("  It was run from its start %lu times, with every choice of delays that has none over %u among them, and none in which nothing collides and every flip is at rest can be cut so.\n", RAN, all.upto);
            if (cut_tried) printf("  Other starts may do: of the %lu starts there are%s, %lu can be cut into programs and end at rest.\n", cut_starts, maybes ? ", counting each choice of the maybe pulses" : "", cut_good);
        }
        return 1;
    }
    const unsigned programs = NCUTS;
    const int inside = a.kind == PENDING; /* this run ends with a pulse inside a grid */
    const int rests = !SINGLE && one_at_a_time(&ref), rest = a.kind == REST && !a.cut;
    const int same = rest && rests && !memcmp(a.state, ref.state, sizeof a.state) && !memcmp(a.exits, ref.exits, sizeof a.exits);
    const int scalar = through(SG_SCALAR, &a);
#ifdef __aarch64__
    const int neon = through(SG_NEON, &a);
#else
    const int neon = scalar;
#endif
    const char *how = a.kind == REFUSED ? "refused" : a.met ? "meeting" : a.kind == PENDING ? "running" : a.cut ? "cut" : "rest";
    if (line || shaking) {
        printf("net ok safe %s parts %u wires %u inputs %u ticks %u links %u tries %lu runs %lu end %s last-tick %u as-one-at-a-time %s scalar %s neon %s", phase ? "always" : sure ? "every-start" : "from-this-start", shown, NW, NI, T, a.links,
               TRIES > MOST_TRIES ? MOST_TRIES : TRIES, RAN, how, a.last, !rest || SINGLE ? "na" : same ? "yes" : "no", scalar ? "agrees" : "DIFFERS", neon ? "agrees" : "DIFFERS");
        if (programs > 1) printf(" programs %u", programs);
        if (cut_tried && cut_good == cut_starts) printf(" cut every-start cut-starts %lu", cut_starts);
        else if (cut_tried) printf(" cut this-start cut-starts %lu cut-good %lu", cut_starts, cut_good);
        else if (phase && !proved) printf(" cut this-start");
        if (sure && a.unlinked) printf(" unlinked %u", a.unlinked);
        if (fit) printf(" starts %lu good %lu%s", all_starts, good_starts, fit == NO_LAYOUT ? " no-one-layout" : fit == NO_ROOM ? " no-room" : "");
        for (unsigned p = 0; p < NP; p++) {
            if (P[p].kind == INNER) continue;
            printf(" | %s state %llx", P[p].name, (unsigned long long)a.state[p]);
            if (P[p].kind == COUNTER) printf(" to %lu from %lu gap %u in %u carries %u", P[p].count_to, P[p].from, P[p].settle + 1, (unsigned)a.put[p][P[p].entry], (unsigned)a.visits[p][P[p].carry]);
            if (P[p].kind == COUNTER && !P[p].bound) printf(" flipped");
        }
    } else {
        if (programs > 1) printf("Laid out: %u parts, %u wires, %u inputs, %u ticks in %u programs, %u links.\n", shown, NW, NI, T, programs, a.links);
        else printf("Laid out: %u parts, %u wires, %u inputs, %u ticks, %u links of the runtime's %d.\n", shown, NW, NI, T, a.links, SG_WIRES);
        if (phase) printf("Timetable found without running it, in %lu tries: safe whatever the switches hold%s.\n", TRIES, maybes ? " and whichever of the maybe pulses come" : "");
        else if (sure) printf("Timetable found by running it, on run %lu of %lu, and then run from every start there is, %lu of them: safe whatever the switches of the bare grids hold%s.\n", all.at, RAN, all_starts, maybes ? " and whichever of the maybe pulses come" : "");
        else printf("Timetable found by running it, on run %lu of %lu: safe from this start and with these inputs%s.\n", all.at, RAN, maybes ? ", every maybe pulse coming.\n  NOTE: it is not known to be safe when some of them do not come" : "");
        if (proved && programs > 1) printf("  No pulse can be inside a grid where the run is cut or where it ends, whatever the switches hold: every start is cut in the same places and ends at rest.\n"
                                           "  The programs of two starts differ only in the pulses put in: those that may or may not come, and those a wire has on its way across a cut.\n");
        else if (proved) printf("  No pulse can be inside a grid when the run ends, whatever the switches hold: every start ends at rest.\n");
        const char *where = programs > 1 ? inside ? "cut where this run has no pulse inside a grid, and ended with one inside" : "cut, and ended, where this run has no pulse inside a grid"
                                         : inside ? "this run ended with a pulse inside a grid" : "ended where this run has no pulse inside a grid";
        if (cut_tried && cut_good == cut_starts) printf("  %c%s. Every start there is%s, %lu of them, was run: each can be cut into programs, in places of its own, and ends at rest.\n", where[0] - 'a' + 'A', where + 1, maybes ? ", counting each choice of the maybe pulses" : "", cut_starts);
        else if (cut_tried) printf("  NOTE: %s. Of the %lu starts there are%s, %lu can be cut into programs and end at rest%s. The others cannot be run: they have no such place where a program must end.\n", where, cut_starts, maybes ? ", counting each choice of the maybe pulses" : "", cut_good, inside ? ", and this start is not one of them" : "");
        else if (phase && !proved) printf("  NOTE: %s. With other switches there may be no place with none inside where a program must end, and that start cannot be run%s.\n", where, inside ? "; nor can this one" : "");
        if (programs > 1) {
            printf("  The programs end on ticks");
            for (unsigned c = 1; c <= programs; c++) printf(" %u", (unsigned)CUTS[c]);
            printf(".\n");
        }
        if (fit == NO_LAYOUT || fit == NO_ROOM) printf("  With these delays every start there is%s runs as safely, %lu of them, but %s: each needs links of its own.\n", maybes ? ", counting each choice of the maybe pulses" : "", all_starts,
                                                       fit == NO_LAYOUT ? "no one layout serves them all" : "with the links of them all some cannot be cut into programs");
        else if (fit == SOME) printf("  With these delays, of the %lu starts there are%s, %lu run as safely: nothing collides, every flip comes at rest, and the run can be cut into programs and ends at rest%s.\n", all_starts, maybes ? ", counting each choice of the maybe pulses" : "", good_starts, inside ? ". This start is not one of them" : "");
        if (fit || cut_tried) for (unsigned p = 0; p < NP; p++) if (P[p].kind != GRID) { printf("  NOTE: a start is the switches of the bare grids. A counter, a share, a governor and a clock start as they are written, and no other start of theirs was run.\n"); break; }
        if (barred.kind >= ODD) printf("  A governor's contract kept it from the first way: "), say(&barred);
        if (barred.kind == UNREST) printf("  A flip kept it from the first way: "), say(&barred);
        for (unsigned i = 0; i < NI; i++)
            if (IN[i].first + (IN[i].count - 1) * IN[i].spacing >= T) printf("  NOTE: the input on line %u runs past tick %u; its later pulses are left out.\n", IN[i].line, T - 1);
        for (unsigned i = 0; i < NW; i++) if (!W[i].inside) printf("  wire on line %u: delay %u%s\n", W[i].line, W[i].d, W[i].fixed ? " (given)" : "");
        printf("Ran on the runtime: %s\n", a.kind == REFUSED ? "REFUSED. This should not happen; please report the net." : a.met ? "two pulses met. This should not happen; please report the net."
               : a.kind == PENDING ? "no collision, but a pulse was still inside a grid when the run ended, and the runtime keeps nothing of a program that ends so."
               : a.cut ? (programs > 1 ? "nothing refused; a wire's pulse fell past the end of the run." : "nothing refused; a wire's pulse fell past the end of the program.") : "nothing refused; at rest.");
        if (a.kind != PENDING && !a.cut && a.kind != REFUSED && !SINGLE) printf("  last pulse on tick %u; ends as the same pulses one at a time would: %s\n", a.last, same ? "yes" : "NO");
        if (!scalar || !neon) printf("  THE RUNTIME DISAGREES WITH THE TOOL. Please report the net.\n");
        if (sure && a.unlinked) printf("  A WIRE'S SOURCE WAS ACTIVE %u TIMES WITH NO LINK WRITTEN FOR IT. Please report the net.\n", a.unlinked);
        if (NFL) printf("  NOTE: a flip is done from outside, between two programs. It is not something a pulse does.\n");
        for (unsigned p = 0; p < NP; p++) if (P[p].kind == COUNTER && !P[p].bound) printf("  NOTE: %s is flipped, so it is laid out as a grid and its wires, without a counter's contract.\n", P[p].name);
        for (unsigned p = 0; p < NP; p++) {
            const part *g = &P[p];
            if (g->kind == INNER) continue;
            if (g->kind == COUNTER && !g->bound) printf("  %s: counter to %lu, flipped. %u pulses in, %u carries.\n", g->name, g->count_to, (unsigned)a.put[p][g->entry], (unsigned)a.visits[p][g->carry]);
            else if (g->kind == COUNTER)
                printf("  %s: counter to %lu, %u ticks between pulses. %u pulses in, count %lu, %u carries.\n", g->name, g->count_to, g->settle + 1, (unsigned)a.put[p][g->entry], (unsigned long)((g->from + a.put[p][g->entry]) % g->count_to), (unsigned)a.visits[p][g->carry]);
            else if (g->kind == CLOCK) printf("  %s: clock. %u beats.\n", g->name, (unsigned)a.visits[p][0]);
            else {
                printf("  %s: %u by %u. Switches %llx. Pulses left north", g->name, g->w, g->h, (unsigned long long)a.state[p]);
                for (unsigned e = 0; e < g->w; e++) printf(" %u", (unsigned)a.exits[p][e]);
                printf(", east");
                for (unsigned e = 0; e < g->h; e++) printf(" %u", (unsigned)a.exits[p][g->w + e]);
                printf(".\n");
            }
        }
    }
    int governors = 0, off = 0;
    for (unsigned i = 0; i < NWD; i++) {
        const word *w = &WD[i];
        unsigned first = 0, least = 0, before = 0, seen = 0;
        const int kept = w->kind == GOVERNOR && a.kind != REFUSED && as_promised(i);
        governors += w->kind == GOVERNOR, off |= w->kind == GOVERNOR && P[w->ip].gov && !kept;
        for (unsigned t = 0; t < T; t++)
            if (ACT[t][w->op] >> w->os & 1) { if (!seen) first = t; else if (!least || t - before < least) least = t - before; before = t, seen++; }
        if (line || shaking) {
            if (w->kind == SHARE) printf(" | %s share %lu of %lu contract %s in %u out %u", w->name, w->a, w->b, P[w->ip].bound ? "yes" : "no", (unsigned)a.put[w->ip][w->is], seen);
            else printf(" | %s governor %lu period %lu contract %s in %u out %u first-out %u least-between %u as-interface %s", w->name, w->a, w->b, P[w->ip].gov ? "yes" : "no", (unsigned)a.put[w->ip][w->is], seen, first, least, kept ? "yes" : "no");
        } else if (w->kind == SHARE) printf("  %s: share, %lu of every %lu, %u ticks between pulses%s. %u pulses in, %u out.\n", w->name, w->a, w->b, P[w->ip].gap, P[w->ip].bound ? ", under contract" : "", (unsigned)a.put[w->ip][w->is], seen);
        else printf("  %s: governor, a store of %lu, one out every %lu ticks%s. %u pulses in, %u out, never closer than %u ticks; out when its interface says: %s.\n", w->name, w->a, w->b, P[w->ip].gov ? ", under contract" : "", (unsigned)a.put[w->ip][w->is], seen, least, kept ? "yes" : "NO");
    }
    int wrong = a.kind == REFUSED || a.met || !scalar || !neon || (sure && a.unlinked) || (phase && off);
    if (shaking) {
        const unsigned long runs = every ? 1ul << maybes : starts ? 1ul << (switches() + maybes) : strtoul(argv[2], NULL, 10);
        unsigned long refused = 0, met = 0, differs = 0, uncut = 0, pulses = 0, unlinked = 0, strayed = 0, unrest = 0, fine = 0;
        EVERY = every || starts;
        for (unsigned long k = 1; k <= runs; k++) {
            if (every) CHOICE = k - 1;
            else if (starts) { /* numbered its own way, the last grid first and the maybe pulses on top, so that a start missed above is not missed here too */
                uint64_t s = k - 1;
                for (unsigned p = NP; p-- > 0;) if (P[p].kind == GRID) START[p] = s & all_of(&P[p]), s >>= P[p].n;
                CHOICE = s;
            } else {
                SHAKE = k;
                for (unsigned p = 0; p < NP; p++) if (P[p].kind == GRID) START[p] = mix(k * 0x9e3779b97f4a7c15ull + p * 7919ull) & all_of(&P[p]);
            }
            if (starts && !sure) forget(), exact(1, 0, &none); /* each start with the links of its own run */
            clocked(&b);
            for (unsigned i = 0; i < NI; i++) for (unsigned j = 0; j < IN[i].count && IN[i].first + j * IN[i].spacing < T; j++) pulses += (unsigned long)came(i, j);
            refused += b.kind == REFUSED, met += b.met;
            if (b.kind == REFUSED) continue;
            unlinked += b.unlinked, unrest += b.unrest != 0;
            for (unsigned i = 0, stray = 0; i < NWD; i++) if (WD[i].kind == GOVERNOR && !stray && !as_promised(i)) stray = 1, strayed++;
            if (b.kind == PENDING || !cut_run(proved ? CLEAR : EMPTY, &stuck)) { uncut++; continue; } /* ends with a pulse inside, or has no place for a cut */
            const unsigned long differed = differs;
            differs += !through(SG_SCALAR, &b);
#ifdef __aarch64__
            differs += !through(SG_NEON, &b);
#endif
            fine += !b.met && !b.unrest && !b.unlinked && differs == differed;
        }
        printf(" | %s %lu pulses %lu refused %lu meeting %lu cannot-cut %lu runtime-differs %lu", every ? "every-choice" : starts ? "every-start" : "shaken", runs, pulses, refused, met, uncut, differs);
        if (governors) printf(" not-as-interface %lu", strayed);
        if ((sure || starts) && unlinked) printf(" unlinked %lu", unlinked);
        if (NFL) printf(" flip-not-at-rest %lu", unrest);
        if (starts) printf(" good %lu", fine);
        wrong |= (sure && (refused || met || differs || unlinked || unrest)) || (phase && strayed) || ((fit == ALL || proved || (cut_tried && cut_good == cut_starts)) && uncut);
    }
    if (line || shaking) printf("\n");
    return wrong ? 3 : 0;
}
