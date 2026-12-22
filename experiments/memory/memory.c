/* Memory layer experiment: many learners write labeled, replayable histories,
 * and one LCVDB index holds a fingerprint of every contribution.
 * The predictions and decision rules are in journal/memory_layer.md.
 *
 *   memory probe        time the signature of 16 contributions
 *   memory run DIR      the whole experiment; DIR must be an empty directory
 *   memory followup DIR diagnostics after the run, from the logs it left in DIR
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <pthread.h>
#include "sg.h"
#include "lcvdb.h"

enum { ROUNDS = 4096, DRAWS = 64, QUERIES = 512, TOP = 5, KEY = 38, THREADS = 8 };
enum { L3 = 8 * 3 * DRAWS };

typedef struct {
    uint32_t learner; /* 0..4095 for L1, then L3 */
    uint8_t seq;      /* entry position in the learner's log */
    sg_session s;
    uint64_t sig;
    int8_t fa[LCVDB_VEC_DIM], fk[LCVDB_VEC_DIM];
} contribution;

typedef struct {
    char path[600];
    uint32_t learner;
    unsigned entries, pin;
    uint64_t applied; /* the rounds applied, 12 bits each, and their count */
    sg_digest head;
} learner_log;

static contribution *cs;
static size_t nc;
static learner_log logs[ROUNDS + L3];
static size_t nlogs;
static sg_runtime *rt, *scalar;
static uint8_t questions[256];
static const uint8_t lesson[4] = {0xAA, 0xCC, 0xF0, 0x69};
static int8_t projection[LCVDB_VEC_DIM][512];
typedef struct { sg_runtime *rt; double seconds; uint64_t observes, refusals[16]; size_t first; } worker;
static worker main_worker;
static sg_step trace[SG_TICKS];

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}
static void must(sg_error e, const char *what) {
    if (e != SG_OK) { fprintf(stderr, "%s: %s\n", what, sg_error_text(e)); exit(1); }
}
static void fail(const char *what) { fprintf(stderr, "%s\n", what); exit(1); }
static uint32_t gen(uint32_t *x) { *x ^= *x << 13; *x ^= *x >> 17; *x ^= *x << 5; return *x; }
static sg_round unpack(unsigned r) {
    sg_round x;
    for (unsigned i = 0; i < 4; i++) x.samples[i] = (uint8_t)(r >> (3 * i) & 7);
    return x;
}
static unsigned clean(unsigned pin) {
    unsigned r = 0;
    for (unsigned i = 0; i < 4; i++) if (lesson[i] >> pin & 1) r |= 7u << (3 * i);
    return r;
}
static uint64_t mix(uint64_t h, const void *p, size_t n) {
    const uint8_t *b = p;
    while (n--) { h ^= *b++; h *= 1099511628211u; }
    return h;
}
static void ask(sg_runtime *r, const sg_session *s, uint8_t out[256]) {
    must(sg_query(r, s, questions, out, 256), "query");
}
static void answers(const sg_session *s, uint8_t out[256]) { ask(rt, s, out); }

/* The answers now, then the result code and the answers after each of the
 * 4,096 possible next rounds. */
static uint64_t signature(worker *w, const sg_session *s) {
    uint8_t out[256];
    ask(w->rt, s, out);
    uint64_t h = mix(1469598103934665603u, out, sizeof out);
    for (unsigned n = 0; n < ROUNDS; n++) {
        sg_session t = *s;
        sg_round r = unpack(n);
        double t0 = now();
        sg_error e = sg_observe(w->rt, &t, &r, 1, NULL);
        w->seconds += now() - t0;
        w->observes++;
        uint8_t code = (uint8_t)e;
        h = mix(h, &code, 1);
        if (e == SG_OK) { ask(w->rt, &t, out); h = mix(h, out, sizeof out); }
        else w->refusals[code & 15]++;
    }
    return h;
}

static void fingerprint_answers(const sg_session *s, int8_t v[LCVDB_VEC_DIM]) {
    uint8_t out[256];
    answers(s, out);
    for (unsigned d = 0; d < LCVDB_VEC_DIM; d++) {
        int sum = 0;
        for (unsigned j = 0; j < 512; j++)
            sum += projection[d][j] * ((out[j / 2] >> (j % 2) & 1) ? 1 : -1);
        sum /= 4;
        v[d] = (int8_t)(sum > 127 ? 127 : sum < -127 ? -127 : sum);
    }
}

/* Status, rounds held, the report of each round and the candidates: +40 or -40. */
static void fingerprint_knowledge(const sg_session *s, int8_t v[LCVDB_VEC_DIM]) {
    int on[KEY] = {0};
    if (s->status > 2 || s->rounds < 1 || s->rounds > 3) fail("unexpected session");
    on[s->status] = 1;
    on[2 + s->rounds] = 1;
    for (unsigned i = 0; i < 3; i++)
        for (unsigned p = 0; p < 8; p++)
            on[6 + 8 * i + p] = i < s->rounds && (s->reports[i] >> p & 1);
    for (unsigned p = 0; p < 8; p++) on[30 + p] = s->candidates >> p & 1;
    memset(v, 0, LCVDB_VEC_DIM);
    for (unsigned d = 0; d < KEY; d++) v[d] = on[d] ? 40 : -40;
}

static void add(uint32_t learner, unsigned seq, const sg_session *s) {
    contribution *c = &cs[nc++];
    c->learner = learner;
    c->seq = (uint8_t)seq;
    c->s = *s;
}

static int by_u64(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return x < y ? -1 : x > y;
}
static size_t distinct_u64(uint64_t *v, size_t n) {
    qsort(v, n, sizeof *v, by_u64);
    size_t d = 0;
    for (size_t i = 0; i < n; i++) d += i == 0 || v[i] != v[i - 1];
    return d;
}
static int by_digest(const void *a, const void *b) {
    return memcmp(((const learner_log *)a)->head.b, ((const learner_log *)b)->head.b, 32);
}

/* How many fingerprint groups mix contributions that know different things. */
static void groups(const char *name, int answers_key) {
    size_t mixed = 0, members = 0, keys = 0;
    char *seen = calloc(nc, 1);
    if (!seen) fail("memory");
    for (size_t i = 0; i < nc; i++) {
        if (seen[i]) continue;
        keys++;
        const int8_t *k = answers_key ? cs[i].fa : cs[i].fk;
        size_t size = 0, other = 0;
        for (size_t j = i; j < nc; j++) {
            const int8_t *l = answers_key ? cs[j].fa : cs[j].fk;
            if (memcmp(k, l, LCVDB_VEC_DIM)) continue;
            seen[j] = 1;
            size++;
            other += cs[j].sig != cs[i].sig;
        }
        if (other) { mixed++; members += size; }
    }
    free(seen);
    printf("  \"%s_fingerprints\": %zu, \"%s_groups_mixing_classes\": %zu, \"%s_contributions_in_mixed_groups\": %zu,\n",
           name, keys, name, mixed, name, members);
}

static void *work(void *arg) {
    worker *w = arg;
    for (size_t i = w->first; i < nc; i += THREADS) cs[i].sig = signature(w, &cs[i].s);
    return NULL;
}

static void *aligned(size_t n) {
    void *p = NULL;
    if (posix_memalign(&p, 64, n)) fail("memory");
    memset(p, 0, n);
    return p;
}

static size_t class_size(uint64_t sig) {
    size_t n = 0;
    for (size_t i = 0; i < nc; i++) n += cs[i].sig == sig;
    return n;
}

typedef struct { const char *name; lcvdb_t db; int answers_key; } index_t;

static void build(index_t *x) {
    lcvdb_init(&x->db, aligned(nc * 64), aligned(nc * 64), (uint32_t)nc);
    double t0 = now();
    for (size_t i = 0; i < nc; i++)
        if (lcvdb_insert(&x->db, x->answers_key ? cs[i].fa : cs[i].fk, (uint32_t)i) == LCVDB_INVALID_ID)
            fail("insert");
    printf("  \"%s_insert_seconds\": %.3f,\n", x->name, now() - t0);
}


/* Diagnostics added after the run, not part of the predictions: rebuild every
 * contribution from the stored logs, then explain the two failed predictions
 * and measure an index holding each distinct knowledge fingerprint once. */
static void followup(const char *dir) {
    for (unsigned i = 0; i < ROUNDS + L3; i++) {
        char path[600];
        if (i < ROUNDS) snprintf(path, sizeof path, "%s/L1-%04u.sgl", dir, i);
        else snprintf(path, sizeof path, "%s/L3-%04u.sgl", dir, i - ROUNDS);
        sg_log log = {path, NULL};
        sg_log_info info;
        must(sg_log_verify(NULL, &log, NULL, NULL, NULL, &info), "verify");
        for (unsigned seq = 0; seq < info.entries; seq++) {
            sg_entry e;
            must(sg_log_load(&log, seq, &e), "load");
            add(i, seq, &e.state);
        }
    }
    worker workers[THREADS];
    pthread_t threads[THREADS];
    memset(workers, 0, sizeof workers);
    for (size_t t = 0; t < THREADS; t++) {
        workers[t].first = t;
        must(sg_open(&workers[t].rt, SG_NEON), "open worker");
        if (pthread_create(&threads[t], NULL, work, &workers[t])) fail("thread");
    }
    for (size_t t = 0; t < THREADS; t++) if (pthread_join(threads[t], NULL)) fail("join");
    size_t hold = 0;
    for (size_t i = 0; i < nc; i++) {
        fingerprint_answers(&cs[i].s, cs[i].fa);
        fingerprint_knowledge(&cs[i].s, cs[i].fk);
        hold += cs[i].s.status == SG_HOLD;
    }
    uint64_t *sigs = malloc(nc * sizeof *sigs);
    for (size_t i = 0; i < nc; i++) sigs[i] = cs[i].sig;
    printf("{\n  \"contributions_from_logs\": %zu, \"hold\": %zu, \"classes\": %zu,\n", nc, hold, distinct_u64(sigs, nc));
    for (size_t i = 0; i < nc; i++) sigs[i] = cs[i].s.status == SG_HOLD ? cs[i].sig : 0;
    printf("  \"classes_among_hold_plus_one\": %zu,\n", distinct_u64(sigs, nc));

    /* Distinct knowledge fingerprints, each with the learners that share it. */
    size_t *rep = malloc(nc * sizeof *rep), keys = 0, most = 0;
    unsigned *labels = calloc(nc, sizeof *labels);
    for (size_t i = 0; i < nc; i++) {
        size_t k = 0;
        while (k < keys && memcmp(cs[rep[k]].fk, cs[i].fk, LCVDB_VEC_DIM)) k++;
        if (k == keys) rep[keys++] = i;
        labels[k]++;
    }
    for (size_t k = 0; k < keys; k++) if (labels[k] > most) most = labels[k];
    printf("  \"distinct_knowledge\": %zu, \"most_contributions_on_one\": %zu,\n", keys, most);

    index_t full[2] = {{"answers", {0}, 1}, {"knowledge", {0}, 0}};
    for (int i = 0; i < 2; i++) build(&full[i]);
    lcvdb_t once;
    lcvdb_init(&once, aligned(keys * 64), aligned(keys * 64), (uint32_t)keys);
    for (size_t k = 0; k < keys; k++)
        if (lcvdb_insert(&once, cs[rep[k]].fk, (uint32_t)rep[k]) == LCVDB_INVALID_ID) fail("insert once");

    uint32_t qseed = 20261222u;
    unsigned hold_queries = 0, top_is_zero = 0, misses = 0, once_hit[2] = {0}, once_same5[2] = {0};
    unsigned predicted_hit1 = 0, predicted_same5 = 0, answers_hit1 = 0, answers_same5 = 0;
    for (unsigned q = 0; q < QUERIES; q++) {
        unsigned pin = q % 8, n = 1 + (q / 8) % 2;
        sg_session s;
        sg_start(&s, SG_LOW_FIRST);
        sg_round x = unpack(gen(&qseed) & 4095);
        must(sg_observe(rt, &s, &x, 1, NULL), "query observe");
        if (n == 2) { x = unpack(clean(pin)); must(sg_observe(rt, &s, &x, 1, NULL), "query observe 2"); }
        contribution c;
        c.s = s;
        c.sig = signature(&main_worker, &s);
        fingerprint_answers(&s, c.fa);
        fingerprint_knowledge(&s, c.fk);
        uint16_t ids[TOP];
        int32_t scores[TOP];

        /* Answers, exact: what the five lowest identical IDs would give. */
        int got = lcvdb_search(&full[0].db, c.fa, TOP, ids, scores);
        unsigned same = 0;
        for (int r = 0; r < got; r++) same += cs[full[0].db.topo_array[ids[r]].payload_id].sig == c.sig;
        answers_same5 += same;
        answers_hit1 += got > 0 && cs[full[0].db.topo_array[ids[0]].payload_id].sig == c.sig;
        if (s.status == SG_HOLD) {
            hold_queries++;
            top_is_zero += full[0].db.topo_array[ids[0]].payload_id == 0;
            unsigned p = 0;
            for (unsigned i = 0; i < TOP; i++) p += cs[i].sig == c.sig; /* contributions 0..4 */
            predicted_same5 += p;
            predicted_hit1 += cs[0].sig == c.sig;
        } else {
            size_t same_fa = 0, same_class = 0;
            for (size_t i = 0; i < nc; i++)
                if (!memcmp(cs[i].fa, c.fa, LCVDB_VEC_DIM)) { same_fa++; same_class += cs[i].sig == c.sig; }
            predicted_hit1 += same_fa && same_class == same_fa;
            predicted_same5 += same_fa >= TOP && same_class == same_fa ? TOP : 0;
        }

        /* Knowledge, exact: queries with fewer than five identical keys. */
        got = lcvdb_search(&full[1].db, c.fk, TOP, ids, scores);
        size_t identical = 0;
        for (size_t i = 0; i < nc; i++) identical += !memcmp(cs[i].fk, c.fk, LCVDB_VEC_DIM);
        unsigned wrong = 0;
        for (int r = 0; r < got; r++) wrong += cs[full[1].db.topo_array[ids[r]].payload_id].sig != c.sig;
        if (wrong) {
            misses += wrong;
            printf("  \"miss_%u\": {\"rounds\": %u, \"status\": %u, \"identical_keys\": %zu, \"wrong_in_top5\": %u},\n",
                   q, s.rounds, s.status, identical, wrong);
        }

        /* One vector per distinct knowledge, exact and graph. */
        for (int graph = 0; graph < 2; graph++) {
            got = graph ? lcvdb_search_graph(&once, c.fk, TOP, ids, scores) : lcvdb_search(&once, c.fk, TOP, ids, scores);
            if (got > 0 && cs[once.topo_array[ids[0]].payload_id].sig == c.sig) once_hit[graph]++;
            for (int r = 0; r < got; r++) once_same5[graph] += cs[once.topo_array[ids[r]].payload_id].sig == c.sig;
        }
    }
    printf("  \"hold_queries\": %u, \"hold_queries_top1_is_contribution_0\": %u,\n", hold_queries, top_is_zero);
    printf("  \"answers_exact_hit1\": %u, \"answers_exact_same_in_top5\": %u, \"predicted_by_lowest_ids_hit1\": %u, \"predicted_by_lowest_ids_same5\": %u,\n",
           answers_hit1, answers_same5, predicted_hit1, predicted_same5);
    printf("  \"knowledge_exact_wrong_slots\": %u,\n", misses);
    printf("  \"once_exact_hit1\": %u, \"once_graph_hit1\": %u, \"once_exact_same_in_top5\": %u, \"once_graph_same_in_top5\": %u\n}\n",
           once_hit[0], once_hit[1], once_same5[0], once_same5[1]);
}

int main(int argc, char **argv) {
    if (argc < 2) fail("usage: memory probe | memory run EMPTY_DIRECTORY");
    for (unsigned i = 0; i < 256; i++) questions[i] = (uint8_t)i;
    uint32_t seed = 20261221u;
    for (unsigned d = 0; d < LCVDB_VEC_DIM; d++)
        for (unsigned j = 0; j < 512; j++) projection[d][j] = (gen(&seed) & 1) ? 1 : -1;
    must(sg_open(&rt, SG_NEON), "open neon");
    must(sg_open(&scalar, SG_SCALAR), "open scalar");
    main_worker.rt = rt;
    cs = calloc(ROUNDS + 3 * L3, sizeof *cs);
    if (!cs) fail("memory");

    if (!strcmp(argv[1], "probe")) {
        double t0 = now();
        for (unsigned r = 0; r < 16; r++) {
            sg_session s;
            sg_start(&s, SG_LOW_FIRST);
            sg_round x = unpack(r * 257);
            must(sg_observe(rt, &s, &x, 1, NULL), "observe");
            signature(&main_worker, &s);
        }
        printf("16 signatures: %.3f s, %llu observes, %.2f us per observe\n", now() - t0,
               (unsigned long long)main_worker.observes, main_worker.seconds / (double)main_worker.observes * 1e6);
        return 0;
    }
    if (!strcmp(argv[1], "followup") && argc == 3) { followup(argv[2]); return 0; }
    if (strcmp(argv[1], "run") || argc != 3) fail("usage: memory run EMPTY_DIRECTORY");
    const char *dir = argv[2];
    double start = now();
    printf("{\n");

    /* L1: every single round, one log each. */
    unsigned reports[256] = {0}, l1_hold = 0;
    for (unsigned r = 0; r < ROUNDS; r++) {
        learner_log *g = &logs[nlogs++];
        snprintf(g->path, sizeof g->path, "%s/L1-%04u.sgl", dir, r);
        g->learner = r;
        g->entries = 1;
        g->pin = 8;
        g->applied = (uint64_t)r << 2 | 1;
        sg_log log = {g->path, NULL};
        sg_round x = unpack(r);
        sg_entry e;
        must(sg_log_append(rt, &log, 0, SG_LOW_FIRST, false, &x, 1, NULL, NULL, &e, NULL), "append L1");
        add(r, 0, &e.state);
        l1_hold += e.state.status == SG_HOLD;
        reports[e.state.reports[0]]++;
    }
    printf("  \"l1_learners\": %u, \"l1_hold\": %u,\n  \"l1_reports\": {", ROUNDS, l1_hold);
    for (unsigned v = 0, first = 1; v < 256; v++)
        if (reports[v]) { printf("%s\"0x%02x\": %u", first ? "" : ", ", v, reports[v]); first = 0; }
    printf("},\n");

    /* L3: one bad round among three, appended one at a time while on hold. */
    unsigned l3_ready_true = 0, l3_entries[4] = {0};
    for (unsigned p = 0, idx = 0; p < 8; p++)
        for (unsigned k = 0; k < 3; k++)
            for (unsigned j = 0; j < DRAWS; j++, idx++) {
                unsigned bad = gen(&seed) & 4095, rounds[3];
                for (unsigned i = 0; i < 3; i++) rounds[i] = i == k ? bad : clean(p);
                learner_log *g = &logs[nlogs++];
                snprintf(g->path, sizeof g->path, "%s/L3-%04u.sgl", dir, idx);
                g->learner = ROUNDS + idx;
                g->pin = p;
                sg_log log = {g->path, NULL};
                sg_entry e;
                unsigned i = 0;
                do {
                    sg_round x = unpack(rounds[i]);
                    must(sg_log_append(rt, &log, i, SG_LOW_FIRST, false, &x, 1, NULL, NULL, &e, NULL), "append L3");
                    add(ROUNDS + idx, i, &e.state);
                    g->applied |= (uint64_t)rounds[i] << (2 + 12 * i);
                    i++;
                } while (i < 3 && e.state.status == SG_HOLD);
                g->entries = i;
                g->applied |= i;
                l3_entries[i]++;
                l3_ready_true += e.state.status == SG_READY && e.state.candidates == 1u << p;
            }
    printf("  \"l3_learners\": %u, \"l3_ready_with_true_pin\": %u, \"l3_by_entries\": [%u, %u, %u],\n",
           L3, l3_ready_true, l3_entries[1], l3_entries[2], l3_entries[3]);
    printf("  \"contributions\": %zu, \"append_seconds\": %.1f,\n", nc, now() - start);

    /* Rebuild every tick of every entry, on NEON and on scalar C. */
    double t0 = now();
    uint64_t ticks = 0, log_bytes = 0, head_bytes = 0, entries = 0;
    unsigned verified_neon = 0, verified_scalar = 0;
    for (size_t i = 0; i < nlogs; i++) {
        learner_log *g = &logs[i];
        sg_log log = {g->path, NULL};
        sg_log_info info;
        if (sg_log_verify(rt, &log, NULL, NULL, NULL, &info) == SG_OK && info.entries == g->entries && info.witnessed)
            verified_neon++;
        g->head = info.head;
        sg_log_info again;
        if (sg_log_verify(scalar, &log, NULL, NULL, NULL, &again) == SG_OK && again.entries == g->entries)
            verified_scalar++;
        for (unsigned seq = 0; seq < g->entries; seq++) {
            unsigned n = 0;
            must(sg_log_replay(scalar, &log, seq, trace, SG_TICKS, &n), "replay");
            ticks += n;
        }
        entries += g->entries;
        struct stat st;
        char head[620];
        snprintf(head, sizeof head, "%s.head", g->path);
        if (stat(g->path, &st)) fail("stat log");
        log_bytes += (uint64_t)st.st_size;
        if (stat(head, &st)) fail("stat head");
        head_bytes += (uint64_t)st.st_size;
    }
    printf("  \"logs\": %zu, \"entries\": %llu, \"verified_neon\": %u, \"verified_scalar\": %u,\n", nlogs,
           (unsigned long long)entries, verified_neon, verified_scalar);
    printf("  \"ticks_rebuilt\": %llu, \"bytes_rebuilt\": %llu, \"log_bytes\": %llu, \"witness_bytes\": %llu, \"verify_seconds\": %.1f,\n",
           (unsigned long long)ticks, (unsigned long long)(ticks * sizeof(sg_step)), (unsigned long long)log_bytes,
           (unsigned long long)head_bytes, now() - t0);

    /* Labels: equal evidence gives an equal log. */
    uint64_t *keys = malloc(nlogs * sizeof *keys);
    if (!keys) fail("memory");
    for (size_t i = 0; i < nlogs; i++) keys[i] = logs[i].applied;
    size_t sequences = distinct_u64(keys, nlogs);
    qsort(logs, nlogs, sizeof *logs, by_digest);
    size_t heads = 0, equal_heads_unequal_rounds = 0;
    for (size_t i = 0; i < nlogs; i++) {
        int same = i > 0 && !memcmp(logs[i].head.b, logs[i - 1].head.b, 32);
        heads += !same;
        equal_heads_unequal_rounds += same && logs[i].applied != logs[i - 1].applied;
    }
    printf("  \"distinct_round_sequences\": %zu, \"distinct_heads\": %zu, \"equal_heads_with_unequal_rounds\": %zu,\n",
           sequences, heads, equal_heads_unequal_rounds);

    /* Signatures and fingerprints of every contribution. */
    t0 = now();
    worker workers[THREADS];
    pthread_t threads[THREADS];
    memset(workers, 0, sizeof workers);
    for (size_t t = 0; t < THREADS; t++) {
        workers[t].first = t;
        must(sg_open(&workers[t].rt, SG_NEON), "open worker");
        if (pthread_create(&threads[t], NULL, work, &workers[t])) fail("thread");
    }
    double seconds = 0;
    uint64_t observes = 0, refusals[16] = {0};
    for (size_t t = 0; t < THREADS; t++) {
        if (pthread_join(threads[t], NULL)) fail("join");
        seconds += workers[t].seconds;
        observes += workers[t].observes;
        for (unsigned c = 0; c < 16; c++) refusals[c] += workers[t].refusals[c];
        sg_close(workers[t].rt);
    }
    for (size_t i = 0; i < nc; i++) {
        fingerprint_answers(&cs[i].s, cs[i].fa);
        fingerprint_knowledge(&cs[i].s, cs[i].fk);
    }
    uint64_t *sigs = malloc(nc * sizeof *sigs);
    if (!sigs) fail("memory");
    for (size_t i = 0; i < ROUNDS; i++) sigs[i] = cs[i].sig;
    size_t l1_classes = distinct_u64(sigs, ROUNDS);
    for (size_t i = 0; i < nc; i++) sigs[i] = cs[i].sig;
    size_t classes = distinct_u64(sigs, nc);
    printf("  \"signature_seconds\": %.1f, \"observes\": %llu, \"us_per_observe\": %.2f, \"refusals\": {",
           now() - t0, (unsigned long long)observes, seconds / (double)observes * 1e6);
    for (unsigned c = 0, first = 1; c < 16; c++)
        if (refusals[c]) { printf("%s\"%s\": %llu", first ? "" : ", ", sg_error_text((sg_error)c), (unsigned long long)refusals[c]); first = 0; }
    printf("},\n  \"l1_classes\": %zu, \"classes\": %zu,\n", l1_classes, classes);
    groups("answers", 1);
    groups("knowledge", 0);

    /* One shared index per fingerprint; payload = contribution number. */
    index_t idx[2] = {{"answers", {0}, 1}, {"knowledge", {0}, 0}};
    for (int i = 0; i < 2; i++) build(&idx[i]);

    /* Fresh partial observations from new sources. */
    uint32_t qseed = 20261222u;
    unsigned absent = 0, eligible5 = 0, eligible1 = 0;
    unsigned hit1[2][2] = {{0}}, same5[2][2] = {{0}};
    double share = 0;
    for (unsigned q = 0; q < QUERIES; q++) {
        unsigned pin = q % 8, n = 1 + (q / 8) % 2;
        sg_session s;
        sg_start(&s, SG_LOW_FIRST);
        sg_round x = unpack(gen(&qseed) & 4095);
        must(sg_observe(rt, &s, &x, 1, NULL), "query observe");
        if (n == 2) { x = unpack(clean(pin)); must(sg_observe(rt, &s, &x, 1, NULL), "query observe 2"); }
        contribution c;
        c.s = s;
        c.sig = signature(&main_worker, &s);
        fingerprint_answers(&s, c.fa);
        fingerprint_knowledge(&s, c.fk);
        size_t size = class_size(c.sig);
        if (!size) { absent++; continue; }
        eligible1++;
        eligible5 += size >= TOP;
        size_t same_fa = 0, same_fa_class = 0;
        for (size_t i = 0; i < nc; i++)
            if (!memcmp(cs[i].fa, c.fa, LCVDB_VEC_DIM)) { same_fa++; same_fa_class += cs[i].sig == c.sig; }
        share += same_fa ? (double)same_fa_class / (double)same_fa : 0;
        for (int i = 0; i < 2; i++)
            for (int graph = 0; graph < 2; graph++) {
                uint16_t ids[TOP];
                int32_t scores[TOP];
                const int8_t *v = idx[i].answers_key ? c.fa : c.fk;
                int got = graph ? lcvdb_search_graph(&idx[i].db, v, TOP, ids, scores)
                                : lcvdb_search(&idx[i].db, v, TOP, ids, scores);
                unsigned same = 0;
                for (int r = 0; r < got; r++) {
                    unsigned same_r = cs[idx[i].db.topo_array[ids[r]].payload_id].sig == c.sig;
                    same += same_r;
                    if (r == 0) hit1[i][graph] += same_r;
                }
                if (size >= TOP) same5[i][graph] += same;
            }
    }
    printf("  \"queries\": %u, \"queries_without_stored_class\": %u, \"queries_with_class\": %u, \"queries_with_class_of_5\": %u,\n",
           QUERIES, absent, eligible1, eligible5);
    printf("  \"answers_fingerprint_class_share\": %.4f,\n", eligible1 ? share / eligible1 : 0);
    for (int i = 0; i < 2; i++)
        for (int graph = 0; graph < 2; graph++)
            printf("  \"%s_%s_hit1\": %u, \"%s_%s_same_in_top5\": %u,\n", idx[i].name, graph ? "graph" : "exact",
                   hit1[i][graph], idx[i].name, graph ? "graph" : "exact", same5[i][graph]);
    printf("  \"seconds\": %.1f\n}\n", now() - start);
    return 0;
}
