/* For journal/native_forget.md: the pairs of states of the Lean proof, through the runtime.
 *
 *   forget.py pairs W H | forget      each line W H i s d b c: a pulse at i on tick 0 and a standing wire from s to d of delay
 *                                     W + H + 1, once from b and once from c; FORGET_BACKEND=scalar for scalar
 *
 * Counted: pairs; those that end as one state; those with two pulses inside on some tick; and, as a control, those that end as one
 * state without the wire. Exits 1 if a run is refused, a pair does not end as one, or a control does. */
#include "sg.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static sg_step trace[SG_TICKS];

static int run(sg_runtime *rt, unsigned w, unsigned h, unsigned i, unsigned s, unsigned d, int wired, uint64_t start,
               uint64_t *end, unsigned *crowded) {
    const unsigned delay = w + h + 1, ticks = 3 * (w + h) + 2 * delay;
    sg_program *p = sg_program_new(ticks);
    if (!p) return 1;
    sg_error rc = sg_grid(p, w, h);
    if (!rc) rc = sg_drive(p, 0, i);
    for (unsigned t = 0; wired && !rc && t + delay < ticks; t++) rc = sg_wire(p, t, s, t + delay, d);
    const sg_plane from = {{start}};
    if (!rc) rc = sg_execute(rt, p, &from, trace, SG_TICKS, NULL); /* refuses a run that is not at rest */
    sg_program_free(p);
    if (rc) {
        fprintf(stderr, "%ux%u i %u s %u d %u: %s\n", w, h, i, s, d, sg_error_text(rc));
        return 1;
    }
    for (unsigned t = 0; t < ticks; t++) *crowded += __builtin_popcountll(trace[t].active.w[0]) > 1;
    *end = trace[ticks - 1].bits.w[0];
    return 0;
}

int main(void) {
    const char *name = getenv("FORGET_BACKEND");
    sg_runtime *rt;
    if (sg_open(&rt, name && !strcmp(name, "scalar") ? SG_SCALAR : SG_NEON)) return 2;
    unsigned w, h, i, s, d, pairs = 0, one = 0, crowded = 0, control = 0, same = 0;
    uint64_t b, c, x, y;
    while (scanf("%u %u %u %u %u %" SCNx64 " %" SCNx64, &w, &h, &i, &s, &d, &b, &c) == 7) {
        same += b == c;
        if (run(rt, w, h, i, s, d, 1, b, &x, &crowded) || run(rt, w, h, i, s, d, 1, c, &y, &crowded)) return 1;
        one += x == y;
        if (run(rt, w, h, i, s, d, 0, b, &x, &crowded) || run(rt, w, h, i, s, d, 0, c, &y, &crowded)) return 1;
        control += x == y;
        pairs++;
    }
    sg_close(rt);
    printf("pairs %u starts-the-same %u end-as-one %u ticks-with-two-pulses %u end-as-one-without-the-wire %u\n",
           pairs, same, one, crowded, control);
    return !pairs || same || one != pairs || crowded || control;
}
