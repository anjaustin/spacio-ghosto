/* For journal/native_split.md, part C: the time a choice takes, on 1, 2, 4 and 8 threads. Uses nothing of the library.
 * Weights 8, 4, 2, 1, 1. Exits 1 if a method that should be exact is not. */
#include <inttypes.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { M = 4, Q = 1 << M, TO = M + 1, EACH = 1 << 22, BLOCK = 64, METHODS = 6, THREADS = 8, TIMES = 9 };
static const int weight[TO] = {8, 4, 2, 1, 1};
static uint8_t table[Q];
static _Alignas(128) _Atomic uint64_t counter;
static _Alignas(128) pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int have[TO];
typedef struct { _Alignas(128) uint64_t next, end, rng, sent[TO]; int method; } worker;

static unsigned leaves(uint64_t k) { return __builtin_ctzll(~k | Q); }
static uint64_t shared(void) { return atomic_fetch_add_explicit(&counter, 1, memory_order_relaxed); }
static uint64_t block(worker *w) {
    if (w->next == w->end) {
        w->next = atomic_fetch_add_explicit(&counter, BLOCK, memory_order_relaxed);
        w->end = w->next + BLOCK;
    }
    return w->next++;
}
static unsigned robin(void) {
    unsigned best = 0;
    for (unsigned i = 0; i < TO; i++) if ((have[i] += weight[i]) > have[best]) best = i;
    have[best] -= Q;
    return best;
}
#define CALL __attribute__((noinline)) static unsigned
CALL c1(worker *w) { (void)w; return leaves(shared()); }
CALL c2(worker *w) { return leaves(block(w)); }
CALL c3(worker *w) { (void)w; return table[shared() % Q]; }
CALL c4(worker *w) { return table[block(w) % Q]; }
CALL c5(worker *w) {
    (void)w;
    pthread_mutex_lock(&lock);
    unsigned d = robin();
    pthread_mutex_unlock(&lock);
    return d;
}
CALL c6(worker *w) {
    static const uint8_t of[Q] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 4};
    w->rng ^= w->rng << 13, w->rng ^= w->rng >> 7, w->rng ^= w->rng << 17;
    return of[w->rng >> 60];
}
static unsigned (*const choose[METHODS])(worker *) = {c1, c2, c3, c4, c5, c6};

static atomic_int ready, go;
static void *work(void *arg) {
    worker *w = arg;
    unsigned (*f)(worker *) = choose[w->method];
    atomic_fetch_add(&ready, 1);
    while (!atomic_load(&go)) {}
    for (unsigned k = 0; k < EACH; k++) w->sent[f(w)]++;
    return NULL;
}
static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e9 + t.tv_nsec;
}
static int order(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

int main(void) {
    for (unsigned k = 0; k < Q; k++) table[k] = robin();
    for (int m = 0; m < METHODS; m++) for (int n = 1; n <= THREADS; n *= 2) {
        double took[TIMES];
        for (int r = 0; r < TIMES; r++) {
            static worker w[THREADS];
            pthread_t t[THREADS];
            memset(w, 0, sizeof w), memset(have, 0, sizeof have);
            counter = 0, ready = 0, go = 0;
            for (int k = 0; k < n; k++) {
                w[k].method = m, w[k].rng = 88172645463325252u + 1000003u * (k + 8 * r);
                if (pthread_create(t + k, NULL, work, w + k)) return 1;
            }
            while (ready < n) {}
            double t0 = now();
            go = 1;
            for (int k = 0; k < n; k++) pthread_join(t[k], NULL);
            took[r] = (now() - t0) / ((double)n * EACH);
            for (int i = 0; m < 5 && i < TO; i++) {
                uint64_t sum = 0;
                for (int k = 0; k < n; k++) sum += w[k].sent[i];
                if (sum != (uint64_t)n * EACH / Q * weight[i]) { printf("C%d threads %d not exact\n", m + 1, n); return 1; }
            }
        }
        qsort(took, TIMES, sizeof *took, order);
        printf("C%d threads %d ns %.3f least %.3f most %.3f%s\n", m + 1, n, took[TIMES / 2], took[0], took[TIMES - 1], m < 5 ? " exact" : "");
    }
    return 0;
}
