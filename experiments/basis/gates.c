/* Witness for journal/logic_basis.md in the native runtime: the same lines
 * as experiments/basis/gates.py.
 *
 *   gates GATES BACKEND     BACKEND is scalar, neon or opencl */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sg.h"

enum { TICKS = 12, MAXN = 16 };

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "usage: gates GATES BACKEND\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    sg_backend b = !strcmp(argv[2], "scalar") ? SG_SCALAR : !strcmp(argv[2], "neon") ? SG_NEON : SG_OPENCL;
    sg_runtime *rt;
    sg_error rc = sg_open(&rt, b);
    if (rc) { fprintf(stderr, "%s: %s\n", argv[2], sg_error_text(rc)); return 1; }
    char name[32];
    unsigned w, h, bits;
    while (fscanf(f, " %31[^|]|%u %u %u", name, &w, &h, &bits) == 4) {
        unsigned n[3], t[3][MAXN], s[3][MAXN], nl, l[4] = {0}, ot, os, fn;
        for (unsigned k = 0; k < 3; k++) {
            if (fscanf(f, "%u", &n[k]) != 1 || n[k] > MAXN) return 2;
            for (unsigned i = 0; i < n[k]; i++) if (fscanf(f, "%u %u", &t[k][i], &s[k][i]) != 2) return 2;
        }
        if (fscanf(f, "%u", &nl) != 1 || nl > 1) return 2;
        if (nl && fscanf(f, "%u %u %u %u", &l[0], &l[1], &l[2], &l[3]) != 4) return 2;
        if (fscanf(f, "%u %u %u", &ot, &os, &fn) != 3) return 2;
        for (unsigned c = 0; c < 4; c++) {
            const unsigned on[3] = {1, c & 1, c >> 1};
            sg_program *p = sg_program_new(TICKS);
            sg_error e = p ? sg_grid(p, w, h) : SG_NOMEM;
            for (unsigned k = 0; k < 3; k++)
                for (unsigned i = 0; on[k] && !e && i < n[k]; i++) e = sg_drive(p, t[k][i], s[k][i]);
            if (!e && nl) e = sg_wire(p, l[0], l[1], l[2], l[3]);
            sg_plane cur = {{bits}};
            sg_step tr[TICKS];
            if (!e) e = sg_execute(rt, p, &cur, tr, TICKS, NULL);
            if (e) printf("%s %u %u error\n", name, c & 1, c >> 1);
            else {
                unsigned right = (tr[ot].active.w[0] >> os & 1) == (fn >> c & 1) && tr[TICKS - 1].bits.w[0] == bits;
                printf("%s %u %u %llx %u", name, c & 1, c >> 1, (unsigned long long)tr[TICKS - 1].bits.w[0], right);
                for (unsigned i = 0; i < TICKS; i++) printf(" %llx", (unsigned long long)tr[i].active.w[0]);
                printf("\n");
            }
            sg_program_free(p);
        }
    }
    fclose(f);
    sg_close(rt);
    return 0;
}
