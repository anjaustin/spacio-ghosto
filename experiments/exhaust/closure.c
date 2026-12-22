/* For journal/exhaust_closure.md. Built on the cell tool, whose reader, builder
 * and observers it uses as they are: that file is included whole, with its
 * main set aside.
 *
 *   closure lanes-check FILE            exhaust through sg_execute_lanes against traces
 *   closure time FILE LOOPS             cost of each way to the exhaust
 *   closure one FILE BACKEND SHARD SHARDS   every one-element change
 *   closure beyond FILE < "i j" lines   bit variants on starts beyond the declared ones (j < 0: one bit) */
#define main cell_main
#include "../cellfile/cell.c"
#undef main

static witness w0[MAXS << MAXBITS], w1[MAXS << MAXBITS];

static void edges(const cell *c, uint8_t *north, uint8_t *east) {
    for (unsigned g = 0, at = 0; g < c->grids; g++) {
        unsigned gw = c->grid[g][0], size = gw * c->grid[g][1];
        for (unsigned k = 0; k < size; k++) north[at + k] = k + gw >= size, east[at + k] = k % gw == gw - 1;
        at += size;
    }
}

/* The exhaust of every case from taps on every edge site on every tick. A
 * switch changes only when a pulse visits, so the way out of an edge site is
 * its starting bit flipped once for each earlier visit. Fills each[case] with
 * the digest witnesses() gives, if each is not NULL, and all with one digest
 * of the whole. Returns 0 if every case ran. */
static int lanes_exhaust(sg_runtime *rt, const cell *c, uint8_t (*each)[32], sg_digest *all) {
    static sg_point taps[SG_TICKS * 64];
    static sg_sha lane_sha[SG_LANES];
    uint8_t north[SG_SITES] = {0}, east[SG_SITES] = {0};
    uint16_t edge[SG_SITES];
    unsigned nedge = 0;
    edges(c, north, east);
    for (unsigned i = 0; i < c->sites; i++) if (north[i] || east[i]) edge[nedge++] = (uint16_t)i;
    if ((size_t)nedge * c->ticks > sizeof taps / sizeof *taps) return 1;
    const unsigned values = 1u << c->bits, cases = c->starts << c->bits, ntaps = nedge * c->ticks;
    sg_point in[MAXC];
    for (unsigned i = 0; i < c->conds; i++) {
        in[i] = (sg_point){c->when[i].tick, c->when[i].site, {{0, 0}}};
        for (unsigned lane = 0; lane < SG_LANES; lane++)
            if (((lane & (values - 1)) >> c->when[i].bit & 1) == c->when[i].value) in[i].lanes.w[lane / 64] |= bit(lane);
    }
    sg_program *p = build(c);
    if (!p) return 1;
    sg_sha whole;
    sg_sha_start(&whole);
    int bad = 0;
    for (unsigned first = 0; !bad && first < cases; first += SG_LANES) {
        unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
        sg_plane initial[SG_LANES];
        sg_error status[SG_LANES];
        sg_lanes way[SG_SITES];
        for (unsigned lane = 0; lane < n; lane++) initial[lane] = c->start[(first + lane) >> c->bits];
        for (unsigned t = 0, k = 0; t < c->ticks; t++)
            for (unsigned e = 0; e < nedge; e++) taps[k++] = (sg_point){(uint16_t)t, edge[e], {{0, 0}}};
        if (sg_execute_lanes(rt, p, initial, n, in, c->conds, taps, ntaps, NULL, status)) { bad = 1; break; }
        for (unsigned lane = 0; lane < n; lane++) bad |= status[lane] != SG_OK;
        for (unsigned e = 0; e < nedge; e++) {
            way[e] = (sg_lanes){{0, 0}};
            for (unsigned lane = 0; lane < n; lane++) if (has(&initial[lane], edge[e])) way[e].w[lane / 64] |= bit(lane);
        }
        if (each) for (unsigned lane = 0; lane < n; lane++) sg_sha_start(&lane_sha[lane]);
        for (unsigned t = 0, k = 0; t < c->ticks; t++)
            for (unsigned e = 0; e < nedge; e++, k++) {
                const unsigned i = edge[e];
                uint64_t out[2][2]; /* [direction][word] */
                for (unsigned q = 0; q < 2; q++) {
                    uint64_t active = taps[k].lanes.w[q];
                    out[0][q] = north[i] ? active & ~way[e].w[q] : 0;
                    out[1][q] = east[i] ? active & way[e].w[q] : 0;
                    way[e].w[q] ^= active;
                }
                for (unsigned b = 0; b < 2; b++) {
                    if (!(out[b][0] | out[b][1])) continue;
                    uint64_t rec[3] = {(uint64_t)t << 32 | i << 1 | b, out[b][0], out[b][1]};
                    sg_sha_add(&whole, rec, sizeof rec);
                    if (!each) continue;
                    uint8_t ev[5] = {(uint8_t)t, (uint8_t)(t >> 8), (uint8_t)i, (uint8_t)(i >> 8), (uint8_t)b};
                    for (unsigned lane = 0; lane < n; lane++)
                        if (out[b][lane / 64] >> lane % 64 & 1) sg_sha_add(&lane_sha[lane], ev, sizeof ev);
                }
            }
        if (each) for (unsigned lane = 0; lane < n; lane++) {
            sg_digest d = sg_sha_end(&lane_sha[lane]);
            memcpy(each[first + lane], &d, 32);
        }
    }
    sg_program_free(p);
    *all = sg_sha_end(&whole);
    return bad;
}

static int lanes_check(const char *path) {
    static uint8_t orig[MAXFILE], buf[MAXFILE], each[MAXS << MAXBITS][32];
    static cell c, changed;
    size_t n = load(path, orig), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(HOST);
    if (verify(rt, orig, n) || !parse(orig, n - TAIL, &c, sect)) return 1;
    const size_t m = n - TAIL;
    unsigned long long cells = 0, cases = 0, differ = 0, refused = 0;
    for (size_t i = 0; i <= 8 * m; i++) { /* the last round is the file as it is */
        memcpy(buf, orig, m);
        if (i < 8 * m) buf[i / 8] ^= (uint8_t)(1u << i % 8);
        sg_digest outcome, all;
        if (outcome_of(rt, buf, m, &outcome, NULL, &changed) || witnesses(rt, &changed, w1, 0, NULL, NULL)) continue;
        if (lanes_exhaust(rt, &changed, each, &all)) { refused++; continue; }
        cells++;
        for (unsigned q = 0; q < changed.starts << changed.bits; q++) cases++, differ += memcmp(each[q], w1[q].exhaust, 32) != 0;
    }
    const char *name = strrchr(path, '/');
    printf("%s cells %llu cases %llu differ %llu refused %llu\n", name ? name + 1 : path, cells, cases, differ, refused);
    sg_close(rt);
    return 0;
}

static int by_ns(const void *a, const void *b) { return (*(const double *)a > *(const double *)b) - (*(const double *)a < *(const double *)b); }
static double now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}
static int time_ways(const char *path, unsigned loops) {
    static uint8_t buf[MAXFILE];
    static cell c;
    size_t n = load(path, buf), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(HOST);
    if (verify(rt, buf, n) || !parse(buf, n - TAIL, &c, sect)) return 1;
    double t[4][9];
    sg_digest all;
    int bad = 0;
    for (int r = 0; r < 9; r++) {
        double a = now_ns();
        for (unsigned k = 0; k < loops; k++) bad |= verify(rt, buf, n);
        double b = now_ns();
        for (unsigned k = 0; k < loops; k++) bad |= lanes_exhaust(rt, &c, NULL, &all);
        double d = now_ns();
        for (unsigned k = 0; k < loops; k++) bad |= verify(rt, buf, n) | lanes_exhaust(rt, &c, NULL, &all);
        double e = now_ns();
        for (unsigned k = 0; k < loops; k++) bad |= witnesses(rt, &c, w1, 0, NULL, NULL);
        double f = now_ns();
        t[0][r] = (b - a) / loops, t[1][r] = (d - b) / loops, t[2][r] = (e - d) / loops, t[3][r] = (f - e) / loops;
    }
    if (bad) return 1;
    static const char *const label[] = {"verify", "lanes_exhaust", "verify_and_lanes_exhaust", "trace_exhaust"};
    const char *name = strrchr(path, '/');
    printf("%s", name ? name + 1 : path);
    for (int k = 0; k < 4; k++) {
        qsort(t[k], 9, sizeof(double), by_ns);
        printf(" | %s %.0f (%.0f to %.0f)", label[k], t[k][4], t[k][0], t[k][8]);
    }
    printf("\n");
    sg_close(rt);
    return 0;
}

/* -1 if the cell does not build or run every case; else 1 where an answer
 * differs from the original's, 2 a final switch, 4 the exhaust. Exact unless
 * both the outcome and the exhaust differ. */
static int judge(sg_runtime *rt, cell *x, unsigned cases) {
    qsort(x->when, x->conds, sizeof *x->when, by_slot);
    sg_program *p = build(x);
    if (!p) return -1;
    sg_sha h;
    sg_sha_start(&h);
    int r = run(rt, x, p, &h, NULL);
    sg_program_free(p);
    unsigned flags = 0;
    if (r || x->starts << x->bits != cases || witnesses(rt, x, w1, 0, w0, &flags)) return -1;
    return (int)flags;
}

enum { DELETE, MOVE_PULSE, MOVE_SOURCE, MOVE_DELIVERY, ADD_PULSE, ADD_LINK, KINDS };
static const char *const kind_name[KINDS] = {"delete", "move-pulse", "move-source", "move-delivery", "add-pulse", "add-link"};
static unsigned long long tally[KINDS][7], serial;
static unsigned shard, shards;
static int mine(void) { return serial++ % shards == shard; }
static void count(sg_runtime *rt, cell *x, unsigned cases, const char *name, int kind, char element, unsigned index,
                  unsigned a, unsigned b, unsigned c, unsigned d) {
    unsigned long long *k = tally[kind];
    k[0]++;
    int r = judge(rt, x, cases);
    if (r < 0) return;
    k[1]++;
    if (r & 3 && r & 4) k[2]++;
    else if (r & 3) {
        k[3]++, k[4] += r & 1;
        printf("escape %s %s %c %u %u %u %u %u %s\n", name, kind_name[kind], element, index, a, b, c, d,
               r & 1 ? "answer" : "final");
    } else if (r & 4) k[5]++;
    else k[6]++;
}

static int one(const char *path, const char *backend) {
    static uint8_t buf[MAXFILE];
    static cell c, x;
    size_t n = load(path, buf), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(backend);
    if (verify(rt, buf, n) || !parse(buf, n - TAIL, &c, sect) || witnesses(rt, &c, w0, 0, NULL, NULL)) return 1;
    const unsigned cases = c.starts << c.bits, T = c.ticks, S = c.sites;
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    for (unsigned k = 0; k < c.fixed; k++) {
        if (mine()) {
            x = c;
            memmove(x.pulse[k], x.pulse[k + 1], (--x.fixed - k) * sizeof *x.pulse);
            count(rt, &x, cases, name, DELETE, 'f', k, 0, 0, 0, 0);
        }
        for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++) {
            if ((t == c.pulse[k][0] && s == c.pulse[k][1]) || !mine()) continue;
            x = c, x.pulse[k][0] = (uint16_t)t, x.pulse[k][1] = (uint16_t)s;
            count(rt, &x, cases, name, MOVE_PULSE, 'f', k, t, s, 0, 0);
        }
    }
    for (unsigned k = 0; k < c.conds; k++) {
        if (mine()) {
            x = c;
            memmove(&x.when[k], &x.when[k + 1], (--x.conds - k) * sizeof *x.when);
            count(rt, &x, cases, name, DELETE, 'c', k, 0, 0, 0, 0);
        }
        for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++) {
            if ((t == c.when[k].tick && s == c.when[k].site) || !mine()) continue;
            x = c, x.when[k].tick = (uint16_t)t, x.when[k].site = (uint16_t)s;
            count(rt, &x, cases, name, MOVE_PULSE, 'c', k, t, s, 0, 0);
        }
    }
    for (unsigned k = 0; k < c.links; k++) {
        if (mine()) {
            x = c;
            memmove(x.link[k], x.link[k + 1], (--x.links - k) * sizeof *x.link);
            count(rt, &x, cases, name, DELETE, 'l', k, 0, 0, 0, 0);
        }
        for (unsigned end = 0; end < 2; end++)
            for (unsigned t = 0; t < T; t++) for (unsigned s = 0; s < S; s++) {
                if ((t == c.link[k][2 * end] && s == c.link[k][2 * end + 1]) || !mine()) continue;
                x = c, x.link[k][2 * end] = (uint16_t)t, x.link[k][2 * end + 1] = (uint16_t)s;
                count(rt, &x, cases, name, end ? MOVE_DELIVERY : MOVE_SOURCE, 'l', k, t, s, 0, 0);
            }
    }
    for (unsigned t = 0; c.fixed < MAXF && t < T; t++) for (unsigned s = 0; s < S; s++) {
        if (!mine()) continue;
        x = c, x.pulse[x.fixed][0] = (uint16_t)t, x.pulse[x.fixed++][1] = (uint16_t)s;
        count(rt, &x, cases, name, ADD_PULSE, 'f', c.fixed, t, s, 0, 0);
    }
    for (unsigned t = 0; c.links < MAXL && t < T; t++) for (unsigned s = 0; s < S; s++)
        for (unsigned t2 = 0; t2 < T; t2++) for (unsigned s2 = 0; s2 < S; s2++) {
            if (!mine()) continue;
            x = c;
            uint16_t l[4] = {(uint16_t)t, (uint16_t)s, (uint16_t)t2, (uint16_t)s2};
            memcpy(x.link[x.links++], l, sizeof l);
            count(rt, &x, cases, name, ADD_LINK, 'l', c.links, t, s, t2, s2);
        }
    for (int k = 0; k < KINDS; k++) {
        printf("total %s %s", name, kind_name[k]);
        for (int q = 0; q < 7; q++) printf(" %llu", tally[k][q]);
        printf("\n");
    }
    sg_close(rt);
    return 0;
}

/* One run of one case with everything an observer sees. */
typedef struct { sg_error status; unsigned tap, n; sg_plane final; uint32_t exit[SG_SITES]; } seen;
static void look(sg_runtime *rt, const sg_program *p, const cell *c, const uint8_t *north, const uint8_t *east,
                 const sg_plane *start, seen *o) {
    static sg_step trace[SG_TICKS];
    o->tap = o->n = 0;
    o->status = sg_execute(rt, p, start, trace, SG_TICKS, NULL);
    if (o->status) return;
    for (unsigned t = 0; t < c->ticks; t++) {
        const sg_plane *before = t ? &trace[t - 1].bits : start;
        for (unsigned i = 0; i < c->sites; i++) {
            unsigned b = has(before, i);
            if (has(&trace[t].active, i) && (b ? east[i] : north[i]) && o->n < SG_SITES) o->exit[o->n++] = t << 16 | i << 1 | b;
        }
    }
    for (unsigned i = 0; i < c->taps; i++) o->tap |= (unsigned)has(&trace[c->tap[i][0]].active, c->tap[i][1]) << i;
    o->final = trace[c->ticks - 1].bits;
}
static int programs(const cell *c, sg_program **p) {
    for (unsigned v = 0; v < 1u << c->bits; v++) {
        if (!(p[v] = build(c))) return 1;
        for (unsigned i = 0; i < c->conds; i++)
            if ((v >> c->when[i].bit & 1) == c->when[i].value && sg_drive(p[v], c->when[i].tick, c->when[i].site)) return 1;
    }
    return 0;
}
static int beyond(const char *path) {
    static uint8_t orig[MAXFILE], buf[MAXFILE];
    static cell c, x;
    static seen a, b;
    size_t n = load(path, orig), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(HOST);
    if (verify(rt, orig, n) || !parse(orig, n - TAIL, &c, sect)) return 1;
    const size_t m = n - TAIL;
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    uint8_t north[2][SG_SITES] = {{0}}, east[2][SG_SITES] = {{0}};
    sg_program *p[1 << MAXBITS], *q[1 << MAXBITS];
    edges(&c, north[0], east[0]);
    if (c.sites > 64 || programs(&c, p)) return 1;
    const unsigned long long all = c.sites <= 18 ? 1ull << c.sites : 65536;
    const uint64_t mask = c.sites == 64 ? ~0ull : (1ull << c.sites) - 1;
    long i, j;
    while (scanf("%ld %ld", &i, &j) == 2) {
        memcpy(buf, orig, m);
        buf[i / 8] ^= (uint8_t)(1u << i % 8);
        if (j >= 0) buf[j / 8] ^= (uint8_t)(1u << j % 8);
        if (!parse(buf, m, &x, sect) || x.sites != c.sites || x.bits != c.bits || programs(&x, q)) {
            printf("%s %ld %ld not comparable\n", name, i, j);
            continue;
        }
        memset(north[1], 0, sizeof north[1]), memset(east[1], 0, sizeof east[1]);
        edges(&x, north[1], east[1]);
        unsigned long long tested = 0, both_run = 0, status_differs = 0, differs = 0;
        uint64_t rng = 20261222;
        for (unsigned long long s = 0; s < all; s++) {
            rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
            sg_plane start = {{c.sites <= 18 ? s : rng & mask}};
            for (unsigned v = 0; v < 1u << c.bits; v++) {
                look(rt, p[v], &c, north[0], east[0], &start, &a);
                look(rt, q[v], &x, north[1], east[1], &start, &b);
                tested++;
                if (a.status != b.status) { status_differs++; continue; }
                if (a.status) continue;
                both_run++;
                differs += a.tap != b.tap || memcmp(&a.final, &b.final, sizeof a.final) || a.n != b.n ||
                           memcmp(a.exit, b.exit, a.n * sizeof *a.exit);
            }
        }
        printf("%s %ld %ld tested %llu both_run %llu status_differs %llu differs %llu\n", name, i, j, tested, both_run,
               status_differs, differs);
        for (unsigned v = 0; v < 1u << c.bits; v++) sg_program_free(q[v]);
    }
    sg_close(rt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "lanes-check")) return lanes_check(argv[2]);
    if (argc == 4 && !strcmp(argv[1], "time")) return time_ways(argv[2], (unsigned)atoi(argv[3]));
    if (argc == 6 && !strcmp(argv[1], "one")) {
        shard = (unsigned)atoi(argv[4]), shards = (unsigned)atoi(argv[5]);
        return shards && shard < shards ? one(argv[2], argv[3]) : 2;
    }
    if (argc == 3 && !strcmp(argv[1], "beyond")) return beyond(argv[2]);
    fprintf(stderr, "usage: closure lanes-check FILE | time FILE LOOPS | one FILE BACKEND SHARD SHARDS | beyond FILE\n");
    return 2;
}
