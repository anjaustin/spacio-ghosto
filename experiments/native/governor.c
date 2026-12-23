/* For journal/native_governor.md: a wider search for a regulator of standing wires, two sources into one port, and the governor. Its own
 * few lines apply the rule and the links; every program it runs under the runtime's rule is also run by the runtime, on NEON and on
 * scalar, and the whole trace compared. A run under the wait rule or the merge rule, which are not the runtime's, is replayed: a second
 * program with one link for each pulse a wire put in, at the tick it went in, which the runtime must run to the same whole trace.
 *
 *   governor search P DMAX MAXW ONE-IN SLICE SLICES W H [W H [W H]]
 *                                 a clock of period P and the grids named; every design with up to MAXW standing wires of delay 1 to
 *                                 DMAX; SLICE of SLICES; one design in ONE-IN has every run put through the runtime
 *   governor two wires            two standing wires into one port, every pair of delays from 1 to 8
 *   governor two routed           a standing wire and a routed pulse into one port
 *   governor two meeting          two sources into the two sites below and beside a meeting site of a 2x2 grid
 *   governor two doubler          a port that takes one source by wire and one by routing, in full
 *   governor both W H DMAX        one grid fed straight from two sources: does any site take every pulse of both
 *   governor govern H P           the governor, a store of H switches and period P, under the runtime's rule, the wait rule and the
 *                                 merge rule
 *   governor dump N MODE ...      the same run, writing one program in N, in words, for governor.py; the mode's own lines go to stderr
 *
 * Sites are numbered from the south-west, east along each row, one grid after another. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXS = 16, MAXG = 6, REST = 0, PENDING = 1, REFUSED = 2, UNBUILT = 3, RUNTIME = 0, WAIT = 1, MERGE = 2, DRIVEN = 0xffff, QCAP = 16 };
static const char *const KIND[] = {"rest", "pending", "refused", "unbuilt"}, *const RULE[] = {"runtime", "wait", "merge"};
typedef struct { uint16_t t, src, later, dst; } link;
typedef struct {
    unsigned ticks, ng, gw[MAXG], gh[MAXG], sites, nl;
    int to[MAXS][2];
    uint32_t ports, start, drive[SG_TICKS];
    link l[SG_WIRES];
} prog;
typedef struct { int kind; unsigned waits, merged; uint32_t act[SG_TICKS], bits[SG_TICKS]; } trace;

static FILE *OUT;
static sg_runtime *RT[2];
static unsigned long long SEEN[3], BYKIND[4], AGREE[3][2];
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

/* The rule. A pulse at a site holding 0 goes north, holding 1 east; the site flips. Two arriving together are one. A link puts a pulse
 * at its destination if its source has one. Under the runtime's rule a landing tick is reserved once, and a pulse put on a site that
 * one is arriving at is refused. Under the wait rule, which is not the runtime's, a pulse put at a port waits there while a routed
 * pulse arrives or another goes in, and nothing is refused. Under the merge rule, which is not the runtime's either, it becomes one
 * with whatever arrives. For those two, q is filled with the replay: a drive or one link for each pulse that went in, when it went in. */
static void run(const prog *p, int rule, trace *r, prog *q) {
    static uint32_t ev[SG_TICKS], claimed[SG_TICKS];
    static uint16_t head[SG_TICKS], after[SG_WIRES + 1], due[SG_TICKS], duenext[SG_WIRES + 1];
    uint16_t wq[MAXS][QCAP][2];
    unsigned wn[MAXS] = {0};
    r->waits = r->merged = 0;
    memset(head, 0, p->ticks * sizeof *head), memset(due, 0, p->ticks * sizeof *due);
    if (rule == RUNTIME) {
        memcpy(ev, p->drive, p->ticks * sizeof *ev), memcpy(claimed, p->drive, p->ticks * sizeof *ev);
    } else {
        *q = *p, q->nl = 0;
        memset(q->drive, 0, p->ticks * sizeof *q->drive);
    }
    for (unsigned i = 0; i < p->nl; i++) {
        const link *l = &p->l[i];
        if (rule == RUNTIME) {
            if (claimed[l->later] >> l->dst & 1) { r->kind = UNBUILT; return; }
            claimed[l->later] |= 1u << l->dst;
        }
        after[i + 1] = head[l->t], head[l->t] = (uint16_t)(i + 1);
    }
    uint32_t st = p->start, pend = 0;
    for (unsigned t = 0; t < p->ticks; t++) {
        uint32_t in = 0;
        if (rule == RUNTIME) {
            if (ev[t] & pend) { r->kind = REFUSED; return; }
            in = ev[t];
        } else {
            for (uint32_t u = p->drive[t]; u; u &= u - 1) {
                const unsigned s = (unsigned)__builtin_ctz(u);
                wq[s][wn[s]][0] = DRIVEN, wq[s][wn[s]++][1] = 0;
            }
            for (unsigned i = due[t]; i; i = duenext[i]) {
                const link *l = &p->l[i - 1];
                if (wn[l->dst] == QCAP) { fprintf(stderr, "queue full\n"); exit(1); }
                wq[l->dst][wn[l->dst]][0] = l->t, wq[l->dst][wn[l->dst]++][1] = l->src;
            }
            for (unsigned s = 0; s < p->sites; s++) {
                if (!wn[s]) continue;
                const unsigned busy = pend >> s & 1;
                if (rule == WAIT && busy) { r->waits += wn[s]; continue; }
                if (rule == MERGE && busy) { r->merged += wn[s], wn[s] = 0; continue; }
                unsigned pick = 0;
                if (rule == MERGE) for (unsigned k = 0; k < wn[s]; k++) if (wq[s][k][0] == DRIVEN) pick = k;
                if (wq[s][pick][0] == DRIVEN) q->drive[t] |= 1u << s; else p_link(q, wq[s][pick][0], wq[s][pick][1], t, s);
                in |= 1u << s;
                if (rule == MERGE) r->merged += wn[s] - 1, wn[s] = 0;
                else { wn[s]--, r->waits += wn[s]; memmove(wq[s][0], wq[s][1], wn[s] * sizeof wq[s][0]); }
            }
        }
        const uint32_t here = in | pend;
        pend = 0;
        for (uint32_t u = here; u; u &= u - 1) {
            const unsigned s = (unsigned)__builtin_ctz(u);
            const int to = p->to[s][st >> s & 1];
            if (to >= 0) pend |= 1u << to;
        }
        for (unsigned i = head[t]; i; i = after[i]) {
            const link *l = &p->l[i - 1];
            if (!(here >> l->src & 1)) continue;
            if (rule == RUNTIME) ev[l->later] |= 1u << l->dst; else duenext[i] = due[l->later], due[l->later] = (uint16_t)i;
        }
        st ^= here, r->act[t] = here, r->bits[t] = st;
    }
    r->kind = pend ? PENDING : REST;
    for (unsigned s = 0; s < p->sites; s++) if (rule != RUNTIME && wn[s]) r->kind = PENDING;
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
static void words(const char *rule, const prog *p, const trace *r) {
    uint64_t sum = 0;
    if (r->kind == REST) for (unsigned t = 0; t < p->ticks; t++) sum += (r->act[t] * 1000003ull + r->bits[t]) * (t + 1);
    printf("prog %s %u %x %s %x %llu G %u", rule, p->ticks, (unsigned)p->start, KIND[r->kind], r->kind == REST ? (unsigned)r->bits[p->ticks - 1] : 0,
           (unsigned long long)sum, p->ng);
    for (unsigned g = 0; g < p->ng; g++) printf(" %u %u", p->gw[g], p->gh[g]);
    unsigned nd = 0;
    for (unsigned t = 0; t < p->ticks; t++) nd += (unsigned)__builtin_popcount(p->drive[t]);
    printf(" D %u", nd);
    for (unsigned t = 0; t < p->ticks; t++) for (uint32_t u = p->drive[t]; u; u &= u - 1) printf(" %u %d", t, __builtin_ctz(u));
    printf(" L %u", p->nl);
    for (unsigned i = 0; i < p->nl; i++) printf(" %u %u %u %u", p->l[i].t, p->l[i].src, p->l[i].later, p->l[i].dst);
    printf("\n");
}
/* One run under a rule, with its witness: the runtime on the program itself, or on the replay. */
static void go(const prog *p, int rule, trace *r) {
    static prog Q;
    run(p, rule, r, &Q);
    const prog *w = rule == RUNTIME ? p : &Q;
    SEEN[rule]++;
    if (rule == RUNTIME) BYKIND[r->kind]++;
    for (unsigned b = 0; b < 2; b++) if (RT[b]) AGREE[rule][b] += (unsigned)agrees(RT[b], w, r);
    if (!DUMP || next(&rng_dump) % DUMP) return;
    words(RULE[rule], p, r);
    if (rule != RUNTIME) words(RULE[RUNTIME], w, r);
}
static void witness(const char *what) {
    fprintf(OUT, "witness %s runtime-rule programs %llu rest %llu pending %llu refused %llu unbuilt %llu neon-agree %llu scalar-agree %llu\n", what, SEEN[RUNTIME],
            BYKIND[REST], BYKIND[PENDING], BYKIND[REFUSED], BYKIND[UNBUILT], AGREE[RUNTIME][1], AGREE[RUNTIME][0]);
    for (int k = WAIT; k <= MERGE; k++)
        if (SEEN[k]) fprintf(OUT, "witness %s %s-rule runs %llu replayed-through-the-runtime neon-agree %llu scalar-agree %llu\n", what, RULE[k], SEEN[k], AGREE[k][1], AGREE[k][0]);
}
static prog P;
static trace R;
static unsigned visits(unsigned s, unsigned from, unsigned to) {
    unsigned n = 0;
    for (unsigned t = from; t < to; t++) n += R.act[t] >> s & 1;
    return n;
}

/* ---- the search ---- */
enum { ST = 320, SLAST = 311, SWIN = 128, SLATE = 192 };
static unsigned NS, NG, GW[3], GH[3], PER, DMAX, MAXW, ONEIN, SL, NSL, NP, PORTS[MAXS], INTAKE, SHOWN;
static int TO[MAXS][2];
static struct { unsigned src, d; } FEED[MAXS];
static uint16_t WM[MAXS][4];
static unsigned long long DESIGNS, REF1, REFLATER, PASS[4], WITNESSED, FAST_SAME, FAST_RUNS, DIDX;
typedef struct { int refused; unsigned cnt[MAXS], late[MAXS], tot[MAXS]; } tally;
/* The rule a second time, for speed, for standing wires only: the intake at one pulse every sp ticks from tick 1, n of them at most. */
static void fast(uint16_t st, unsigned sp, unsigned n, tally *r) {
    uint16_t dq[4] = {0}, pend = 0;
    unsigned sent = 0, nextin = 1;
    memset(r, 0, sizeof *r);
    for (unsigned t = 0; t < ST; t++) {
        uint16_t in = dq[t & 3];
        dq[t & 3] = 0;
        if (t % PER == 0 && t <= SLAST) in |= 1;
        if (sent < n && t == nextin && t <= SLAST) in |= (uint16_t)(1u << INTAKE), sent++, nextin += sp;
        if (in & pend) { r->refused = 1; return; }
        const uint16_t here = in | pend;
        pend = 0;
        for (uint16_t u = here; u; u &= (uint16_t)(u - 1)) {
            const unsigned s = (unsigned)__builtin_ctz(u);
            const int to = TO[s][st >> s & 1];
            if (to >= 0) pend |= (uint16_t)(1u << to);
            r->tot[s]++, r->cnt[s] += t >= SWIN, r->late[s] += t >= SLATE;
            for (unsigned d = 1; d <= DMAX; d++) if (t + d <= SLAST) dq[(t + d) & 3] |= WM[s][d];
        }
        st ^= here;
    }
}
/* One stream of one design; if the design is one of those drawn, the same as a program through the rule above and the runtime. */
static void stream(uint16_t st, unsigned sp, unsigned n, tally *r, int drawn) {
    fast(st, sp, n, r), FAST_RUNS++;
    if (!drawn) return;
    p_new(&P, ST), P.start = st;
    p_grid(&P, 1, 1);
    for (unsigned g = 0; g < NG; g++) p_grid(&P, GW[g], GH[g]);
    P.drive[0] = 1, p_wire(&P, 0, 0, PER, SLAST);
    for (unsigned i = 0; i < NP; i++) if (FEED[PORTS[i]].d) p_wire(&P, FEED[PORTS[i]].src, PORTS[i], FEED[PORTS[i]].d, SLAST);
    for (unsigned k = 0, t = 1; k < n && t <= SLAST; k++, t += sp) P.drive[t] |= 1u << INTAKE;
    go(&P, RUNTIME, &R), WITNESSED++;
    int same = (R.kind == REFUSED) == r->refused && (R.kind == REFUSED || R.kind == REST);
    for (unsigned s = 0; same && R.kind == REST && s < NS; s++)
        same = visits(s, 0, ST) == r->tot[s] && visits(s, SWIN, ST) == r->cnt[s] && visits(s, SLATE, ST) == r->late[s];
    FAST_SAME += (unsigned)same;
}
static void design(void) {
    tally a, b, c;
    for (uint16_t st = 0; st < 1u << NS; st += 2) {
        const int drawn = DIDX++ % ONEIN == 0;
        uint16_t cand = 0;
        DESIGNS++;
        stream(st, 2, ST, &a, drawn);
        if (a.refused) { REF1++; continue; }
        stream(st, 8, ST, &b, drawn);
        if (b.refused) { REFLATER++; continue; }
        for (unsigned s = 1; s < NS; s++) if (a.cnt[s] >= 3 && a.cnt[s] == b.cnt[s]) cand |= (uint16_t)(1u << s);
        if (!cand) continue;
        PASS[0]++;
        stream(st, 2, 0, &c, drawn);
        if (c.refused) { REFLATER++; continue; }
        for (unsigned s = 1; s < NS; s++) if (c.tot[s]) cand &= (uint16_t)~(1u << s);
        if (!cand) continue;
        PASS[1]++;
        for (unsigned k = 0; k < 2 && cand; k++) {
            const unsigned n = k ? 40 : 10;
            stream(st, k ? 2 : 3, n, &c, drawn);
            if (c.refused) { REFLATER++, cand = 0; break; }
            for (unsigned s = 1; s < NS; s++) if (c.late[s] || c.tot[s] > n) cand &= (uint16_t)~(1u << s);
        }
        if (!cand) continue;
        PASS[2]++;
        for (unsigned sp = 3; sp <= 7 && cand; sp++) {
            stream(st, sp, ST, &c, drawn);
            if (c.refused) { REFLATER++, cand = 0; break; }
            for (unsigned s = 1; s < NS; s++) if (c.cnt[s] != a.cnt[s]) cand &= (uint16_t)~(1u << s);
        }
        if (!cand) continue;
        PASS[3]++;
        if (SHOWN++ < 20) {
            fprintf(OUT, "survivor intake %u outputs %x visits %u state %x wires", INTAKE, (unsigned)cand, a.cnt[__builtin_ctz(cand)], (unsigned)st);
            for (unsigned i = 0; i < NP; i++) if (FEED[PORTS[i]].d) fprintf(OUT, " %u>%u@%u", FEED[PORTS[i]].src, PORTS[i], FEED[PORTS[i]].d);
            fprintf(OUT, "\n");
        }
    }
}
static unsigned long long WIDX;
static void wiring(unsigned i, unsigned used) {
    if (i == NP) { if (WIDX++ % NSL == SL) design(); return; }
    const unsigned p = PORTS[i];
    FEED[p].d = 0, wiring(i + 1, used);
    if (p == INTAKE || used == MAXW) return;
    for (unsigned s = 0; s < NS; s++)
        for (unsigned d = 1; d <= DMAX; d++) {
            FEED[p].src = s, FEED[p].d = d, WM[s][d] |= (uint16_t)(1u << p);
            wiring(i + 1, used + 1);
            WM[s][d] &= (uint16_t)~(1u << p);
        }
    FEED[p].d = 0;
}
static int search(int argc, char **argv) {
    PER = (unsigned)atoi(argv[0]), DMAX = (unsigned)atoi(argv[1]), MAXW = (unsigned)atoi(argv[2]), ONEIN = (unsigned)atoi(argv[3]);
    SL = (unsigned)atoi(argv[4]), NSL = (unsigned)atoi(argv[5]);
    if (PER < 2 || DMAX < 1 || DMAX > 3 || !ONEIN || !NSL || SL >= NSL || argc < 8 || argc > 12 || argc % 2) return 2;
    NS = 1, TO[0][0] = TO[0][1] = -1;
    for (int k = 6; k < argc; k += 2) {
        const unsigned w = (unsigned)atoi(argv[k]), h = (unsigned)atoi(argv[k + 1]);
        if (!(w == 1 || w == 2 || w == 3) || !h || NS + w * h > 10) return 2;
        GW[NG] = w, GH[NG++] = h;
        for (unsigned y = 0; y < h; y++)
            for (unsigned x = 0; x < w; x++) {
                const unsigned i = NS++;
                if (!x || !y) PORTS[NP++] = i;
                TO[i][0] = y + 1 < h ? (int)(i + w) : -1, TO[i][1] = x + 1 < w ? (int)(i + 1) : -1;
            }
    }
    for (unsigned a = 0; a < NP; a++) INTAKE = PORTS[a], wiring(0, 0);
    fprintf(OUT, "search P %u grids", PER);
    for (unsigned g = 0; g < NG; g++) fprintf(OUT, " %ux%u", GW[g], GH[g]);
    fprintf(OUT, " dmax %u max-wires %u slice %u/%u designs %llu refused-at-the-first-stream %llu refused-at-a-later-stream %llu pass-a %llu pass-b %llu pass-c %llu "
            "pass-d %llu runs %llu runs-through-the-runtime %llu same-as-the-fast-rule %llu\n",
            DMAX, MAXW, SL, NSL, DESIGNS, REF1, REFLATER, PASS[0], PASS[1], PASS[2], PASS[3], FAST_RUNS, WITNESSED, FAST_SAME);
    witness("search");
    return 0;
}

/* ---- two sources into one port ---- */
static int two_wires(void) {
    unsigned cases = 0, unbuilt = 0;
    for (unsigned d1 = 1; d1 <= 8; d1++)
        for (unsigned d2 = 1; d2 <= 8; d2++) {
            p_new(&P, 64), p_grid(&P, 1, 1), p_grid(&P, 1, 1), p_grid(&P, 1, 1);
            p_wire(&P, 0, 2, d1, 62), p_wire(&P, 1, 2, d2, 62);
            go(&P, RUNTIME, &R), cases++, unbuilt += R.kind == UNBUILT;
        }
    fprintf(OUT, "two-wires cases %u pulses-driven 0 refused-when-built %u\n", cases, unbuilt);
    witness("two-wires");
    return 0;
}
static int two_routed(void) {
    unsigned cases = 0, together = 0, refused = 0, refused_together = 0, twice = 0;
    for (unsigned e = 0; e < 16; e++)
        for (unsigned d = 1; d <= 8; d++) {
            p_new(&P, 32), p_grid(&P, 1, 2), p_grid(&P, 1, 1);
            P.drive[e] |= 1, P.drive[4] |= 4, p_wire(&P, 2, 1, d, 30);
            go(&P, RUNTIME, &R), cases++;
            const int same = e + 1 == 4 + d;
            together += (unsigned)same, refused += R.kind == REFUSED, refused_together += R.kind == REFUSED && same;
            twice += R.kind == REST && visits(1, 0, 32) == 2;
        }
    fprintf(OUT, "wire-and-routed cases %u on-one-tick %u refused %u refused-and-on-one-tick %u not-refused-and-visited-twice %u\n", cases, together, refused,
            refused_together, twice);
    witness("two-routed");
    return 0;
}
static int two_meeting(void) {
    unsigned cases = 0, refused = 0, as_said = 0, every_other = 0, with_meeting = 0;
    for (int e = -8; e <= 8; e++)
        for (uint32_t st = 0; st < 16; st++) {
            unsigned pass1 = 0, pass2 = 0, both = 0;
            p_new(&P, 128), p_grid(&P, 2, 2), p_grid(&P, 1, 1), p_grid(&P, 1, 1), P.start = st;
            p_wire(&P, 4, 1, 1, 125), p_wire(&P, 5, 2, 1, 125);
            for (unsigned i = 0; i < 4; i++) {
                const unsigned a = ((st >> 1 & 1) + i) % 2 == 0, b = ((st >> 2 & 1) + i) % 2 == 1;
                P.drive[20 + 20 * i] |= 16, P.drive[(unsigned)(20 + 20 * (int)i + e)] |= 32;
                pass1 += a, pass2 += b, both += a && b && !e;
            }
            go(&P, RUNTIME, &R), cases++, refused += R.kind == REFUSED;
            every_other += pass1 == 2 && pass2 == 2, with_meeting += both != 0;
            as_said += R.kind == REST && visits(3, 0, 128) == 4 - both;
        }
    fprintf(OUT, "meeting cases %u refused %u each-source-passed-every-other-pulse %u cases-with-two-on-one-tick %u visits-are-4-less-those %u\n", cases, refused, every_other,
            with_meeting, as_said);
    witness("two-meeting");
    return 0;
}
static int two_doubler(void) {
    unsigned cases = 0, refused = 0, sixteen = 0;
    for (int e = -9; e <= 9; e++) {
        p_new(&P, 200), p_grid(&P, 1, 3), p_grid(&P, 1, 2), p_grid(&P, 1, 1), p_grid(&P, 1, 1), P.start = 1;
        p_wire(&P, 5, 4, 1, 196), p_wire(&P, 5, 3, 2, 196), p_wire(&P, 5, 0, 5, 196), p_wire(&P, 4, 1, 1, 196), p_wire(&P, 6, 2, 1, 196);
        for (unsigned i = 0; i < 8; i++) P.drive[10 + 20 * i] |= 32, P.drive[(unsigned)(10 + 20 * (int)i + e)] |= 64;
        go(&P, RUNTIME, &R), cases++, refused += R.kind == REFUSED;
        const unsigned q = R.kind == REST ? visits(2, 0, 200) : 0, x = R.kind == REST ? visits(1, 0, 200) : 0;
        sixteen += q == 16;
        fprintf(OUT, "doubler moved-by %d %s visits-to-X %u visits-to-Q %u\n", e, KIND[R.kind], x, q);
    }
    fprintf(OUT, "doubler cases %u refused %u not-refused-and-Q-visited-16-times %u sites 7 standing-wires 5\n", cases, refused, sixteen);
    witness("two-doubler");
    return 0;
}
/* One grid fed straight from two sources. */
enum { BT = 256, BLAST = 250, BSTREAMS = 8 };
static unsigned BW, BH, BS, BFEED[MAXS], BDELAY[MAXS], BN[BSTREAMS][2];
static uint8_t BIN[BSTREAMS][2][BT];
static unsigned long long BDESIGNS, BONE, BBOTH, BRUNS, BREFUSED;
/* Stream k with the sources of mask use running: 0 if refused, else the visits to every site. */
static int both_run(uint32_t st, unsigned k, unsigned use, unsigned *v) {
    p_new(&P, BT), p_grid(&P, BW, BH), p_grid(&P, 1, 1), p_grid(&P, 1, 1), P.start = st;
    for (unsigned s = 0; s < BS; s++) if (BFEED[s]) p_wire(&P, BS + BFEED[s] - 1, s, BDELAY[s], BLAST);
    for (unsigned t = 0; t < BT; t++) for (unsigned j = 0; j < 2; j++) if ((use >> j & 1) && BIN[k][j][t]) P.drive[t] |= 1u << (BS + j);
    go(&P, RUNTIME, &R), BRUNS++;
    if (R.kind != REST) { BREFUSED++; return 0; }
    for (unsigned s = 0; s < BS; s++) v[s] = visits(s, 0, BT);
    return 1;
}
static void both_design(void) {
    unsigned v[MAXS];
    for (uint32_t st = 0; st < 1u << BS; st++) {
        uint32_t c1 = (1u << BS) - 1, c2 = c1;
        BDESIGNS++;
        for (unsigned k = 0; k < BSTREAMS && (c1 & c2); k++)
            for (unsigned j = 0; j < 2 && (c1 & c2); j++) {
                if (!both_run(st, k, 1u << j, v)) { c1 = c2 = 0; break; }
                for (unsigned s = 0; s < BS; s++) if (v[s] != BN[k][j]) *(j ? &c2 : &c1) &= ~(1u << s);
            }
        uint32_t cb = c1 & c2;
        BONE += cb != 0;
        for (unsigned k = 0; k < BSTREAMS && cb; k++) {
            if (!both_run(st, k, 3, v)) { cb = 0; break; }
            for (unsigned s = 0; s < BS; s++) if (v[s] != BN[k][0] + BN[k][1]) cb &= ~(1u << s);
        }
        if (cb) {
            BBOTH++;
            fprintf(OUT, "takes-both %ux%u state %x sites %x\n", BW, BH, (unsigned)st, (unsigned)cb);
        }
    }
}
static void both_feed(unsigned s, unsigned dmax) {
    if (s == BS) { both_design(); return; }
    BFEED[s] = 0, both_feed(s + 1, dmax);
    if (s % BW && s / BW) return;
    for (unsigned j = 1; j <= 2; j++) for (unsigned d = 1; d <= dmax; d++) BFEED[s] = j, BDELAY[s] = d, both_feed(s + 1, dmax);
    BFEED[s] = 0;
}
static int both(unsigned w, unsigned h, unsigned dmax) {
    BW = w, BH = h, BS = w * h;
    rng = 20261226u;
    for (unsigned k = 0; k < BSTREAMS; k++)
        for (unsigned t = 2 + draw(5); t < BT - 40; t += 12 + draw(7)) {
            const unsigned j = draw(2);
            BIN[k][j][t] = 1, BN[k][j]++;
        }
    both_feed(0, dmax);
    fprintf(OUT, "both %ux%u dmax %u designs %llu with-a-site-that-takes-each-source-alone %llu with-a-site-that-takes-both %llu runs %llu refused %llu\n", w, h, dmax,
            BDESIGNS, BONE, BBOTH, BRUNS, BREFUSED);
    witness("both");
    return 0;
}

/* ---- the governor ---- */
static unsigned GHT, GP, GL, SITE_TN;
/* The program of the design rule, with the stream put in at C0. Returns how many pulses were sent; in[] has their ticks. */
static unsigned governor(const unsigned *raw, unsigned n, unsigned *in) {
    const unsigned h = GHT, b = h % 2 ? 1 : 2, last = GL - h - 5;
    unsigned sent = 0;
    p_new(&P, GL);
    const unsigned Y = p_grid(&P, 1, h + 4), X = Y + 1, C = Y + 2, T = C + h, A0 = p_grid(&P, 1, 2), A1 = A0 + 1;
    SITE_TN = T + 1, P.start = 1u << Y;
    p_wire(&P, SITE_TN, A1, 1, last), p_wire(&P, SITE_TN, A0, 2, last), p_wire(&P, SITE_TN, Y, b + 4, last), p_wire(&P, A1, X, b, last);
    for (unsigned j = 1; j < h; j++) p_wire(&P, SITE_TN, C + j, b + 2 + 3 * j, last);
    p_wire(&P, SITE_TN, T, GP - 1, last);
    for (unsigned i = 0; i < n; i++) if (raw[i] + 3 * GP <= GL) P.drive[raw[i]] |= 1u << C, in[sent++] = raw[i];
    return sent;
}
/* The model: out[] for each pulse. Returns 1 if somewhere the two times are equal. */
static int model(const unsigned *in, unsigned n, unsigned *out) {
    int equal = 0;
    for (unsigned k = 0; k < n; k++) {
        const unsigned c = in[k] + GHT + 1;
        if (!k) { out[k] = c; continue; }
        out[k] = c > out[k - 1] + GP ? c : out[k - 1] + GP;
        if (c == out[k - 1] + GP) out[k]++, equal = 1;
    }
    return equal;
}
typedef struct { unsigned long long runs, refused, same, equal, refused_equal, sent, out, waited, merged; } score;
/* One stream under one rule against the model. Returns 1 if the output is exactly the model's. */
static int against(int rule, const unsigned *in, unsigned sent, score *a) {
    unsigned want[64], got = 0, same = 1;
    const int equal = model(in, sent, want);
    go(&P, rule, &R), a->runs++, a->sent += sent, a->equal += (unsigned)equal;
    if (R.kind != REST) { a->refused++, a->refused_equal += (unsigned)equal; return 0; }
    a->waited += R.waits != 0, a->merged += R.merged != 0;
    for (unsigned t = 0; t < GL; t++)
        if (R.act[t] >> SITE_TN & 1) { same &= got < sent && want[got] == t; got++; }
    same &= got == sent, a->out += got, a->same += same;
    return (int)same;
}
static void report(const char *name, int rule, const score *a) {
    fprintf(OUT, "%s h %u P %u rule %s runs %llu refused %llu same-as-the-model %llu model-has-two-times-equal %llu refused-and-those %llu pulses-in %llu pulses-out %llu "
            "runs-with-a-wait %llu runs-with-a-merge %llu\n", name, GHT, GP, RULE[rule], a->runs, a->refused, a->same, a->equal, a->refused_equal, a->sent, a->out, a->waited, a->merged);
}
static int govern(unsigned h, unsigned period) {
    static const unsigned start[] = {0, 10, 22}, gmax[] = {4, 10, 0, 0};
    unsigned raw[64], in[64], want[64];
    GHT = h, GP = period, GL = 2048 / (h + 4) < SG_TICKS ? 2048 / (h + 4) : SG_TICKS;
    if (h < 1 || h > 5 || GP % 2 || GP < 3 * h + 6 || GP > 40) return 2;
    const unsigned cap = (1u << h) - 1, fit = (GL - 60) / GP, n = cap < fit ? cap : fit;
    score four[3] = {{0}}, band[3] = {{0}}, even[3] = {{0}}, any[3] = {{0}}, slow[3] = {{0}};
    unsigned long long constant = 0, merge_wrong_where_refused = 0, refused_all = 0;
    rng = 20261227u + 100 * h + GP;
    /* Factor of four. */
    for (unsigned sp = 2; sp <= 8; sp += 2)
        for (unsigned k = 0; k < 3; k++) {
            for (unsigned i = 0; i < n; i++) raw[i] = start[k] + i * sp;
            const unsigned sent = governor(raw, n, in);
            unsigned row = sent == n;
            const int same = against(RUNTIME, in, sent, &four[RUNTIME]);
            unsigned outs = 0, first = 0, prev = 0;
            for (unsigned t = 0; R.kind == REST && t < GL; t++)
                if (R.act[t] >> SITE_TN & 1) {
                    if (!outs) first = t; else row &= t == prev + GP;
                    prev = t, outs++;
                }
            row &= outs == n && first == start[k] + h + 1, constant += same && row;
            fprintf(OUT, "four h %u P %u spacing %u start %u in %u %s out %u first-output %u each-P-after-the-last %u\n", h, GP, sp, start[k], sent, KIND[R.kind], outs, first, row);
            against(WAIT, in, sent, &four[WAIT]), against(MERGE, in, sent, &four[MERGE]);
        }
    for (int r = 0; r < 3; r++) report("factor-of-four", r, &four[r]);
    fprintf(OUT, "factor-of-four h %u P %u pulses %u runs-exactly-constant %llu of %llu\n", h, GP, n, constant, four[RUNTIME].runs);
    /* Drawn streams: in the band; even ticks, any gap; any ticks. */
    for (unsigned kind = 0; kind < 3; kind++) {
        score *a = kind == 0 ? band : kind == 1 ? even : any;
        const unsigned step = kind == 2 ? 1 : 2;
        for (unsigned c = 0; c < 300; c++) {
            const unsigned np = 1 + draw(n), pick = draw(4), g = kind == 0 ? (GP - 2 < 8 ? GP - 2 : 8) : pick == 2 ? 2 * GP : pick == 3 ? 3 * GP : gmax[pick];
            raw[0] = step * draw(GP / step);
            for (unsigned i = 1; i < np; i++) raw[i] = raw[i - 1] + step * (1 + draw(g / step));
            const unsigned sent = governor(raw, np, in);
            const int ok = against(RUNTIME, in, sent, &a[RUNTIME]), refused = R.kind != REST;
            if (!ok && !refused) fprintf(OUT, "not-the-model kind %u first-tick %u pulses %u\n", kind, raw[0], sent);
            against(WAIT, in, sent, &a[WAIT]);
            const int merge_ok = against(MERGE, in, sent, &a[MERGE]);
            refused_all += (unsigned)refused, merge_wrong_where_refused += refused && !merge_ok;
        }
        for (int r = 0; r < 3; r++) report(kind == 0 ? "in-the-band" : kind == 1 ? "even-ticks-any-gap" : "any-ticks", r, &a[r]);
    }
    fprintf(OUT, "drawn h %u P %u runs-the-runtime-refuses %llu of-those-wrong-under-the-merge-rule %llu\n", h, GP, refused_all, merge_wrong_where_refused);
    /* Slower than the clock. */
    for (unsigned k = 0; k < 4; k++) {
        const unsigned sp = k == 0 ? GP : k == 1 ? GP + 2 : k == 2 ? 2 * GP : 2 * GP + 6;
        for (unsigned i = 0; i < 5; i++) raw[i] = i * sp;
        const unsigned sent = governor(raw, 5, in);
        unsigned right = 1, got = 0;
        against(RUNTIME, in, sent, &slow[RUNTIME]);
        for (unsigned t = 0; R.kind == REST && t < GL; t++)
            if (R.act[t] >> SITE_TN & 1) { right &= got < sent && t == in[got] + h + 1; got++; }
        right &= got == sent && R.kind == REST;
        fprintf(OUT, "slow h %u P %u spacing %u in %u %s out %u each-h-plus-1-after-its-pulse %u\n", h, GP, sp, sent, KIND[R.kind], got, right);
        against(WAIT, in, sent, &slow[WAIT]), against(MERGE, in, sent, &slow[MERGE]);
    }
    for (int r = 0; r < 3; r++) report("slower-than-the-clock", r, &slow[r]);
    /* Filling. */
    for (unsigned i = 0; i < cap + 4; i++) raw[i] = 2 + 2 * i;
    const unsigned sent = governor(raw, cap + 4, in);
    model(in, sent, want);
    for (int r = 0; r < 3; r++) {
        unsigned got = 0, prev = 0, least = 0, most = 0;
        go(&P, r, &R);
        for (unsigned t = 0; R.kind == REST && t < GL; t++)
            if (R.act[t] >> SITE_TN & 1) {
                const unsigned gap = t - prev;
                if (got && (!least || gap < least)) least = gap;
                if (got && gap > most) most = gap;
                prev = t, got++;
            }
        fprintf(OUT, "filling h %u P %u rule %s in %u holds %u %s out %u least-gap %u greatest-gap %u last-output %u last-wire-lands %u\n", h, GP, RULE[r], sent, cap, KIND[R.kind], got,
                least, most, prev, GL - h - 5);
    }
    /* Idle. */
    governor(raw, 0, in), go(&P, RUNTIME, &R);
    unsigned idle = 0;
    for (unsigned t = 0; R.kind == REST && t < GL; t++) idle += (unsigned)__builtin_popcount(R.act[t]);
    fprintf(OUT, "idle h %u P %u %s visits-to-any-site %u\n", h, GP, KIND[R.kind], idle);
    fprintf(OUT, "program h %u P %u sites %u standing-wires %u links %u ticks %u holds %u first-output-after %u\n", h, GP, P.sites, h + 4, P.nl, GL, cap, h + 1);
    witness("govern");
    return 0;
}

int main(int argc, char **argv) {
    int rc = 2;
    OUT = stdout;
    if (argc > 3 && !strcmp(argv[1], "dump")) DUMP = (unsigned)atoi(argv[2]), OUT = stderr, argv += 2, argc -= 2;
    sg_open(&RT[0], SG_SCALAR), sg_open(&RT[1], SG_NEON);
    if (argc >= 10 && !strcmp(argv[1], "search")) rc = search(argc - 2, argv + 2);
    else if (argc == 3 && !strcmp(argv[1], "two") && !strcmp(argv[2], "wires")) rc = two_wires();
    else if (argc == 3 && !strcmp(argv[1], "two") && !strcmp(argv[2], "routed")) rc = two_routed();
    else if (argc == 3 && !strcmp(argv[1], "two") && !strcmp(argv[2], "meeting")) rc = two_meeting();
    else if (argc == 3 && !strcmp(argv[1], "two") && !strcmp(argv[2], "doubler")) rc = two_doubler();
    else if (argc == 5 && !strcmp(argv[1], "both") && atoi(argv[2]) >= 2 && atoi(argv[2]) <= 3 && atoi(argv[3]) >= 2 && atoi(argv[3]) <= 3 && atoi(argv[4]) >= 1 && atoi(argv[4]) <= 4)
        rc = both((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]));
    else if (argc == 4 && !strcmp(argv[1], "govern")) rc = govern((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]));
    if (rc == 2)
        fprintf(stderr, "usage: governor [dump N] search P DMAX MAXW ONE-IN SLICE SLICES W H [W H [W H]] | two wires|routed|meeting|doubler | both W H DMAX | govern H P\n");
    sg_close(RT[0]), sg_close(RT[1]);
    return rc;
}
