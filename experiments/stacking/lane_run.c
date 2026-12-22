/* Witness for journal/medium_lane.md in the native runtime: the same lines
 * as experiments/stacking/lane_run.py.
 *
 *   lane_run PROGRAMS BACKEND     BACKEND is scalar, neon or opencl */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sg.h"

enum { TICKS = 24, BASE = 240 };
static uint64_t cell(unsigned m) { return BASE | (m & 1) << 3 | (m >> 1 & 1) << 1; }

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "usage: lane_run PROGRAMS BACKEND\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    sg_backend b = !strcmp(argv[2], "scalar") ? SG_SCALAR : !strcmp(argv[2], "neon") ? SG_NEON : SG_OPENCL;
    sg_runtime *rt;
    sg_error rc = sg_open(&rt, b);
    if (rc) { fprintf(stderr, "%s: %s\n", argv[2], sg_error_text(rc)); return 1; }
    char name[64];
    unsigned lanes, lb, n, nl;
    while (fscanf(f, "%63s %u %u %u", name, &lanes, &lb, &n) == 4) {
        sg_program *p = sg_program_new(TICKS);
        sg_error e = p ? sg_grid(p, 3, 6 + lanes) : SG_NOMEM;
        for (unsigned k = 0; k < n; k++) {
            unsigned t, s;
            if (fscanf(f, "%u %u", &t, &s) != 2) return 2;
            if (!e) e = sg_drive(p, t, s);
        }
        if (fscanf(f, "%u", &nl) != 1) return 2;
        for (unsigned k = 0; k < nl; k++) {
            unsigned t, i, u, j;
            if (fscanf(f, "%u %u %u %u", &t, &i, &u, &j) != 4) return 2;
            if (!e) e = sg_wire(p, t, i, u, j);
        }
        if (e) { fprintf(stderr, "%s: %s\n", name, sg_error_text(e)); return 1; }
        for (unsigned m0 = 0; m0 < 4; m0++)
            for (unsigned m1 = 0; m1 < 4; m1++) {
                sg_plane cur = {{0}};
                sg_step tr[TICKS];
                cur.w[0] = cell(m0) | (uint64_t)lb << 9 | cell(m1) << (9 + 3 * lanes);
                if (sg_execute(rt, p, &cur, tr, TICKS, NULL)) { printf("%s %u %u error\n", name, m0, m1); continue; }
                printf("%s %u %u %06llx", name, m0, m1, (unsigned long long)tr[TICKS - 1].bits.w[0]);
                for (unsigned t = 0; t < TICKS; t++) printf(" %llx", (unsigned long long)tr[t].active.w[0]);
                printf("\n");
            }
        sg_program_free(p);
    }
    fclose(f);
    sg_close(rt);
    return 0;
}
