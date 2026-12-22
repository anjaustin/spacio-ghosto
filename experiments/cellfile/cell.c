/* A cell as a file, for journal/cell_file.md: a structure, a digest of what
 * the cell does on every declared case, and a digest of the file.
 *
 *   cell make-gates GATES PREFIX      one file per line of a gates list
 *   cell make-scale SCALE PREFIX      the four-key lesson and query
 *   cell make-nest NEST PREFIX        the eight-key query
 *   cell verify FILE BACKEND          exit 0 if accepted, 1 if refused
 *   cell time FILE BACKEND LOOPS      in-process times, medians of 9
 *   cell tamper FILE                  every single bit, at three levels
 *   cell exits FILE                   the exhaust of every case, for journal/exhaust.md
 *   cell faults FILE BACKEND [list]   every runnable one-bit variant, for journal/exhaust_faults.md
 *   cell grains FILE                  coarser exhausts, for journal/exhaust_bounds.md
 *   cell pairs FILE BACKEND SHARD SHARDS [list]   every two-bit variant of the cell sections
 *   cell time-exits FILE LOOPS        the time to compute every exhaust
 *
 * Built against the library's parts for its SHA-256, which sg.h does not export. */
#define _POSIX_C_SOURCE 200809L
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { MAXG = 8, MAXF = 64, MAXC = 16, MAXL = 128, MAXR = 8, MAXH = 8, MAXT = 8, MAXS = 256, MAXBITS = 7,
       HEAD = 16, TAIL = 64, MAXFILE = 16384, SECTIONS = 9 };
enum { ACCEPT, R_PARSE, R_FILE_DIGEST, R_BUILD, R_RUN, R_OUTCOME, REASONS };
static const char *const reason_name[] = {"accepted", "parse", "file digest", "build", "a run failed", "outcome digest"};
static const char *const section_name[] = {"header", "grids", "fixed pulses", "conditional pulses", "links", "records",
                                           "protected", "taps", "starts"};
typedef struct { uint16_t tick, site; uint8_t bit, value; } cond;
typedef struct {
    unsigned ticks, grids, bits, fixed, conds, links, records, holds, taps, starts, sites;
    uint8_t grid[MAXG][2];
    uint16_t pulse[MAXF][2];
    cond when[MAXC];
    uint16_t link[MAXL][4], record[MAXR], hold[MAXH][3], tap[MAXT][2];
    sg_plane start[MAXS];
} cell;

static void put16(uint8_t **o, unsigned v) { *(*o)++ = (uint8_t)v; *(*o)++ = (uint8_t)(v >> 8); }
static unsigned get16(const uint8_t **i) { unsigned v = (*i)[0] | (unsigned)(*i)[1] << 8; *i += 2; return v; }
static unsigned state_bytes(const cell *c) { return (c->sites + 7) / 8; }
static unsigned plane_byte(const sg_plane *x, unsigned i) { return (unsigned)(x->w[i / 8] >> 8 * (i % 8)) & 255; }

static size_t structure(const cell *c, uint8_t *out) {
    uint8_t *o = out;
    memcpy(o, "SGC1", 4), o += 4;
    put16(&o, c->ticks);
    *o++ = (uint8_t)c->grids, *o++ = (uint8_t)c->bits, *o++ = (uint8_t)c->fixed, *o++ = (uint8_t)c->conds;
    *o++ = (uint8_t)c->links, *o++ = (uint8_t)c->records, *o++ = (uint8_t)c->holds, *o++ = (uint8_t)c->taps;
    put16(&o, c->starts);
    for (unsigned i = 0; i < c->grids; i++) *o++ = c->grid[i][0], *o++ = c->grid[i][1];
    for (unsigned i = 0; i < c->fixed; i++) put16(&o, c->pulse[i][0]), put16(&o, c->pulse[i][1]);
    for (unsigned i = 0; i < c->conds; i++)
        put16(&o, c->when[i].tick), put16(&o, c->when[i].site), *o++ = c->when[i].bit, *o++ = c->when[i].value;
    for (unsigned i = 0; i < c->links; i++) for (unsigned k = 0; k < 4; k++) put16(&o, c->link[i][k]);
    for (unsigned i = 0; i < c->records; i++) put16(&o, c->record[i]);
    for (unsigned i = 0; i < c->holds; i++) for (unsigned k = 0; k < 3; k++) put16(&o, c->hold[i][k]);
    for (unsigned i = 0; i < c->taps; i++) put16(&o, c->tap[i][0]), put16(&o, c->tap[i][1]);
    for (unsigned i = 0; i < c->starts; i++) for (unsigned b = 0; b < state_bytes(c); b++) *o++ = (uint8_t)plane_byte(&c->start[i], b);
    return (size_t)(o - out);
}

/* n is the length of the structure alone. sect[k] is where section k starts. */
static int parse(const uint8_t *buf, size_t n, cell *c, size_t sect[SECTIONS + 1]) {
    const uint8_t *i = buf;
    if (n < HEAD || memcmp(i, "SGC1", 4)) return 0;
    i += 4;
    sect[0] = 0;
    c->ticks = get16(&i);
    c->grids = *i++, c->bits = *i++, c->fixed = *i++, c->conds = *i++;
    c->links = *i++, c->records = *i++, c->holds = *i++, c->taps = *i++;
    c->starts = get16(&i);
    if (!c->grids || c->grids > MAXG || c->bits > MAXBITS || c->fixed > MAXF || c->conds > MAXC || c->links > MAXL ||
        c->records > MAXR || c->holds > MAXH || c->taps > MAXT || !c->starts || c->starts > MAXS)
        return 0;
    size_t fixed_part = HEAD + 2u * c->grids + 4u * c->fixed + 6u * c->conds + 8u * c->links + 2u * c->records +
                        6u * c->holds + 4u * c->taps;
    if (n < fixed_part) return 0;
    sect[1] = (size_t)(i - buf);
    c->sites = 0;
    for (unsigned k = 0; k < c->grids; k++) {
        c->grid[k][0] = *i++, c->grid[k][1] = *i++;
        c->sites += (unsigned)c->grid[k][0] * c->grid[k][1];
    }
    if (!c->sites || c->sites > SG_SITES || n != fixed_part + (size_t)c->starts * state_bytes(c)) return 0;
    sect[2] = (size_t)(i - buf);
    for (unsigned k = 0; k < c->fixed; k++) c->pulse[k][0] = (uint16_t)get16(&i), c->pulse[k][1] = (uint16_t)get16(&i);
    sect[3] = (size_t)(i - buf);
    for (unsigned k = 0; k < c->conds; k++) {
        c->when[k].tick = (uint16_t)get16(&i), c->when[k].site = (uint16_t)get16(&i);
        c->when[k].bit = *i++, c->when[k].value = *i++;
        if (c->when[k].bit >= c->bits || c->when[k].value > 1) return 0;
    }
    sect[4] = (size_t)(i - buf);
    for (unsigned k = 0; k < c->links; k++) for (unsigned q = 0; q < 4; q++) c->link[k][q] = (uint16_t)get16(&i);
    sect[5] = (size_t)(i - buf);
    for (unsigned k = 0; k < c->records; k++) c->record[k] = (uint16_t)get16(&i);
    sect[6] = (size_t)(i - buf);
    for (unsigned k = 0; k < c->holds; k++) for (unsigned q = 0; q < 3; q++) c->hold[k][q] = (uint16_t)get16(&i);
    sect[7] = (size_t)(i - buf);
    for (unsigned k = 0; k < c->taps; k++) c->tap[k][0] = (uint16_t)get16(&i), c->tap[k][1] = (uint16_t)get16(&i);
    sect[8] = (size_t)(i - buf);
    for (unsigned k = 0; k < c->starts; k++) {
        c->start[k] = (sg_plane){{0}};
        for (unsigned b = 0; b < state_bytes(c); b++) c->start[k].w[b / 8] |= (uint64_t)*i++ << 8 * (b % 8);
        for (unsigned s = c->sites; s < 8 * state_bytes(c); s++) if (has(&c->start[k], s)) return 0;
    }
    sect[9] = (size_t)(i - buf);
    return 1;
}

static sg_program *build(const cell *c) {
    sg_program *p = sg_program_new(c->ticks);
    sg_error e = p ? SG_OK : SG_INVALID;
    for (unsigned i = 0; !e && i < c->grids; i++) e = sg_grid(p, c->grid[i][0], c->grid[i][1]);
    for (unsigned i = 0; !e && i < c->fixed; i++) e = sg_drive(p, c->pulse[i][0], c->pulse[i][1]);
    for (unsigned i = 0; !e && i < c->links; i++) e = sg_wire(p, c->link[i][0], c->link[i][1], c->link[i][2], c->link[i][3]);
    for (unsigned i = 0; !e && i < c->records; i++) e = sg_record(p, c->record[i]);
    for (unsigned i = 0; !e && i < c->holds; i++) e = sg_freeze(p, c->hold[i][0], c->hold[i][1], c->hold[i][2]);
    if (e) { sg_program_free(p); return NULL; }
    return p;
}

/* Every start with every input value, 128 runs a call. Each case adds its
 * status, tap bits and final switches to the digest, and to table if given.
 * Returns ACCEPT, R_BUILD if the call itself is refused, or R_RUN. */
static int run(sg_runtime *rt, const cell *c, const sg_program *p, sg_sha *h, uint8_t *table) {
    const unsigned values = 1u << c->bits, cases = c->starts << c->bits, sb = state_bytes(c), each = 2 + sb;
    sg_point in[MAXC], taps[MAXT];
    for (unsigned i = 0; i < c->conds; i++) {
        in[i] = (sg_point){c->when[i].tick, c->when[i].site, {{0, 0}}};
        for (unsigned lane = 0; lane < SG_LANES; lane++)
            if (((lane & (values - 1)) >> c->when[i].bit & 1) == c->when[i].value) in[i].lanes.w[lane / 64] |= bit(lane);
    }
    int failed = 0;
    for (unsigned first = 0; first < cases; first += SG_LANES) {
        unsigned n = cases - first < SG_LANES ? cases - first : SG_LANES;
        sg_plane initial[SG_LANES], final[SG_LANES];
        sg_error status[SG_LANES];
        uint8_t out[SG_LANES * (2 + SG_SITES / 8)], *o = out;
        for (unsigned lane = 0; lane < n; lane++) initial[lane] = c->start[(first + lane) >> c->bits];
        for (unsigned i = 0; i < c->taps; i++) taps[i] = (sg_point){c->tap[i][0], c->tap[i][1], {{0, 0}}};
        if (sg_execute_lanes(rt, p, initial, n, in, c->conds, taps, c->taps, final, status)) return R_BUILD;
        for (unsigned lane = 0; lane < n; lane++) {
            unsigned seen = 0;
            for (unsigned i = 0; i < c->taps; i++) seen |= (unsigned)(taps[i].lanes.w[lane / 64] >> lane % 64 & 1) << i;
            failed |= status[lane] != SG_OK;
            *o++ = (uint8_t)status[lane], *o++ = (uint8_t)seen;
            for (unsigned b = 0; b < sb; b++) *o++ = (uint8_t)plane_byte(&final[lane], b);
        }
        sg_sha_add(h, out, (size_t)n * each);
        if (table) memcpy(table + (size_t)first * each, out, (size_t)n * each);
    }
    return failed ? R_RUN : ACCEPT;
}

static sg_digest digest_of(const uint8_t *buf, size_t n) {
    sg_sha h;
    sg_sha_start(&h);
    sg_sha_add(&h, buf, n);
    return sg_sha_end(&h);
}

/* Fills outcome with the digest of what the structure does, when it runs. */
static int outcome_of(sg_runtime *rt, const uint8_t *buf, size_t n, sg_digest *outcome, uint8_t *table, cell *c) {
    size_t sect[SECTIONS + 1];
    if (!parse(buf, n, c, sect)) return R_PARSE;
    sg_program *p = build(c);
    if (!p) return R_BUILD;
    sg_sha h;
    sg_sha_start(&h);
    int r = run(rt, c, p, &h, table);
    sg_program_free(p);
    *outcome = sg_sha_end(&h);
    return r;
}

static int verify(sg_runtime *rt, const uint8_t *buf, size_t n) {
    static cell c;
    if (n < HEAD + TAIL) return R_PARSE;
    sg_digest file = digest_of(buf, n - 32), outcome;
    if (memcmp(&file, buf + n - 32, 32)) return R_FILE_DIGEST;
    int r = outcome_of(rt, buf, n - TAIL, &outcome, NULL, &c);
    if (r) return r;
    return memcmp(&outcome, buf + n - TAIL, 32) ? R_OUTCOME : ACCEPT;
}

/* Structure in buf, of length n: appends both digests. */
static size_t seal(sg_runtime *rt, uint8_t *buf, size_t n, uint8_t *table) {
    static cell c;
    sg_digest outcome;
    int r = outcome_of(rt, buf, n, &outcome, table, &c);
    if (r) { fprintf(stderr, "seal: %s\n", reason_name[r]); exit(1); }
    memcpy(buf + n, &outcome, 32);
    sg_digest file = digest_of(buf, n + 32);
    memcpy(buf + n + 32, &file, 32);
    return n + TAIL;
}

static size_t load(const char *path, uint8_t *buf) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(2); }
    size_t n = fread(buf, 1, MAXFILE, f);
    if (n == MAXFILE || fclose(f)) { fprintf(stderr, "%s: too long or unreadable\n", path); exit(2); }
    return n;
}
static void save(const char *path, const uint8_t *buf, size_t n) {
    FILE *f = fopen(path, "wb");
    if (!f || fwrite(buf, 1, n, f) != n || fclose(f)) { perror(path); exit(2); }
}
static sg_runtime *open_backend(const char *name) {
    sg_runtime *rt;
    sg_error rc = sg_open(&rt, !strcmp(name, "scalar") ? SG_SCALAR : SG_NEON);
    if (rc) { fprintf(stderr, "%s: %s\n", name, sg_error_text(rc)); exit(2); }
    return rt;
}
#ifdef __aarch64__
#define HOST "neon"
#else
#define HOST "scalar"
#endif

static int by_slot(const void *a, const void *b) {
    const cond *x = a, *y = b;
    return x->tick != y->tick ? (int)x->tick - (int)y->tick : (int)x->site - (int)y->site;
}
static int by_tick(const void *a, const void *b) { return (int)((const uint16_t *)a)[0] - (int)((const uint16_t *)b)[0]; }
static void add_cond(cell *c, unsigned tick, unsigned site, unsigned input, unsigned value) {
    c->when[c->conds++] = (cond){(uint16_t)tick, (uint16_t)site, (uint8_t)input, (uint8_t)value};
}
static void add_link(cell *c, unsigned tick, unsigned site, unsigned later, unsigned dest) {
    uint16_t l[4] = {(uint16_t)tick, (uint16_t)site, (uint16_t)later, (uint16_t)dest};
    memcpy(c->link[c->links++], l, sizeof l);
}
static void add_pulse(cell *c, unsigned tick, unsigned site) { c->pulse[c->fixed][0] = (uint16_t)tick, c->pulse[c->fixed++][1] = (uint16_t)site; }
static void add_tap(cell *c, unsigned tick, unsigned site) { c->tap[c->taps][0] = (uint16_t)tick, c->tap[c->taps++][1] = (uint16_t)site; }

/* Seals and writes a cell; the table of its outcomes is left in table. */
static uint8_t table[MAXS << MAXBITS][2 + SG_SITES / 8];
static void emit(sg_runtime *rt, cell *c, const char *prefix, const char *label, const char *name, unsigned right) {
    uint8_t buf[MAXFILE];
    char path[512];
    qsort(c->when, c->conds, sizeof *c->when, by_slot);
    qsort(c->tap, c->taps, sizeof *c->tap, by_tick);
    size_t n = seal(rt, buf, structure(c, buf), NULL);
    snprintf(path, sizeof path, "%s%s.cell", prefix, label);
    save(path, buf, n);
    unsigned cases = c->starts << c->bits;
    printf("{\"file\": \"%s\", \"name\": \"%s\", \"bytes\": %zu, \"structure_bytes\": %zu, \"digest_bytes\": %d, "
           "\"sites\": %u, \"ticks\": %u, \"fixed_pulses\": %u, \"conditional_pulses\": %u, \"links\": %u, \"taps\": %u, "
           "\"starts\": %u, \"input_bits\": %u, \"cases\": %u, \"table_bits\": %u, \"intent_cases_right\": %u}\n",
           path, name, n, n - TAIL, TAIL, c->sites, c->ticks, c->fixed, c->conds, c->links, c->taps, c->starts, c->bits,
           cases, cases * (c->taps + c->sites), right);
}
/* The table of a cell that is not yet sealed, for the checks of intent. */
static void outcomes(sg_runtime *rt, cell *c) {
    static uint8_t flat[(MAXS << MAXBITS) * (2 + SG_SITES / 8)];
    uint8_t buf[MAXFILE];
    static cell again;
    sg_digest d;
    qsort(c->when, c->conds, sizeof *c->when, by_slot);
    qsort(c->tap, c->taps, sizeof *c->tap, by_tick);
    int r = outcome_of(rt, buf, structure(c, buf), &d, flat, &again);
    if (r) { fprintf(stderr, "outcomes: %s\n", reason_name[r]); exit(1); }
    unsigned each = 2 + state_bytes(c);
    for (unsigned i = 0; i < c->starts << c->bits; i++) memcpy(table[i], flat + (size_t)i * each, each);
}
static int final_is(const cell *c, unsigned i, const sg_plane *want) {
    for (unsigned b = 0; b < state_bytes(c); b++) if (table[i][2 + b] != plane_byte(want, b)) return 0;
    return !table[i][0];
}

typedef struct { unsigned n, t[16], s[16]; } pulses;
static int read_pulses(FILE *f, pulses *x) {
    if (fscanf(f, "%u", &x->n) != 1 || x->n > 16) return 0;
    for (unsigned k = 0; k < x->n; k++) if (fscanf(f, "%u %u", &x->t[k], &x->s[k]) != 2) return 0;
    return 1;
}

static int make_gates(const char *path, const char *prefix) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 2; }
    sg_runtime *rt = open_backend(HOST);
    char name[32], label[16];
    unsigned w, h, bits, line = 0;
    while (fscanf(f, " %31[^|]|%u %u %u", name, &w, &h, &bits) == 4) {
        static cell c;
        memset(&c, 0, sizeof c);
        c.ticks = 12, c.grids = 1, c.bits = 2, c.starts = 1, c.sites = w * h;
        c.grid[0][0] = (uint8_t)w, c.grid[0][1] = (uint8_t)h;
        c.start[0].w[0] = bits;
        for (unsigned k = 0; k < 3; k++) {
            pulses x;
            if (!read_pulses(f, &x)) return 2;
            for (unsigned i = 0; i < x.n; i++) {
                if (k) add_cond(&c, x.t[i], x.s[i], k - 1, 1);
                else add_pulse(&c, x.t[i], x.s[i]);
            }
        }
        unsigned nl, l[4], ot, os, fn, right = 0;
        if (fscanf(f, "%u", &nl) != 1 || nl > 1) return 2;
        if (nl && fscanf(f, "%u %u %u %u", &l[0], &l[1], &l[2], &l[3]) != 4) return 2;
        if (nl) add_link(&c, l[0], l[1], l[2], l[3]);
        if (fscanf(f, "%u %u %u", &ot, &os, &fn) != 3) return 2;
        add_tap(&c, ot, os);
        outcomes(rt, &c);
        for (unsigned v = 0; v < 4; v++) right += table[v][1] == (fn >> v & 1) && final_is(&c, v, &c.start[0]);
        snprintf(label, sizeof label, "%u", line++);
        emit(rt, &c, prefix, label, name, right);
    }
    fclose(f);
    sg_close(rt);
    return 0;
}

enum { OP = 12, D = 9 };
static void layout2(sg_plane *out, unsigned cells, uint64_t state, unsigned base, const unsigned word[2]) {
    *out = (sg_plane){{0}};
    for (unsigned c = 0; c < cells; c++) {
        unsigned m = (unsigned)(state >> 2 * c & 3), v = base | (m & 1) << word[0] | (m >> 1 & 1) << word[1];
        for (unsigned x = 0; x < D; x++) if (v >> x & 1) put(out, D * c + x);
    }
}
static void links_from(cell *c, unsigned tick, unsigned site, const pulses *x, unsigned off) {
    for (unsigned k = 0; k < x->n; k++) add_link(c, tick, site, OP + x->t[k], off + x->s[k]);
}

/* As experiments/routing/scale_run.c builds them, with the key as two input bits: 0 is w, 1 is r. */
static int make_scale(const char *path, const char *prefix) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 2; }
    unsigned base = 0, word[2] = {0, 0}, lk[2][4], nl;
    pulses gate = {0}, shared = {0}, k0 = {0}, k1 = {0}, lcomp = {0}, qcomp = {0};
    char entry[24];
    while (fscanf(f, "%23s", entry) == 1) {
        int ok;
        if (!strcmp(entry, "layout")) ok = fscanf(f, "%u %u %u", &base, &word[0], &word[1]) == 3;
        else if (!strcmp(entry, "gate")) ok = read_pulses(f, &gate);
        else if (!strcmp(entry, "shared")) ok = read_pulses(f, &shared);
        else if (!strcmp(entry, "k0")) ok = read_pulses(f, &k0);
        else if (!strcmp(entry, "k1")) ok = read_pulses(f, &k1);
        else if (!strcmp(entry, "lesson_complement")) ok = read_pulses(f, &lcomp);
        else if (!strcmp(entry, "query_complement")) ok = read_pulses(f, &qcomp);
        else if (!strcmp(entry, "links"))
            ok = fscanf(f, "%u", &nl) == 1 && nl == 2 &&
                 fscanf(f, "%u %u %u %u %u %u %u %u", &lk[0][0], &lk[0][1], &lk[0][2], &lk[0][3], &lk[1][0], &lk[1][1],
                        &lk[1][2], &lk[1][3]) == 8;
        else ok = 0;
        if (!ok) { fprintf(stderr, "bad entry %s\n", entry); return 2; }
    }
    fclose(f);
    sg_runtime *rt = open_backend(HOST);
    static const unsigned W_YES[2] = {0, 1}, W_NO[2] = {4, 1}, R_YES[2] = {0, D + 1}, R_NO[2] = {4, D + 1};
    for (unsigned kind = 0; kind < 2; kind++) {
        static cell c;
        memset(&c, 0, sizeof c);
        c.ticks = 24, c.grids = 2, c.bits = 2, c.starts = 16, c.sites = 2 * D;
        c.grid[0][0] = c.grid[0][1] = c.grid[1][0] = c.grid[1][1] = 3;
        for (unsigned s = 0; s < 16; s++) layout2(&c.start[s], 2, s, base, word);
        for (unsigned g = 0; g < 2; g++) for (unsigned k = 0; k < gate.n; k++) add_pulse(&c, gate.t[k], g * D + gate.s[k]);
        add_cond(&c, 0, 1, 0, 1), add_cond(&c, 4, 1, 0, 0), add_cond(&c, 0, D + 1, 1, 1), add_cond(&c, 4, D + 1, 1, 0);
        for (unsigned g = 0; g < 2; g++) {
            unsigned off = g * D;
            const unsigned *mine = g ? R_YES : R_NO, *other = g ? R_NO : R_YES;
            if (kind == 0) {
                links_from(&c, mine[0], mine[1], &shared, off);
                links_from(&c, other[0], other[1], &lcomp, off);
                links_from(&c, W_NO[0], W_NO[1], &k0, off);
                links_from(&c, W_YES[0], W_YES[1], &k1, off);
                for (unsigned k = 0; k < 2; k++) add_link(&c, OP + lk[k][0], off + lk[k][1], OP + lk[k][2], off + lk[k][3]);
            } else {
                links_from(&c, mine[0], mine[1], &gate, off);
                links_from(&c, other[0], other[1], &qcomp, off);
                add_link(&c, W_YES[0], W_YES[1], OP + 0, off + 1);
                add_link(&c, W_NO[0], W_NO[1], OP + 4, off + 1);
                add_tap(&c, OP + 6, off + 8);
            }
        }
        outcomes(rt, &c);
        unsigned right = 0;
        for (unsigned i = 0; i < 64; i++) {
            unsigned s = i >> 2, w = i & 1, r = i >> 1 & 1, m = s >> 2 * r & 3;
            sg_plane want;
            if (kind == 0) {
                unsigned after = (m & ~(1u << w)) | w << w; /* key 0 clears, key 1 sets */
                layout2(&want, 2, (s & ~(3u << 2 * r)) | after << 2 * r, base, word);
                right += final_is(&c, i, &want);
            } else {
                right += final_is(&c, i, &c.start[s]) && (unsigned)(table[i][1] != 0) == (m >> w & 1);
            }
        }
        emit(rt, &c, prefix, kind ? "query4" : "lesson4", kind ? "four-key query" : "four-key lesson", right);
    }
    sg_close(rt);
    return 0;
}

/* As experiments/routing/nest_run.c builds it: input bit 0 is w, bits 1 and 2 the address. */
static int make_nest(const char *path, const char *prefix) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return 2; }
    unsigned K = 0, base = 0, word[2] = {0, 0}, junk[9];
    pulses gate = {0}, skip, qx[3] = {{0}}, qy[3] = {{0}};
    char entry[24];
    while (fscanf(f, "%23s", entry) == 1) {
        int ok;
        if (!strcmp(entry, "bits")) ok = fscanf(f, "%u", &K) == 1 && K == 2;
        else if (!strcmp(entry, "layout")) ok = fscanf(f, "%u %u %u", &base, &word[0], &word[1]) == 3;
        else if (!strcmp(entry, "gate")) ok = read_pulses(f, &gate);
        else if (!strncmp(entry, "query_x", 7)) ok = read_pulses(f, &qx[entry[7] - '0']);
        else if (!strncmp(entry, "query_y", 7)) ok = read_pulses(f, &qy[entry[7] - '0']);
        else if (!strcmp(entry, "links"))
            ok = fscanf(f, "%u %u %u %u %u %u %u %u %u", &junk[0], &junk[1], &junk[2], &junk[3], &junk[4], &junk[5],
                        &junk[6], &junk[7], &junk[8]) == 9;
        else ok = read_pulses(f, &skip);
        if (!ok) { fprintf(stderr, "bad entry %s\n", entry); return 2; }
    }
    fclose(f);
    sg_runtime *rt = open_backend(HOST);
    static cell c;
    memset(&c, 0, sizeof c);
    const unsigned cells = 1u << K;
    c.ticks = 24, c.grids = cells, c.bits = 1 + K, c.starts = 256, c.sites = cells * D;
    for (unsigned g = 0; g < cells; g++) c.grid[g][0] = c.grid[g][1] = 3;
    for (unsigned s = 0; s < 256; s++) layout2(&c.start[s], cells, s, base, word);
    for (unsigned g = 0; g <= K; g++) {
        for (unsigned k = 0; k < gate.n; k++) add_pulse(&c, gate.t[k], D * g + gate.s[k]);
        add_cond(&c, 0, D * g + 1, g, 1), add_cond(&c, 4, D * g + 1, g, 0);
    }
    for (unsigned g = 0; g < cells; g++) {
        for (unsigned b = 0; b < K; b++) {
            unsigned mine = g >> b & 1;
            links_from(&c, mine ? 0 : 4, D * (1 + b) + 1, &qx[b], D * g);
            links_from(&c, mine ? 4 : 0, D * (1 + b) + 1, &qy[b], D * g);
        }
        add_link(&c, 0, 1, OP + 0, D * g + 1);
        add_link(&c, 4, 1, OP + 4, D * g + 1);
        add_tap(&c, OP + 6, D * g + 8);
    }
    outcomes(rt, &c);
    unsigned right = 0;
    for (unsigned i = 0; i < 2048; i++) {
        unsigned s = i >> 3, w = i & 1, r = i >> 1 & 3;
        right += final_is(&c, i, &c.start[s]) && (unsigned)(table[i][1] != 0) == (s >> 2 * r >> w & 1);
    }
    emit(rt, &c, prefix, "query8", "eight-key query", right);
    sg_close(rt);
    return 0;
}

static uint64_t ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}
static double median9(double *x) {
    for (int i = 1; i < 9; i++) for (int j = i; j > 0 && x[j - 1] > x[j]; j--) { double t = x[j]; x[j] = x[j - 1]; x[j - 1] = t; }
    return x[4];
}
#define TIME(out, loops, stmt) do { double rep_[9]; for (int r_ = 0; r_ < 9; r_++) { uint64_t t0_ = ns(); \
    for (unsigned i_ = 0; i_ < (loops); i_++) { stmt; } rep_[r_] = (double)(ns() - t0_) / (loops); } out = median9(rep_); } while (0)

static int time_file(const char *path, const char *backend, unsigned loops) {
    static uint8_t buf[MAXFILE];
    static cell c;
    size_t n = load(path, buf), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(backend);
    if (verify(rt, buf, n)) { fprintf(stderr, "%s: refused\n", path); return 1; }
    double whole, digest, building, running;
    volatile unsigned sink = 0;
    TIME(whole, loops, sink += (unsigned)verify(rt, buf, n));
    TIME(digest, loops, { sg_digest d = digest_of(buf, n - 32); sink += d.b[0]; });
    if (!parse(buf, n - TAIL, &c, sect)) return 1;
    TIME(building, loops, { sg_program *p = build(&c); sink += p != NULL; sg_program_free(p); });
    sg_program *p = build(&c);
    TIME(running, loops, { sg_sha h; sg_sha_start(&h); sink += (unsigned)run(rt, &c, p, &h, NULL); sg_digest d = sg_sha_end(&h); sink += d.b[0]; });
    printf("{\"file\": \"%s\", \"backend\": \"%s\", \"cases\": %u, \"ns_median_of_9\": {\"verify\": %.0f, \"file_digest\": %.0f, "
           "\"build\": %.0f, \"run_and_outcome_digest\": %.0f}, \"ns_per_case\": %.1f}\n",
           path, backend, c.starts << c.bits, whole, digest, building, running, whole / (c.starts << c.bits));
    sg_close(rt);
    return 0;
}

static int tamper(const char *path) {
    static uint8_t orig[MAXFILE], buf[MAXFILE];
    static cell c;
    size_t n = load(path, orig), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(HOST);
    if (verify(rt, orig, n) || !parse(orig, n - TAIL, &c, sect)) { fprintf(stderr, "%s: refused as it is\n", path); return 1; }
    unsigned long long l1[REASONS] = {0}, l2[REASONS] = {0}, l3[REASONS] = {0}, l3_changed = 0, l3_same = 0;
    unsigned long long l2_accepted_in[SECTIONS] = {0}, l3_accepted_in[SECTIONS] = {0}, bits_in[SECTIONS] = {0};
    for (size_t i = 0; i < 8 * n; i++) {
        memcpy(buf, orig, n);
        buf[i / 8] ^= (uint8_t)(1u << i % 8);
        l1[verify(rt, buf, n)]++;
    }
    const size_t m = n - TAIL;
    for (size_t i = 0; i < 8 * m; i++) {
        unsigned where = 0;
        while (where + 1 < SECTIONS && i / 8 >= sect[where + 1]) where++;
        bits_in[where]++;
        memcpy(buf, orig, n);
        buf[i / 8] ^= (uint8_t)(1u << i % 8);
        sg_digest file = digest_of(buf, n - 32);
        memcpy(buf + n - 32, &file, 32);
        int r = verify(rt, buf, n);
        l2[r]++;
        l2_accepted_in[where] += r == ACCEPT;
        /* The forger runs the changed cell and signs what it does. */
        sg_digest outcome;
        static cell changed;
        r = outcome_of(rt, buf, m, &outcome, NULL, &changed);
        if (!r) {
            memcpy(buf + m, &outcome, 32);
            file = digest_of(buf, n - 32);
            memcpy(buf + n - 32, &file, 32);
            r = verify(rt, buf, n);
            if (r == ACCEPT) {
                l3_accepted_in[where]++;
                if (memcmp(&outcome, orig + m, 32)) l3_changed++;
                else l3_same++;
            }
        }
        l3[r]++;
    }
    printf("{\"file\": \"%s\", \"bytes\": %zu, \"level1_bits\": %zu, \"level1\": {", path, n, 8 * n);
    for (int r = 0; r < REASONS; r++) printf("%s\"%s\": %llu", r ? ", " : "", reason_name[r], l1[r]);
    printf("},\n \"structure_bits\": %zu, \"level2\": {", 8 * m);
    for (int r = 0; r < REASONS; r++) printf("%s\"%s\": %llu", r ? ", " : "", reason_name[r], l2[r]);
    printf("}, \"level2_accepted_by_section\": {");
    for (int s = 0; s < SECTIONS; s++) printf("%s\"%s\": \"%llu of %llu\"", s ? ", " : "", section_name[s], l2_accepted_in[s], bits_in[s]);
    printf("},\n \"level3\": {");
    for (int r = 0; r < REASONS; r++) printf("%s\"%s\": %llu", r ? ", " : "", reason_name[r], l3[r]);
    printf("}, \"level3_accepted_same_outcomes\": %llu, \"level3_accepted_changed_outcomes\": %llu, \"level3_accepted_by_section\": {",
           l3_same, l3_changed);
    for (int s = 0; s < SECTIONS; s++) printf("%s\"%s\": %llu", s ? ", " : "", section_name[s], l3_accepted_in[s]);
    printf("}}\n");
    sg_close(rt);
    return 0;
}

/* An exit is a tick, a site and a direction: the site is active and its
 * switch points off the edge of its grid. One line of counts per file:
 * cases, distinct exhausts, starts whose input values all differ, the fewest
 * and the most distinct exhausts over the starts for one input value,
 * exhausts shared by cases with different tap bits, exhausts shared by cases
 * with different final switches, and the fewest and most exits in a case. */
typedef struct {
    uint8_t exhaust[32], timeless[32], placeless[32], tap, final[SG_SITES / 8];
    unsigned start, value, exits, way[2];
} witness;
static int by_exhaust(const void *a, const void *b) { return memcmp(a, b, 32); }
/* Every case of a cell, one sg_execute each, for its exits. Returns 0 if all ran.
 * With grains, also the coarser exhausts of journal/exhaust_bounds.md. With ref,
 * sets in flags where a case differs from ref's (1 answer, 2 final switches,
 * 4 exhaust) and stops once the outcome and the exhaust have both differed. */
static int witnesses(sg_runtime *rt, const cell *c, witness *w, int grains, const witness *ref, unsigned *flags) {
    static uint16_t at_site[SG_SITES][2], on_tick[SG_TICKS][2];
    static sg_step trace[SG_TICKS];
    uint8_t north[SG_SITES] = {0}, east[SG_SITES] = {0};
    for (unsigned g = 0, at = 0; g < c->grids; g++) {
        unsigned gw = c->grid[g][0], size = gw * c->grid[g][1];
        for (unsigned k = 0; k < size; k++) north[at + k] = k + gw >= size, east[at + k] = k % gw == gw - 1;
        at += size;
    }
    for (unsigned v = 0; v < 1u << c->bits; v++) {
        sg_program *p = build(c);
        int bad = !p;
        for (unsigned i = 0; !bad && i < c->conds; i++)
            bad = (v >> c->when[i].bit & 1) == c->when[i].value && sg_drive(p, c->when[i].tick, c->when[i].site);
        for (unsigned i = 0; !bad && i < c->taps; i++) bad = c->tap[i][0] >= c->ticks || c->tap[i][1] >= c->sites;
        for (unsigned s = 0; !bad && s < c->starts; s++) {
            witness *x = &w[s << c->bits | v];
            memset(x, 0, sizeof *x);
            x->start = s, x->value = v;
            if (sg_execute(rt, p, &c->start[s], trace, SG_TICKS, NULL)) { bad = 1; break; }
            sg_sha h;
            sg_sha_start(&h);
            for (unsigned t = 0; t < c->ticks; t++) {
                const sg_plane *before = t ? &trace[t - 1].bits : &c->start[s];
                for (unsigned i = 0; i < c->sites; i++) {
                    unsigned b = has(before, i);
                    if (!has(&trace[t].active, i) || !(b ? east[i] : north[i])) continue;
                    uint8_t e[5] = {(uint8_t)t, (uint8_t)(t >> 8), (uint8_t)i, (uint8_t)(i >> 8), (uint8_t)b};
                    sg_sha_add(&h, e, sizeof e);
                    x->exits++, x->way[b]++;
                    if (grains) at_site[i][b]++, on_tick[t][b]++;
                }
            }
            sg_digest d = sg_sha_end(&h);
            memcpy(x->exhaust, &d, 32);
            if (grains) {
                /* only the places and ticks that have exits, so that an empty exhaust is the same in every cell */
                sg_sha_start(&h);
                for (unsigned i = 0; i < c->sites; i++)
                    for (unsigned b = 0; b < 2; b++) {
                        uint16_t e[3] = {(uint16_t)i, (uint16_t)b, at_site[i][b]};
                        if (e[2]) sg_sha_add(&h, e, sizeof e);
                        at_site[i][b] = 0;
                    }
                d = sg_sha_end(&h);
                memcpy(x->timeless, &d, 32);
                sg_sha_start(&h);
                for (unsigned t = 0; t < c->ticks; t++)
                    for (unsigned b = 0; b < 2; b++) {
                        uint16_t e[3] = {(uint16_t)t, (uint16_t)b, on_tick[t][b]};
                        if (e[2]) sg_sha_add(&h, e, sizeof e);
                        on_tick[t][b] = 0;
                    }
                d = sg_sha_end(&h);
                memcpy(x->placeless, &d, 32);
            }
            for (unsigned i = 0; i < c->taps; i++) x->tap |= (uint8_t)(has(&trace[c->tap[i][0]].active, c->tap[i][1]) << i);
            for (unsigned b = 0; b < state_bytes(c); b++) x->final[b] = (uint8_t)plane_byte(&trace[c->ticks - 1].bits, b);
            if (!ref) continue;
            const witness *r = &ref[s << c->bits | v];
            *flags |= (unsigned)(x->tap != r->tap) | (unsigned)(memcmp(x->final, r->final, sizeof x->final) != 0) << 1 |
                      (unsigned)(memcmp(x->exhaust, r->exhaust, 32) != 0) << 2;
            if (*flags & 3 && *flags & 4) { sg_program_free(p); return 0; }
        }
        sg_program_free(p);
        if (bad) return 1;
    }
    return 0;
}

static int exits(const char *path) {
    static uint8_t buf[MAXFILE];
    static cell c;
    static witness w[MAXS << MAXBITS];
    size_t n = load(path, buf), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(HOST);
    if (verify(rt, buf, n) || !parse(buf, n - TAIL, &c, sect)) { fprintf(stderr, "%s: refused\n", path); return 1; }
    if (witnesses(rt, &c, w, 0, NULL, NULL)) return 1;
    const unsigned values = 1u << c.bits, cases = c.starts << c.bits;
    unsigned starts_apart = 0, fewest = cases, most = 0, least_exits = ~0u, most_exits = 0;
    for (unsigned s = 0; s < c.starts; s++) {
        unsigned apart = 1;
        for (unsigned a = 0; a < values; a++) for (unsigned b = a + 1; b < values; b++)
            apart &= memcmp(w[s << c.bits | a].exhaust, w[s << c.bits | b].exhaust, 32) != 0;
        starts_apart += apart;
    }
    for (unsigned v = 0; v < values; v++) {
        unsigned distinct = 0;
        for (unsigned a = 0; a < c.starts; a++) {
            unsigned first = 1;
            for (unsigned b = 0; b < a; b++) first &= memcmp(w[a << c.bits | v].exhaust, w[b << c.bits | v].exhaust, 32) != 0;
            distinct += first;
        }
        if (distinct < fewest) fewest = distinct;
        if (distinct > most) most = distinct;
    }
    for (unsigned i = 0; i < cases; i++) {
        if (w[i].exits < least_exits) least_exits = w[i].exits;
        if (w[i].exits > most_exits) most_exits = w[i].exits;
    }
    qsort(w, cases, sizeof *w, by_exhaust);
    unsigned distinct = 0, mixed_tap = 0, mixed_final = 0;
    for (unsigned i = 0; i < cases;) {
        unsigned j = i, tap = 0, fin = 0;
        for (; j < cases && !memcmp(w[j].exhaust, w[i].exhaust, 32); j++)
            tap |= w[j].tap != w[i].tap, fin |= memcmp(w[j].final, w[i].final, sizeof w[i].final) != 0;
        distinct++, mixed_tap += tap, mixed_final += fin;
        i = j;
    }
    const char *name = strrchr(path, '/');
    printf("%s %u %u %u %u %u %u %u %u %u\n", name ? name + 1 : path, cases, distinct, starts_apart, fewest, most, mixed_tap,
           mixed_final, least_exits, most_exits);
    sg_close(rt);
    return 0;
}

/* For journal/exhaust_faults.md: every single-bit flip of the structure that
 * still reads, builds and runs on every case, against the original, case by
 * case. With "list", one line per variant: bit, section, then 1 where the
 * answer, the final switches and the exhaust differ on some case (or
 * "cases" if their number changed). Otherwise one line of counts per section:
 * variants, a different number of cases, caught by answer, by final, by
 * exhaust, by outcome and exhaust, by outcome only, by exhaust only, by neither. */
static int faults(const char *path, const char *backend, int list) {
    static const char *const where_name[] = {"ticks", "header", "grids", "fixed", "conditional", "links", "records",
                                             "protected", "taps", "starts"};
    static uint8_t orig[MAXFILE], buf[MAXFILE];
    static cell c, changed;
    static witness w0[MAXS << MAXBITS], w1[MAXS << MAXBITS];
    size_t n = load(path, orig), sect[SECTIONS + 1], other[SECTIONS + 1];
    sg_runtime *rt = open_backend(backend);
    if (verify(rt, orig, n) || !parse(orig, n - TAIL, &c, sect) || witnesses(rt, &c, w0, 0, NULL, NULL)) return 1;
    const size_t m = n - TAIL;
    const unsigned cases = c.starts << c.bits;
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    unsigned long long count[10][9] = {{0}}, disagree = 0;
    for (size_t i = 0; i < 8 * m; i++) {
        unsigned where = 0;
        while (where + 1 < SECTIONS && i / 8 >= sect[where + 1]) where++;
        where = where ? where + 1 : i / 8 == 4 || i / 8 == 5 ? 0 : 1;
        memcpy(buf, orig, m);
        buf[i / 8] ^= (uint8_t)(1u << i % 8);
        sg_digest outcome;
        if (outcome_of(rt, buf, m, &outcome, NULL, &changed)) continue;
        if (!parse(buf, m, &changed, other) || witnesses(rt, &changed, w1, 0, NULL, NULL)) { disagree++; continue; }
        unsigned long long *k = count[where];
        k[0]++;
        if (changed.starts << changed.bits != cases) {
            k[1]++;
            if (list) printf("%s %zu %s cases\n", name, i, where_name[where]);
            continue;
        }
        unsigned tap = 0, fin = 0, ex = 0;
        for (unsigned q = 0; q < cases; q++) {
            tap |= w0[q].tap != w1[q].tap;
            fin |= memcmp(w0[q].final, w1[q].final, sizeof w0[q].final) != 0;
            ex |= memcmp(w0[q].exhaust, w1[q].exhaust, 32) != 0;
        }
        unsigned out = tap | fin;
        k[2] += tap, k[3] += fin, k[4] += ex, k[5] += out && ex, k[6] += out && !ex, k[7] += !out && ex, k[8] += !out && !ex;
        if (list) printf("%s %zu %s %u %u %u\n", name, i, where_name[where], tap, fin, ex);
    }
    if (!list)
        for (unsigned s = 0; s < 10; s++) {
            if (!count[s][0]) continue;
            printf("%s %s", name, where_name[s]);
            for (unsigned q = 0; q < 9; q++) printf(" %llu", count[s][q]);
            printf("\n");
        }
    if (disagree) { fprintf(stderr, "%s: %llu variants ran in a batch and not alone\n", path, disagree); return 1; }
    sg_close(rt);
    return 0;
}

/* The rest is for journal/exhaust_bounds.md. A grain is how much of the
 * exhaust of a case is kept: 0 full, 1 timeless, 2 placeless, 3 two counts,
 * 4 one count. */
enum { GRAINS = 5 };
static int grain_differs(const witness *a, const witness *b, int g) {
    switch (g) {
    case 0: return memcmp(a->exhaust, b->exhaust, 32) != 0;
    case 1: return memcmp(a->timeless, b->timeless, 32) != 0;
    case 2: return memcmp(a->placeless, b->placeless, 32) != 0;
    case 3: return a->way[0] != b->way[0] || a->way[1] != b->way[1];
    default: return a->exits != b->exits;
    }
}
/* One line: cases | distinct values of each grain | single-bit faults of the
 * cell that run, and those that change the outcome | caught by each grain |
 * outcome changed and missed by each grain | times a grain caught what a
 * finer one missed. */
static int grains(const char *path) {
    static uint8_t orig[MAXFILE], buf[MAXFILE];
    static cell c, changed;
    static witness w0[MAXS << MAXBITS], w1[MAXS << MAXBITS];
    size_t n = load(path, orig), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(HOST);
    if (verify(rt, orig, n) || !parse(orig, n - TAIL, &c, sect) || witnesses(rt, &c, w0, 1, NULL, NULL)) return 1;
    const size_t m = n - TAIL;
    const unsigned cases = c.starts << c.bits;
    const char *name = strrchr(path, '/');
    printf("%s %u |", name ? name + 1 : path, cases);
    for (int g = 0; g < GRAINS; g++) {
        unsigned distinct = 0;
        for (unsigned a = 0; a < cases; a++) {
            unsigned first = 1;
            for (unsigned b = 0; first && b < a; b++) first = (unsigned)grain_differs(&w0[a], &w0[b], g);
            distinct += first;
        }
        printf(" %u", distinct);
    }
    unsigned variants = 0, wrong = 0, caught[GRAINS] = {0}, missed[GRAINS] = {0}, disorder = 0;
    for (size_t i = 8 * sect[1]; i < 8 * sect[5]; i++) {
        memcpy(buf, orig, m);
        buf[i / 8] ^= (uint8_t)(1u << i % 8);
        sg_digest outcome;
        if (outcome_of(rt, buf, m, &outcome, NULL, &changed)) continue;
        if (witnesses(rt, &changed, w1, 1, NULL, NULL)) return 1;
        unsigned out = 0, d[GRAINS] = {0};
        for (unsigned q = 0; q < cases; q++) {
            out |= w0[q].tap != w1[q].tap || memcmp(w0[q].final, w1[q].final, sizeof w0[q].final);
            for (int g = 0; g < GRAINS; g++) d[g] |= (unsigned)grain_differs(&w0[q], &w1[q], g);
        }
        variants++, wrong += out;
        for (int g = 0; g < GRAINS; g++) caught[g] += d[g], missed[g] += out && !d[g];
        disorder += ((d[1] | d[2]) && !d[0]) || (d[3] && !(d[1] && d[2])) || (d[4] && !d[3]);
    }
    printf(" | %u %u |", variants, wrong);
    for (int g = 0; g < GRAINS; g++) printf(" %u", caught[g]);
    printf(" |");
    for (int g = 0; g < GRAINS; g++) printf(" %u", missed[g]);
    printf(" | %u\n", disorder);
    sg_close(rt);
    return 0;
}

/* Every pair of bits of the cell sections with first bit in this shard,
 * flipped together. A line per pair that runs if listing, then one line:
 * pairs tried, ran, caught by outcome and exhaust, by outcome only, by
 * exhaust only, by neither. */
static int pairs(const char *path, const char *backend, unsigned shard, unsigned shards, int list) {
    static const char *const class_name[] = {"neither", "outcome", "exhaust", "both"};
    static uint8_t orig[MAXFILE], buf[MAXFILE];
    static cell c, changed;
    static witness w0[MAXS << MAXBITS], w1[MAXS << MAXBITS];
    size_t n = load(path, orig), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(backend);
    if (verify(rt, orig, n) || !parse(orig, n - TAIL, &c, sect) || witnesses(rt, &c, w0, 0, NULL, NULL)) return 1;
    const size_t m = n - TAIL;
    const char *name = strrchr(path, '/');
    name = name ? name + 1 : path;
    unsigned long long tried = 0, ran = 0, count[4] = {0};
    memcpy(buf, orig, m);
    for (size_t i = 8 * sect[1]; i < 8 * sect[5]; i++) {
        if (i % shards != shard) continue;
        buf[i / 8] ^= (uint8_t)(1u << i % 8);
        for (size_t j = i + 1; j < 8 * sect[5]; j++) {
            buf[j / 8] ^= (uint8_t)(1u << j % 8);
            sg_digest outcome;
            unsigned flags = 0;
            tried++;
            if (!outcome_of(rt, buf, m, &outcome, NULL, &changed)) {
                if (witnesses(rt, &changed, w1, 0, w0, &flags)) return 1;
                unsigned k = (flags & 3 ? 1u : 0u) | (flags & 4 ? 2u : 0u);
                ran++, count[k]++;
                if (list) printf("%s %zu %zu %s\n", name, i, j, class_name[k]);
            }
            buf[j / 8] ^= (uint8_t)(1u << j % 8);
        }
        buf[i / 8] ^= (uint8_t)(1u << i % 8);
    }
    printf("total %s %u/%u %llu %llu %llu %llu %llu %llu\n", name, shard, shards, tried, ran, count[3], count[1], count[2], count[0]);
    sg_close(rt);
    return 0;
}

static int by_time(const void *a, const void *b) { return (*(const double *)a > *(const double *)b) - (*(const double *)a < *(const double *)b); }
/* Median of nine timings, in nanoseconds, of the exhaust of every case. */
static int time_exits(const char *path, unsigned loops) {
    static uint8_t buf[MAXFILE];
    static cell c;
    static witness w[MAXS << MAXBITS];
    size_t n = load(path, buf), sect[SECTIONS + 1];
    sg_runtime *rt = open_backend(HOST);
    if (verify(rt, buf, n) || !parse(buf, n - TAIL, &c, sect)) return 1;
    double t[9];
    for (int r = 0; r < 9; r++) {
        struct timespec a, b;
        clock_gettime(CLOCK_MONOTONIC, &a);
        for (unsigned k = 0; k < loops; k++)
            if (witnesses(rt, &c, w, 0, NULL, NULL)) return 1;
        clock_gettime(CLOCK_MONOTONIC, &b);
        t[r] = ((double)(b.tv_sec - a.tv_sec) * 1e9 + (double)(b.tv_nsec - a.tv_nsec)) / loops;
    }
    qsort(t, 9, sizeof *t, by_time);
    const char *name = strrchr(path, '/');
    printf("%s exhaust_ns %.0f (least %.0f, most %.0f) cases %u\n", name ? name + 1 : path, t[4], t[0], t[8], c.starts << c.bits);
    sg_close(rt);
    return 0;
}

int main(int argc, char **argv) {
    if (argc == 4 && !strcmp(argv[1], "make-gates")) return make_gates(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "make-scale")) return make_scale(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "make-nest")) return make_nest(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "verify")) {
        static uint8_t buf[MAXFILE];
        size_t n = load(argv[2], buf);
        sg_runtime *rt = open_backend(argv[3]);
        int r = verify(rt, buf, n);
        printf("%s: %s\n", argv[2], reason_name[r]);
        sg_close(rt);
        return r != ACCEPT;
    }
    if (argc == 5 && !strcmp(argv[1], "time")) return time_file(argv[2], argv[3], (unsigned)strtoul(argv[4], NULL, 10));
    if (argc == 3 && !strcmp(argv[1], "tamper")) return tamper(argv[2]);
    if (argc == 3 && !strcmp(argv[1], "exits")) return exits(argv[2]);
    if (argc == 3 && !strcmp(argv[1], "grains")) return grains(argv[2]);
    if ((argc == 6 || argc == 7) && !strcmp(argv[1], "pairs"))
        return pairs(argv[2], argv[3], (unsigned)atoi(argv[4]), (unsigned)atoi(argv[5]), argc == 7);
    if (argc == 4 && !strcmp(argv[1], "time-exits")) return time_exits(argv[2], (unsigned)atoi(argv[3]));
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "faults")) return faults(argv[2], argv[3], argc == 5);
    fprintf(stderr, "usage: cell make-gates GATES PREFIX | make-scale SCALE PREFIX | make-nest NEST PREFIX |\n"
                    "            verify FILE BACKEND | time FILE BACKEND LOOPS | tamper FILE | exits FILE |\n"
                    "            faults FILE BACKEND [list] | grains FILE | pairs FILE BACKEND SHARD SHARDS [list] |\n"
                    "            time-exits FILE LOOPS\n");
    return 2;
}
