/* What a program kept between runs saves, and what is left when only the totals are wanted.
 * 6 by 64, all 640 ticks, a pulse at the corner on each of the first 570. Links libsg.a. */
#include <sg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { TIMES = 201, LOOPS = 100, PULSES = 570 };
static sg_step trace[SG_TICKS];
static const sg_plane none;
static sg_plane ends;
static uint64_t pulses[SG_SITES], seen[SG_SITES];
static sg_runtime *rt;
static sg_program *kept, *shape;

static void must(sg_error e) { if (e) { fprintf(stderr, "%s\n", sg_error_text(e)); exit(1); } }
static void build(sg_program *p) {
    must(sg_grid(p, 6, 64));
    for (unsigned t = 0; t < PULSES; t++) must(sg_drive(p, t, 0));
}
static void run(sg_program *p) {
    build(p);
    must(sg_execute(rt, p, &none, trace, SG_TICKS, NULL));
    ends = trace[SG_TICKS-1].bits;
}
static void run_new(void) { sg_program *p = sg_program_new(SG_TICKS); run(p); sg_program_free(p); }
static void run_kept(void) { must(sg_program_reset(kept, SG_TICKS)); run(kept); }
static void run_same(void) {
    must(sg_execute(rt, kept, &none, trace, SG_TICKS, NULL));
    ends = trace[SG_TICKS-1].bits;
}
static void count_new(void) {
    sg_program *p = sg_program_new(1);
    must(sg_grid(p, 6, 64));
    must(sg_count(p, NULL, 0, &none, pulses, seen, &ends));
    sg_program_free(p);
}
static void count_kept(void) { must(sg_count(shape, NULL, 0, &none, pulses, seen, &ends)); }

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}
static int order(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

int main(void) {
    static const struct { const char *name; void (*f)(void); } way[] = {
        {"run, a new program each time", run_new}, {"run, one program emptied and built again", run_kept},
        {"run, the same program as it is", run_same},
        {"totals only, a new program each time", count_new}, {"totals only, one program kept", count_kept}};
    enum { WAYS = sizeof way / sizeof *way };
    static double took[WAYS][TIMES];
    must(sg_open(&rt, SG_NEON));
    kept = sg_program_new(SG_TICKS), shape = sg_program_new(1), pulses[0] = PULSES;
    must(sg_grid(shape, 6, 64));
    sg_plane first;
    run_new(), first = ends;
    for (unsigned r = 0; r < TIMES; r++) for (unsigned k = 0; k < WAYS; k++) { /* in turn, so that a slow spell hits all */
        memset(&ends, 0, sizeof ends);
        double t = now();
        for (unsigned l = 0; l < LOOPS; l++) way[k].f();
        took[k][r] = (now() - t) / LOOPS;
        if (memcmp(&ends, &first, sizeof ends)) { printf("%s: switches differ\n", way[k].name); return 1; }
    }
    for (unsigned k = 0; k < WAYS; k++) {
        qsort(took[k], TIMES, sizeof **took, order);
        printf("%-42s us %.2f  quarter to three quarters %.2f to %.2f\n", way[k].name, took[k][TIMES/2], took[k][TIMES/4], took[k][3*TIMES/4]);
    }
    return 0;
}
