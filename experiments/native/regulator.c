/* For journal/native_regulator.md: a clock from a site wired to itself, and a regulator. Its own few lines apply the rule and the links;
 * every program it runs is also run by the runtime, on NEON and on scalar, and the whole trace compared. A Python simulator runs a sample.
 *
 *   regulator clock-line          every column of 1 to 6 and row of 2, 3, 6: beats, the counter rule on every tick, the period of the whole
 *                                 (the period from the tick the first pulse reaches the far end was added after the frozen run)
 *   regulator clock-rect          2x2, 2x3, 3x2: beats, and the periods found
 *   regulator clock-rule          the held-out periods on one site, a period of 640, and held-out columns at delays 7, 9, 11
 *   regulator clock-start         a pulse driven at the site on each tick, and a pulse routed into it
 *   regulator clock-stop W H      one more pulse driven anywhere: refused, or beating to the end
 *   regulator gate W H            a clock and one more wire: is the kept set closed, and does a pulse from the clock ever leave it
 *   regulator queue W H           a store that times itself: machines that hold by counts, then each in real time at laps 29 and 30
 *   regulator regulate H P        the regulator that is built, height H and period P, on the held-out streams
 *   regulator dump N MODE ...     the same run, writing one program in N, in words, for regulator.py; the mode's own lines go to stderr
 *
 * Sites are numbered from the south-west, east along each row, one grid after another. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXS = 12, MAXG = 4, REST = 0, PENDING = 1, REFUSED = 2, UNBUILT = 3, NONE = 0xffff };
static const char *const KIND[] = {"rest", "pending", "refused", "unbuilt"};
typedef struct { uint16_t t, src, later, dst; } link;
typedef struct {
    unsigned ticks, ng, gw[MAXG], gh[MAXG], sites, nl;
    int to[MAXS][2];
    uint32_t ports, start, drive[SG_TICKS];
    link l[SG_WIRES];
} prog;
typedef struct { int kind; uint32_t act[SG_TICKS], bits[SG_TICKS], mark[SG_TICKS]; } trace;

static FILE *OUT;
static sg_runtime *RT[2];
static unsigned long long SEEN, BYKIND[4], AGREE[2];
static unsigned DUMP;
static uint64_t rng = 88172645463325252ull, rng_dump = 20261223u;
static uint64_t next(uint64_t *s) { *s ^= *s << 13, *s ^= *s >> 7, *s ^= *s << 17; return *s; }
static unsigned draw(unsigned n) { return (unsigned)(next(&rng) % n); }

static void p_new(prog *p, unsigned ticks) {
    p->ticks = ticks, p->ng = p->sites = p->nl = 0, p->ports = p->start = 0;
    memset(p->drive, 0, ticks * sizeof *p->drive);
}
static unsigned p_grid(prog *p, unsigned w, unsigned h) {
    const unsigned base = p->sites;
    p->gw[p->ng] = w, p->gh[p->ng++] = h;
    for (unsigned y = 0; y < h; y++)
        for (unsigned x = 0; x < w; x++) {
            const unsigned i = p->sites++;
            if (!x || !y) p->ports |= 1u << i;
            p->to[i][0] = y + 1 < h ? (int)(i + w) : -1;
            p->to[i][1] = x + 1 < w ? (int)(i + 1) : -1;
        }
    return base;
}
static void p_link(prog *p, unsigned t, unsigned src, unsigned later, unsigned dst) {
    if (p->nl == SG_WIRES || later >= p->ticks || t >= later) { fprintf(stderr, "bad link\n"); exit(1); }
    p->l[p->nl++] = (link){(uint16_t)t, (uint16_t)src, (uint16_t)later, (uint16_t)dst};
}
/* A standing wire: one link on every tick from the first whose delivery lands no later than last. */
static void p_wire(prog *p, unsigned src, unsigned dst, unsigned d, unsigned last) {
    for (unsigned t = 0; t + d <= last; t++) p_link(p, t, src, t + d, dst);
}

/* The rule. A pulse at a site holding 0 goes north, holding 1 east; the site flips. Two arriving together are one. A pulse put on a
 * site that one is arriving at is refused. A link puts a pulse at its destination if its source has one. A landing tick is reserved
 * once. The pulse driven at (mt, ms), and all that descend from it, are marked. */
static void run(const prog *p, trace *r, unsigned mt, unsigned ms) {
    static uint32_t ev[SG_TICKS], evm[SG_TICKS], claimed[SG_TICKS];
    static uint16_t head[SG_TICKS], after[SG_WIRES + 1];
    memcpy(ev, p->drive, p->ticks * sizeof *ev), memcpy(claimed, p->drive, p->ticks * sizeof *ev);
    memset(evm, 0, p->ticks * sizeof *evm), memset(head, 0, p->ticks * sizeof *head);
    if (mt != NONE) evm[mt] = 1u << ms;
    for (unsigned i = 0; i < p->nl; i++) {
        const link *l = &p->l[i];
        if (claimed[l->later] >> l->dst & 1) { r->kind = UNBUILT; return; }
        claimed[l->later] |= 1u << l->dst, after[i + 1] = head[l->t], head[l->t] = (uint16_t)(i + 1);
    }
    uint32_t st = p->start, pend = 0, pendm = 0;
    for (unsigned t = 0; t < p->ticks; t++) {
        if (ev[t] & pend) { r->kind = REFUSED; return; }
        const uint32_t here = ev[t] | pend, herem = (evm[t] | pendm) & here;
        pend = pendm = 0;
        for (uint32_t u = here; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u);
            const int to = p->to[s][st >> s & 1];
            if (to >= 0) pend |= 1u << to, pendm |= (herem >> s & 1) << to;
        }
        for (unsigned i = head[t]; i; i = after[i]) {
            const link *l = &p->l[i - 1];
            ev[l->later] |= (here >> l->src & 1) << l->dst, evm[l->later] |= (herem >> l->src & 1) << l->dst;
        }
        st ^= here, r->act[t] = here, r->bits[t] = st, r->mark[t] = herem;
    }
    r->kind = pend ? PENDING : REST;
}

/* The same program through the runtime: 1 if it says what the tool says. */
static int agrees(sg_runtime *rt, const prog *p, const trace *r) {
    static sg_step tr[SG_TICKS];
    const sg_plane first = {{p->start}};
    sg_program *q = sg_program_new(p->ticks);
    sg_error rc = q ? SG_OK : SG_NOMEM;
    int ok;
    for (unsigned g = 0; !rc && g < p->ng; g++) rc = sg_grid(q, p->gw[g], p->gh[g]);
    for (unsigned t = 0; !rc && t < p->ticks; t++)
        for (uint32_t u = p->drive[t]; !rc && u; u &= u - 1) rc = sg_drive(q, t, (unsigned)__builtin_ctz(u));
    for (unsigned i = 0; !rc && i < p->nl; i++) rc = sg_wire(q, p->l[i].t, p->l[i].src, p->l[i].later, p->l[i].dst);
    if (rc) ok = rc == SG_COLLISION && r->kind == UNBUILT;
    else {
        rc = sg_execute(rt, q, &first, tr, SG_TICKS, NULL);
        if (rc == SG_COLLISION) ok = r->kind == REFUSED;
        else if (rc == SG_PENDING) ok = r->kind == PENDING;
        else {
            ok = !rc && r->kind == REST;
            for (unsigned t = 0; ok && t < p->ticks; t++) {
                ok = tr[t].active.w[0] == r->act[t] && tr[t].bits.w[0] == r->bits[t];
                for (unsigned k = 1; k < SG_WORDS; k++) ok &= !tr[t].active.w[k] && !tr[t].bits.w[k];
            }
        }
    }
    sg_program_free(q);
    return ok;
}
static void check(const prog *p, const trace *r) {
    SEEN++, BYKIND[r->kind]++;
    for (unsigned b = 0; b < 2; b++) if (RT[b]) AGREE[b] += (unsigned)agrees(RT[b], p, r);
    if (!DUMP || next(&rng_dump) % DUMP) return;
    uint64_t sum = 0;
    if (r->kind == REST) for (unsigned t = 0; t < p->ticks; t++) sum += (r->act[t] * 1000003ull + r->bits[t]) * (t + 1);
    printf("prog %u %x %s %x %llu G %u", p->ticks, (unsigned)p->start, KIND[r->kind], r->kind == REST ? (unsigned)r->bits[p->ticks - 1] : 0, (unsigned long long)sum, p->ng);
    for (unsigned g = 0; g < p->ng; g++) printf(" %u %u", p->gw[g], p->gh[g]);
    unsigned nd = 0;
    for (unsigned t = 0; t < p->ticks; t++) nd += (unsigned)__builtin_popcount(p->drive[t]);
    printf(" D %u", nd);
    for (unsigned t = 0; t < p->ticks; t++) for (uint32_t u = p->drive[t]; u; u &= u - 1) printf(" %u %d", t, __builtin_ctz(u));
    printf(" L %u", p->nl);
    for (unsigned i = 0; i < p->nl; i++) printf(" %u %u %u %u", p->l[i].t, p->l[i].src, p->l[i].later, p->l[i].dst);
    printf("\n");
}
static void go(const prog *p, trace *r, unsigned mt, unsigned ms) { run(p, r, mt, ms), check(p, r); }
static void witness(const char *what) {
    fprintf(OUT, "witness %s programs %llu rest %llu pending %llu refused %llu unbuilt %llu neon-agree %llu scalar-agree %llu\n", what, SEEN,
            BYKIND[REST], BYKIND[PENDING], BYKIND[REFUSED], BYKIND[UNBUILT], AGREE[1], AGREE[0]);
}

/* ---- the clock ---- */
static prog P;
static trace R;
static unsigned clock_prog(unsigned w, unsigned h, uint32_t st, unsigned s, unsigned d, unsigned ticks) {
    const unsigned last = ticks - w - h + 1;
    p_new(&P, ticks), p_grid(&P, w, h), P.start = st, p_wire(&P, s, s, d, last);
    return last;
}
static int beats(unsigned s, unsigned d, unsigned t0, unsigned last, unsigned ticks) {
    for (unsigned t = 0; t < ticks; t++) if ((R.act[t] >> s & 1) != (unsigned)(t >= t0 && (t - t0) % d == 0 && t <= last)) return 0;
    return 1;
}
/* Prediction 2 on a line whose site s is wired to itself: 1 if every tick is as the counter rule says, far end included. */
static int counter(unsigned w, unsigned h, uint32_t st, unsigned s, unsigned d, unsigned last, unsigned ticks) {
    const unsigned n = w * h, m = n - s, col = w == 1, jmax = last / d;
    uint32_t v = 0;
    for (unsigned k = 0; k < m; k++) v |= ((st >> (s + k) & 1) == col) << k;
    for (unsigned t = 0; t < ticks; t++) {
        uint32_t expect = 0;
        unsigned far = 0;
        for (unsigned k = 0; k < m && k <= t; k++) {
            const unsigned j = (t - k) / d;
            if ((t - k) % d || j > jmax || ((v - j) & ((1u << k) - 1))) continue;
            expect |= 1u << (s + k);
            if (k == m - 1 && !((v - j) & ((1u << m) - 1))) far = 1;
        }
        const uint32_t before = t ? R.bits[t - 1] : st;
        if (R.act[t] != expect || ((R.act[t] >> (n - 1) & 1) && (before >> (n - 1) & 1) != col) != far) return 0;
    }
    return 1;
}
/* The least shift under which pulses and switches repeat over ticks from to last, if no more than half of them; else 0. */
static unsigned period(unsigned from, unsigned last) {
    for (unsigned p = 1; 2 * p <= last + 1 - from; p++) {
        unsigned t = from;
        while (t + p <= last && R.act[t] == R.act[t + p] && R.bits[t] == R.bits[t + p]) t++;
        if (t + p > last) return p;
    }
    return 0;
}
static int clock_line(void) {
    static const unsigned shape[][2] = {{1, 1}, {1, 2}, {1, 3}, {1, 4}, {1, 5}, {1, 6}, {2, 1}, {3, 1}, {6, 1}}, delay[] = {1, 2, 3, 5, 8};
    for (unsigned i = 0; i < 9; i++) {
        const unsigned w = shape[i][0], h = shape[i][1], n = w * h;
        unsigned long long cases = 0, rest = 0, beat = 0, rule = 0, twice = 0, as_said = 0, too_long = 0, twice_after = 0, as_said_after = 0;
        for (unsigned s = 0; s < n; s++)
            for (unsigned k = 0; k < 5; k++)
                for (uint32_t st = 0; st < 1u << n; st++) {
                    const unsigned d = delay[k], last = clock_prog(w, h, st, s, d, SG_TICKS), want = d << (n - s);
                    P.drive[0] = 1u << s, go(&P, &R, NONE, 0), cases++;
                    if (R.kind != REST) continue;
                    rest++, beat += (unsigned)beats(s, d, 0, last, SG_TICKS), rule += (unsigned)counter(w, h, st, s, d, last, SG_TICKS);
                    if (2 * want <= last + 1) twice++, as_said += period(0, last) == want; else too_long++;
                    if (2 * want <= last + 2 - n) twice_after++, as_said_after += period(n - 1, last) == want;
                }
        fprintf(OUT, "line %ux%u cases %llu rest %llu beats-every-delay %llu counter-rule-every-tick %llu long-enough-to-show-twice %llu period-as-said %llu too-long-to-show %llu\n",
                w, h, cases, rest, beat, rule, twice, as_said, too_long);
        fprintf(OUT, "line %ux%u from-the-tick-the-first-pulse-reaches-the-far-end: long-enough-to-show-twice %llu period-as-said %llu\n", w, h, twice_after, as_said_after);
    }
    witness("clock-line");
    return 0;
}
static int clock_rect(void) {
    static const unsigned shape[][2] = {{2, 2}, {2, 3}, {3, 2}}, delay[] = {1, 2, 3, 5, 8};
    for (unsigned i = 0; i < 3; i++) {
        const unsigned w = shape[i][0], h = shape[i][1], n = w * h;
        unsigned long long cases = 0, rest = 0, beat = 0, found[129] = {0}, unseen = 0, later[129] = {0}, later_unseen = 0;
        for (unsigned s = 0; s < n; s++) {
            if (s % w && s / w) continue;
            for (unsigned k = 0; k < 5; k++)
                for (uint32_t st = 0; st < 1u << n; st++) {
                    const unsigned d = delay[k], last = clock_prog(w, h, st, s, d, SG_TICKS);
                    P.drive[0] = 1u << s, go(&P, &R, NONE, 0), cases++;
                    if (R.kind != REST) continue;
                    rest++, beat += (unsigned)beats(s, d, 0, last, SG_TICKS);
                    const unsigned p = period(0, last), p2 = period(w + h - 2, last);
                    if (p && p % d == 0 && p / d <= 128) found[p / d]++; else unseen++;
                    if (p2 && p2 % d == 0 && p2 / d <= 128) later[p2 / d]++; else later_unseen++;
                }
        }
        fprintf(OUT, "rect %ux%u cases %llu rest %llu beats-every-delay %llu period-in-delays", w, h, cases, rest, beat);
        for (unsigned k = 1; k <= 128; k++) if (found[k]) fprintf(OUT, " %u:%llu", k, found[k]);
        fprintf(OUT, " not-shown-twice %llu\nrect %ux%u from-the-tick-the-first-pulse-can-reach-the-far-corner: period-in-delays", unseen, w, h);
        for (unsigned k = 1; k <= 128; k++) if (later[k]) fprintf(OUT, " %u:%llu", k, later[k]);
        fprintf(OUT, " not-shown-twice %llu\n", later_unseen);
    }
    witness("clock-rect");
    return 0;
}
static int clock_rule(void) {
    static const unsigned held[] = {1, 2, 3, 7, 13, 31, 64, 100, 211, 320, 639}, delay[] = {7, 9, 11};
    unsigned holds = 0;
    for (unsigned i = 0; i < 11; i++) {
        const unsigned d = held[i], last = clock_prog(1, 1, 0, 0, d, SG_TICKS);
        unsigned n = 0, turn = 1;
        P.drive[0] = 1, go(&P, &R, NONE, 0);
        for (unsigned t = 0; R.kind == REST && t < SG_TICKS; t++) if (R.act[t] & 1) turn &= (R.bits[t] & 1) == (n++ & 1 ? 0u : 1u);
        const int ok = R.kind == REST && beats(0, d, 0, last, SG_TICKS) && turn;
        holds += (unsigned)ok;
        fprintf(OUT, "rule period %u %s beats %u north-then-east-in-turn %u %s\n", d, KIND[R.kind], n, turn, ok ? "holds" : "FAILS");
    }
    fprintf(OUT, "rule held-out-periods 11 hold %u\n", holds);
    sg_program *q = sg_program_new(SG_TICKS);
    sg_error rc = q ? sg_grid(q, 1, 1) : SG_NOMEM;
    if (!rc) rc = sg_wire(q, 0, 0, SG_TICKS, 0);
    fprintf(OUT, "rule period 640 links-that-fit %u runtime-says \"%s\"\n", (clock_prog(1, 1, 0, 0, SG_TICKS, SG_TICKS), P.nl), sg_error_text(rc));
    sg_program_free(q);
    unsigned long long cases = 0, rule = 0, as_said = 0, twice = 0;
    for (unsigned m = 3; m <= 6; m++)
        for (unsigned k = 0; k < 3; k++)
            for (unsigned c = 0; c < 21; c++) {
                const uint32_t st = c ? draw(1u << m) : 0;
                const unsigned d = delay[k], last = clock_prog(1, m, st, 0, d, SG_TICKS);
                P.drive[0] = 1, go(&P, &R, NONE, 0), cases++;
                rule += R.kind == REST && counter(1, m, st, 0, d, last, SG_TICKS);
                if (2 * (d << m) <= last + 1) twice++, as_said += R.kind == REST && period(0, last) == d << m;
            }
    fprintf(OUT, "rule held-out-columns cases %llu counter-rule-every-tick %llu long-enough-to-show-twice %llu period-as-said %llu\n", cases, rule, twice, as_said);
    witness("clock-rule");
    return 0;
}
static int clock_start(void) {
    static const unsigned delay[] = {4, 9};
    for (unsigned k = 0; k < 2; k++) {
        const unsigned d = delay[k];
        unsigned early = 0, early_ok = 0, late = 0, late_unbuilt = 0, routed = 0, routed_ok = 0;
        for (unsigned t0 = 0; t0 < 2 * d; t0++) {
            const unsigned last = clock_prog(1, 1, 0, 0, d, 128);
            P.drive[t0] = 1, go(&P, &R, NONE, 0);
            if (t0 < d) early++, early_ok += R.kind == REST && beats(0, d, t0, last, 128); else late++, late_unbuilt += R.kind == UNBUILT;
        }
        for (unsigned t0 = 0; t0 < 3 * d; t0++) {
            const unsigned last = clock_prog(1, 2, 0, 1, d, 128);
            P.drive[t0] = 1, go(&P, &R, NONE, 0);
            routed++, routed_ok += R.kind == REST && beats(1, d, t0 + 1, last, 128);
        }
        fprintf(OUT, "start delay %u driven-before-first-delivery %u starts-from-that-tick %u driven-later %u refused-at-build %u routed-in %u starts-one-tick-later %u\n",
                d, early, early_ok, late, late_unbuilt, routed, routed_ok);
    }
    witness("clock-start");
    return 0;
}
static int shape_arg(char **argv, unsigned *w, unsigned *h) {
    *w = (unsigned)atoi(argv[0]), *h = (unsigned)atoi(argv[1]);
    return !(*w == 1 || *w == 2 || *w == 3 || *w == 6) || !*h || *w * *h > 9;
}
static int clock_stop(unsigned w, unsigned h) {
    static const unsigned delay[] = {1, 2, 3, 5};
    const unsigned n = w * h, ticks = 64;
    unsigned long long cases = 0, unbuilt = 0, refused = 0, pending = 0, to_end = 0, stopped = 0, more = 0;
    for (unsigned s = 0; s < n; s++) {
        if (s % w && s / w) continue;
        for (unsigned k = 0; k < 4; k++)
            for (uint32_t st = 0; st < 1u << n; st++)
                for (unsigned q = 0; q < n; q++) {
                    if (q % w && q / w) continue;
                    for (unsigned e = 1; e <= 2 * delay[k] + 3; e++) {
                        const unsigned d = delay[k], last = clock_prog(w, h, st, s, d, ticks);
                        int all = 1, extra = 0;
                        P.drive[0] = 1u << s, P.drive[e] |= 1u << q, go(&P, &R, NONE, 0), cases++;
                        if (R.kind == UNBUILT) { unbuilt++; continue; }
                        if (R.kind == REFUSED) { refused++; continue; }
                        if (R.kind == PENDING) { pending++; continue; }
                        for (unsigned t = 0; t < ticks; t++) {
                            if (t % d == 0 && t <= last) all &= (int)(R.act[t] >> s & 1); else extra |= (int)(R.act[t] >> s & 1);
                        }
                        to_end += (unsigned)all, stopped += (unsigned)!all, more += (unsigned)extra;
                    }
                }
    }
    fprintf(OUT, "stop %ux%u cases %llu refused-at-build %llu refused-in-the-run %llu pending %llu beats-to-the-end %llu stopped %llu of-those-beating-with-a-second-beat %llu\n",
            w, h, cases, unbuilt, refused, pending, to_end, stopped, more);
    witness("clock-stop");
    return 0;
}

/* ---- a gate from a running clock ---- */
static int gate(unsigned w, unsigned h) {
    static const unsigned intake[] = {70, 71, 75, 90, 131, 200};
    const unsigned n = w * h, ticks = SG_TICKS, last = ticks - w - h + 1, all_states = n <= 4;
    unsigned long long progs = 0, idle_refused = 0, kept_runs = 0, open = 0, part = 0, runs = 0, run_refused = 0, reached = 0, escaped = 0, marked_out = 0;
    rng = 20261223u + 100 * w + h;
    for (unsigned s = 0; s < n; s++) {
        if (s % w && s / w) continue;
        for (unsigned d = 2; d <= 3; d++)
            for (unsigned src = 0; src < n; src++)
                for (unsigned dst = 0; dst < n; dst++) {
                    if ((dst % w && dst / w) || dst == s) continue;
                    for (unsigned e = 1; e <= 2; e++)
                        for (unsigned c = 0; c < (all_states ? 1u << n : 8); c++) {
                            const uint32_t st = all_states ? c : draw(1u << n);
                            uint32_t kept = 0;
                            int closed = 1;
                            p_new(&P, ticks), p_grid(&P, w, h), P.start = st, p_wire(&P, s, s, d, last), p_wire(&P, src, dst, e, last);
                            P.drive[0] = 1u << s, go(&P, &R, 0, s), progs++;
                            if (R.kind != REST) { idle_refused++; continue; }
                            for (unsigned t = 64; t < ticks; t++) kept |= R.act[t];
                            for (uint32_t u = kept; u; u &= u - 1) {
                                const unsigned a = (unsigned)__builtin_ctz(u);
                                for (unsigned b = 0; b < 2; b++) if (P.to[a][b] >= 0) closed &= (int)(kept >> P.to[a][b] & 1);
                                if (a == src) closed &= (int)(kept >> dst & 1);
                            }
                            kept_runs++, open += (unsigned)!closed, part += kept != (1u << n) - 1;
                            for (unsigned q = 0; q < n; q++) {
                                if ((q % w && q / w) || q == s || q == dst) continue;
                                unsigned out = 0, mark = 0;
                                for (unsigned i = 0; i < 6; i++) P.drive[intake[i]] = 1u << q;
                                go(&P, &R, 0, s), runs++;
                                for (unsigned i = 0; i < 6; i++) P.drive[intake[i]] = 0;
                                if (R.kind != REST) { run_refused++; continue; }
                                for (unsigned t = 64; t < ticks; t++) out |= R.act[t] & ~kept, mark += (unsigned)__builtin_popcount(R.mark[t] & ~kept);
                                reached += out != 0, escaped += mark != 0, marked_out += mark;
                            }
                        }
                }
    }
    fprintf(OUT, "gate %ux%u idle-programs %llu refused %llu kept-sets %llu not-closed %llu kept-set-not-the-whole-grid %llu intake-runs %llu refused %llu "
            "with-a-pulse-outside-the-kept-set %llu with-a-clock-pulse-outside %llu clock-pulses-outside %llu\n",
            w, h, progs, idle_refused, kept_runs, open, part, runs, run_refused, reached, escaped, marked_out);
    witness("gate");
    return 0;
}

/* ---- a store that times itself ---- */
enum { MAXQ = 8, SLOT = 24 };
static unsigned QW, QH, QS;
static int QTO[MAXS][2];
static struct { unsigned src, dst, d; } INNER;
/* One pulse at p into the grid at rest, with the inner wire standing: visits to D, or -1 if refused or not at rest in 400 ticks.
 * The rule a second time, for speed; every machine it passes is then run as programs by the rule above and the runtime. */
static int settle(uint32_t st, unsigned p, unsigned D, uint32_t *out) {
    uint32_t dq[8] = {0}, pend = 0, in = 1u << p;
    int visits = 0;
    for (unsigned t = 0, idle = 0; t < 400; t++) {
        if (t) in = dq[t & 7], dq[t & 7] = 0;
        if (in & pend) return -1;
        const uint32_t here = in | pend;
        if (!here) { if (++idle > 7) { *out = st; return visits; } continue; }
        idle = 0, pend = 0;
        for (uint32_t u = here; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u);
            if (QTO[s][st >> s & 1] >= 0) pend |= 1u << QTO[s][st >> s & 1];
        }
        if (here >> INNER.src & 1) dq[(t + INNER.d) & 7] |= 1u << INNER.dst;
        visits += (int)(here >> D & 1), st ^= here;
    }
    return -1;
}
static int holds(uint32_t st0, unsigned A, unsigned B, unsigned D, unsigned q) {
    static uint8_t seen[1 << 9][MAXQ + 3];
    static uint32_t stack[(1 << 9) * (MAXQ + 3)];
    unsigned sp = 0;
    memset(seen, 0, (size_t)(1u << QS) * sizeof seen[0]);
    stack[sp++] = st0 << 4, seen[st0][0] = 1;
    while (sp) {
        const uint32_t node = stack[--sp], st = node >> 4, x = node & 15;
        uint32_t o;
        if (x <= q) {
            if (settle(st, A, D, &o) != (x == 0)) return 0;
            if (!seen[o][x + 1]) seen[o][x + 1] = 1, stack[sp++] = o << 4 | (x + 1);
        }
        if (x >= 1) {
            if (settle(st, B, D, &o) != (x >= 2)) return 0;
            if (!seen[o][x - 1]) seen[o][x - 1] = 1, stack[sp++] = o << 4 | (x - 1);
        }
    }
    return 1;
}
static void machine(uint32_t st, unsigned ticks) {
    p_new(&P, ticks), p_grid(&P, QW, QH), P.start = st, p_wire(&P, INNER.src, INNER.dst, INNER.d, ticks - QW - QH + 1);
}
/* A stream into A with the lap closed: 0 if D is visited once for each pulse, no two visits less than the lap apart, and all at rest. */
enum { FINE, WAS_REFUSED, MISCOUNT, TOO_CLOSE, NOT_AT_REST };
static int stream(uint32_t st, unsigned A, unsigned B, unsigned D, unsigned lap, const unsigned *in, unsigned n, unsigned ticks, unsigned *when) {
    unsigned visits = 0, prev = 0;
    machine(st, ticks), p_wire(&P, D, B, lap, ticks - QW - QH + 1);
    for (unsigned i = 0; i < n; i++) P.drive[in[i]] |= 1u << A;
    go(&P, &R, NONE, 0);
    if (R.kind == REFUSED) return WAS_REFUSED;
    if (R.kind != REST) return NOT_AT_REST;
    for (unsigned t = 0; t < ticks; t++) {
        if (!(R.act[t] >> D & 1)) continue;
        if (visits && t < prev + lap) return TOO_CLOSE;
        if (when && visits < 8) when[visits] = t;
        prev = t, visits++;
    }
    return visits == n ? FINE : MISCOUNT;
}
static int queue(unsigned w, unsigned h) {
    unsigned long long machines = 0, by_q[MAXQ + 1] = {0}, replayed = 0, replay_same = 0, ended[2][5] = {{0}}, after_sweep[2] = {0}, after_drawn[2] = {0};
    unsigned shown = 0;
    QW = w, QH = h, QS = w * h;
    for (unsigned s = 0; s < QS; s++) QTO[s][0] = s / w + 1 < h ? (int)(s + w) : -1, QTO[s][1] = s % w + 1 < w ? (int)(s + 1) : -1;
    rng = 20261224u + 100 * w + h;
#define PORT(x) (!((x) % w) || !((x) / w))
    for (unsigned A = 0; A < QS; A++)
        for (unsigned B = 0; B < QS; B++)
            for (unsigned D = 0; D < QS; D++)
                for (INNER.src = 0; INNER.src < QS; INNER.src++)
                    for (INNER.dst = 0; INNER.dst < QS; INNER.dst++)
                        for (INNER.d = 1; INNER.d <= 4; INNER.d++) {
                            if (!PORT(A) || !PORT(B) || !PORT(INNER.dst) || A == B || D == B || INNER.dst == A || INNER.dst == B) continue;
                            for (uint32_t st = 0; st < 1u << QS; st++) {
                                uint32_t o;
                                unsigned q = 0;
                                machines++;
                                if (settle(st, A, D, &o) != 1) { by_q[0]++; continue; }
                                while (q < MAXQ && holds(st, A, B, D, q + 1)) q++;
                                by_q[q]++;
                                if (!q) continue;
                                /* By counts, as one program: q + 1 pulses into A, then q + 1 into B, a slot apart. */
                                int same = 1;
                                machine(st, (2 * q + 2) * SLOT + 16);
                                for (unsigned i = 0; i < 2 * q + 2; i++) P.drive[i * SLOT] |= 1u << (i <= q ? A : B);
                                go(&P, &R, NONE, 0), replayed++;
                                for (unsigned i = 0; R.kind == REST && i < 2 * q + 2; i++) {
                                    unsigned visits = 0;
                                    for (unsigned t = i * SLOT; t < (i + 1) * SLOT; t++) visits += R.act[t] >> D & 1;
                                    same &= visits == (unsigned)(i == 0 || (i > q && i < 2 * q + 1));
                                }
                                replay_same += R.kind == REST && same;
                                for (unsigned lap = 29; lap <= 30; lap++) {
                                    int end = FINE;
                                    unsigned in[8] = {0};
                                    for (unsigned k = 1; !end && k <= 96; k++) in[1] = k, end = stream(st, A, B, D, lap, in, 2, 256, NULL);
                                    for (unsigned k = 3; !end && q >= 2 && k <= 96; k++) in[1] = 2, in[2] = k, end = stream(st, A, B, D, lap, in, 3, 320, NULL);
                                    after_sweep[lap - 29] += !end;
                                    for (unsigned c = 0; !end && c < 2000; c++) {
                                        /* 8 drawn pulses; one is held back while the store is full, by the visits to D so far. */
                                        unsigned when[8], t = 0, sent = 0;
                                        while (sent < 8) {
                                            unsigned back = 0;
                                            end = sent ? stream(st, A, B, D, lap, in, sent, SG_TICKS, when) : FINE;
                                            if (end) break;
                                            for (unsigned i = 0; i < sent; i++) back += when[i] + lap <= t;
                                            if (sent - back > q) { t++; continue; }
                                            in[sent++] = t, t += 1 + draw(40);
                                        }
                                        if (!end) end = stream(st, A, B, D, lap, in, 8, SG_TICKS, NULL);
                                    }
                                    after_drawn[lap - 29] += !end, ended[lap - 29][end]++;
                                    if (!end && shown++ < 20)
                                        fprintf(OUT, "survivor %ux%u lap %u holds %u A %u B %u D %u state %x wire %u to %u delay %u\n", w, h, lap, q, A, B, D, (unsigned)st, INNER.src,
                                                INNER.dst, INNER.d);
                                }
                            }
                        }
#undef PORT
    fprintf(OUT, "queue %ux%u machines %llu holds", w, h, machines);
    for (unsigned q = 0; q <= MAXQ; q++) if (by_q[q]) fprintf(OUT, " %u:%llu", q, by_q[q]);
    fprintf(OUT, " replayed-as-programs %llu same-by-counts %llu\n", replayed, replay_same);
    for (unsigned l = 0; l < 2; l++)
        fprintf(OUT, "real-time %ux%u lap %u machines %llu ended-refused %llu ended-miscount %llu ended-too-close %llu ended-not-at-rest %llu passed-the-sweep %llu passed-the-drawn-streams %llu\n",
                w, h, 29 + l, replayed, ended[l][WAS_REFUSED], ended[l][MISCOUNT], ended[l][TOO_CLOSE], ended[l][NOT_AT_REST], after_sweep[l], after_drawn[l]);
    witness("queue");
    return 0;
}

/* ---- the regulator that is built ---- */
static unsigned RH, RP, LAST_BEAT, SITE_O;
static int closed_tick(unsigned t) {
    const unsigned ph = t % RP;
    return ph == 1 || (ph >= 4 && ph <= RH + 3) || (ph >= RH + 6 && ph <= 3 * RH + 4);
}
/* The program of the design rule, with the stream put in at open ticks. Returns how many pulses were sent; in[] has their ticks. */
static unsigned regulator(const unsigned *raw, unsigned n, unsigned *in) {
    const unsigned h = RH, ticks = SG_TICKS, step = h + 3;
    unsigned sent = 0, free_from = 0;
    p_new(&P, ticks);
    const unsigned K = p_grid(&P, 1, 1), C = p_grid(&P, 1, h + 1), D = C + h, F = p_grid(&P, 1, 1);
    SITE_O = p_grid(&P, 1, 1);
    P.drive[0] = 1u << K, p_wire(&P, K, K, RP, ticks - 1);
    for (unsigned T = 0; T + 4 * h + 5 < ticks; T += RP) {
        LAST_BEAT = T;
        p_link(&P, T, K, T + 1, C);
        for (unsigned j = 0; j < h; j++) p_link(&P, T, K, T + step, C + j);
        for (unsigned t = T + step + 1; t <= T + step + h; t++) {
            p_link(&P, t, D, t + 1, F), p_link(&P, t + 1, F, t + 2, SITE_O);
            for (unsigned j = 0; j < h; j++) p_link(&P, t + 1, F, t + 1 + h, C + j);
        }
    }
    for (unsigned i = 0; i < n; i++) {
        unsigned t = raw[i] > free_from ? raw[i] : free_from;
        while (closed_tick(t)) t++;
        if (t > LAST_BEAT + 3) break;
        P.drive[t] |= 1u << C, in[sent++] = t, free_from = t + 1;
    }
    return sent;
}
typedef struct { unsigned long long runs, refused, same, sent, out; } tally;
static unsigned long long PHASE[64];
/* One run against the model. got[] and want[] are the periods with an output pulse. Returns 1 if not refused and the same. */
static int against_model(const unsigned *in, unsigned sent, tally *a, uint8_t *got, uint8_t *want, unsigned *periods) {
    unsigned x = 0, i = 0, same = 1, np = 0;
    go(&P, &R, NONE, 0), a->runs++, a->sent += sent;
    if (R.kind != REST) { a->refused++; return 0; }
    for (unsigned T = 0; T <= LAST_BEAT; T += RP, np++) {
        while (i < sent && in[i] <= T + 3) x++, i++;
        want[np] = (x & ((1u << RH) - 1)) != 0, x -= want[np], got[np] = 0;
    }
    for (unsigned t = 0; t < SG_TICKS; t++)
        if (R.act[t] >> SITE_O & 1) {
            a->out++, PHASE[t % RP]++;
            if (t / RP < np && got[t / RP] < 2) got[t / RP]++; else same = 0;
        }
    same &= !memcmp(got, want, np);
    a->same += same, *periods = np;
    return (int)same;
}
static void report(const char *name, const tally *a) {
    fprintf(OUT, "%s h %u P %u runs %llu refused %llu same-as-the-model %llu pulses-in %llu pulses-out %llu\n", name, RH, RP, a->runs, a->refused, a->same, a->sent, a->out);
}
static int regulate(unsigned h, unsigned period_) {
    static const unsigned start[] = {0, 9, 21}, gap[] = {3, 9, 20, 60};
    unsigned raw[64], in[64], np;
    uint8_t got[SG_TICKS], want[SG_TICKS];
    tally four = {0}, drawn = {0}, slow = {0}, fill = {0};
    RH = h, RP = period_;
    if (h < 1 || h > 5 || RP < 4 * h + 5 || RP > 64) return 2;
    const unsigned cap = (1u << h) - 1, n4 = cap < 12 ? cap : 12;
    rng = 20261225u + 100 * h + RP;
    /* Factor of four. */
    unsigned long long constant = 0;
    for (unsigned sp = 2; sp <= 8; sp++)
        for (unsigned k = 0; k < 3; k++) {
            for (unsigned i = 0; i < n4; i++) raw[i] = start[k] + i * sp;
            const unsigned sent = regulator(raw, n4, in);
            const int same = against_model(in, sent, &four, got, want, &np);
            unsigned first = 0, row = 1, outs = 0;
            while (first < np && first * RP + 3 < in[0]) first++;
            for (unsigned p = 0; p < np; p++) outs += got[p], row &= got[p] == (p >= first && p < first + n4);
            constant += same && sent == n4 && outs == n4 && row;
            fprintf(OUT, "four h %u P %u spacing %u start %u in %u out %u first-output-period %u one-in-each-of-%u-periods-in-a-row %u\n", h, RP, sp, start[k], sent, outs, first, n4, row);
        }
    report("factor-of-four", &four);
    fprintf(OUT, "factor-of-four h %u P %u runs-exactly-constant %llu of %llu\n", h, RP, constant, four.runs);
    /* Irregular. */
    for (unsigned c = 0; c < 200; c++) {
        const unsigned n = 1 + draw(cap), g = gap[draw(4)];
        raw[0] = draw(RP);
        for (unsigned i = 1; i < n; i++) raw[i] = raw[i - 1] + 1 + draw(g);
        against_model(in, regulator(raw, n, in), &drawn, got, want, &np);
    }
    report("irregular", &drawn);
    /* Slower than the clock. */
    unsigned long long one_each = 0;
    for (unsigned k = 0; k < 4; k++)
        for (unsigned s = 0; s < 2; s++) {
            const unsigned sp = k == 0 ? RP + 1 : k == 1 ? RP + RP / 2 : k == 2 ? 2 * RP + 3 : 3 * RP;
            for (unsigned i = 0; i < 5; i++) raw[i] = (s ? 7 : 0) + i * sp;
            const unsigned sent = regulator(raw, 5, in);
            const int same = against_model(in, sent, &slow, got, want, &np);
            unsigned right = 1, outs = 0;
            uint8_t due[SG_TICKS] = {0};
            for (unsigned i = 0; i < sent; i++) { unsigned p = 0; while (p * RP + 3 < in[i]) p++; if (p < np) due[p]++; }
            for (unsigned p = 0; p < np; p++) outs += got[p], right &= got[p] == due[p];
            one_each += same && right && outs == sent;
            fprintf(OUT, "slow h %u P %u spacing %u start %u in %u out %u each-in-the-first-period-after-its-pulse %u\n", h, RP, sp, s ? 7 : 0, sent, outs, right);
        }
    report("slower-than-the-clock", &slow);
    fprintf(OUT, "slower-than-the-clock h %u P %u runs-one-out-for-each-in %llu of %llu\n", h, RP, one_each, slow.runs);
    /* Filling. */
    for (unsigned i = 0; i < cap + 4; i++) raw[i] = 2 + 2 * i;
    const unsigned sent = regulator(raw, cap + 4, in);
    against_model(in, sent, &fill, got, want, &np);
    report("filling", &fill);
    fprintf(OUT, "filling h %u P %u in %llu out %llu never-came-out %llu two-to-the-h %u\n", h, RP, fill.sent, fill.out, fill.sent - fill.out, 1u << h);
    fprintf(OUT, "output-phase h %u P %u", h, RP);
    for (unsigned k = 0; k < 64; k++) if (PHASE[k]) fprintf(OUT, " %u:%llu", k, PHASE[k]);
    fprintf(OUT, "\nprogram h %u P %u sites %u links %u closed-ticks-per-period %u\n", h, RP, P.sites, P.nl, 3 * h);
    witness("regulate");
    return 0;
}

int main(int argc, char **argv) {
    int rc = 2;
    OUT = stdout;
    if (argc > 3 && !strcmp(argv[1], "dump")) DUMP = (unsigned)atoi(argv[2]), OUT = stderr, argv += 2, argc -= 2;
    sg_open(&RT[0], SG_SCALAR), sg_open(&RT[1], SG_NEON);
    unsigned w = 0, h = 0;
    if (argc == 2 && !strcmp(argv[1], "clock-line")) rc = clock_line();
    else if (argc == 2 && !strcmp(argv[1], "clock-rect")) rc = clock_rect();
    else if (argc == 2 && !strcmp(argv[1], "clock-rule")) rc = clock_rule();
    else if (argc == 2 && !strcmp(argv[1], "clock-start")) rc = clock_start();
    else if (argc == 4 && !strcmp(argv[1], "clock-stop") && !shape_arg(argv + 2, &w, &h) && w * h <= 6) rc = clock_stop(w, h);
    else if (argc == 4 && !strcmp(argv[1], "gate") && !shape_arg(argv + 2, &w, &h) && w * h <= 6) rc = gate(w, h);
    else if (argc == 4 && !strcmp(argv[1], "queue") && !shape_arg(argv + 2, &w, &h) && w * h >= 2) rc = queue(w, h);
    else if (argc == 4 && !strcmp(argv[1], "regulate")) rc = regulate((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (rc == 2) fprintf(stderr, "usage: regulator [dump N] clock-line|clock-rect|clock-rule|clock-start | clock-stop W H | gate W H | queue W H | regulate H P\n");
    sg_close(RT[0]), sg_close(RT[1]);
    return rc;
}
