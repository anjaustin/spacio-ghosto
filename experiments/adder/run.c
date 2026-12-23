/* For journal/adder.md: the least program that runs a saved whole. It reads the bytes that "adder save" writes and uses only what
 * sg.h declares.
 *
 *   run FILE A B CARRY     one sum
 *   run FILE check N       N drawn cases against a + b + carry
 *
 * The backend is NEON on an ARM64 host unless RUN_BACKEND=scalar. */
#include "sg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAXBYTES = 1 << 17, MAXIN = 1024, MAXOUT = 64 };
static unsigned r16(const uint8_t *b) { return (unsigned)b[0] | (unsigned)b[1] << 8; }
static uint64_t rng = 20261224u;
static uint64_t draw(void) { rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17; return rng; }

int main(int argc, char **argv) {
    static uint8_t buf[MAXBYTES];
    static sg_point in[MAXIN], tap[MAXOUT];
    static sg_plane initial[SG_LANES];
    static uint16_t in_bit[MAXIN], order[MAXOUT];
    sg_error status[SG_LANES];
    uint64_t v[SG_LANES];
    const int check = argc == 4 && !strcmp(argv[2], "check");
    if (argc != 5 && !check) { fprintf(stderr, "usage: run FILE A B CARRY | run FILE check N\n"); return 2; }
    FILE *f = fopen(argv[1], "rb");
    const size_t len = f ? fread(buf, 1, MAXBYTES, f) : 0;
    if (!f || fclose(f) || len < 20 || len == MAXBYTES || memcmp(buf, "SGA1", 4)) { fprintf(stderr, "%s: not a saved whole\n", argv[1]); return 1; }
    const unsigned ticks = r16(buf + 4), sites = r16(buf + 6), grids = r16(buf + 8), conditional = r16(buf + 10), fixed = r16(buf + 12), links = r16(buf + 14),
                   outs = r16(buf + 16), bits = r16(buf + 18), w = (bits - 1) / 2;
    if (conditional > MAXIN || outs > MAXOUT || !bits || bits > 63 || sites > SG_SITES
        || len != 20 + 2u * grids + 6u * conditional + 4u * fixed + 8u * links + 4u * outs + (sites + 7) / 8) { fprintf(stderr, "%s: damaged\n", argv[1]); return 1; }
    const uint8_t *b = buf + 20, *pulses = b + 2 * grids, *drives = pulses + 6 * conditional, *wires = drives + 4 * fixed, *out = wires + 8 * links,
                  *start = out + 4 * outs;
    sg_runtime *rt = NULL;
    sg_program *p = sg_program_new(ticks);
    sg_error e = p ? SG_OK : SG_LIMIT;
#ifdef __aarch64__
    const sg_backend backend = getenv("RUN_BACKEND") && !strcmp(getenv("RUN_BACKEND"), "scalar") ? SG_SCALAR : SG_NEON;
#else
    const sg_backend backend = SG_SCALAR;
#endif
    for (unsigned i = 0; !e && i < grids; i++) e = sg_grid(p, b[2 * i], b[2 * i + 1]);
    for (unsigned i = 0; !e && i < fixed; i++) e = sg_drive(p, r16(drives + 4 * i), r16(drives + 4 * i + 2));
    for (unsigned i = 0; !e && i < links; i++) e = sg_wire(p, r16(wires + 8 * i), r16(wires + 8 * i + 2), r16(wires + 8 * i + 4), r16(wires + 8 * i + 6));
    if (!e) e = sg_open(&rt, backend);
    if (e) { fprintf(stderr, "%s: %s\n", argv[1], sg_error_text(e)); return 1; }
    sg_plane first = {{0}};
    for (unsigned s = 0; s < sites; s++) if (start[s / 8] >> s % 8 & 1) first.w[s / 64] |= UINT64_C(1) << s % 64;
    for (unsigned i = 0; i < outs; i++) order[i] = (uint16_t)i;
    for (unsigned i = 1; i < outs; i++) /* the runtime wants taps in rising order of tick */
        for (unsigned j = i; j && r16(out + 4 * order[j - 1]) > r16(out + 4 * order[j]); j--) {
            const uint16_t t = order[j];
            order[j] = order[j - 1], order[j - 1] = t;
        }
    const unsigned long long total = check ? strtoull(argv[3], NULL, 10) : 1;
    unsigned long long right = 0;
    for (unsigned long long done = 0; done < total; done += SG_LANES) {
        const unsigned lanes = total - done < SG_LANES ? (unsigned)(total - done) : SG_LANES;
        for (unsigned lane = 0; lane < lanes; lane++) {
            if (check) v[lane] = draw() & ((UINT64_C(1) << bits) - 1);
            else v[lane] = (strtoull(argv[2], NULL, 10) & ((UINT64_C(1) << w) - 1)) | (strtoull(argv[3], NULL, 10) & ((UINT64_C(1) << w) - 1)) << w
                           | (strtoull(argv[4], NULL, 10) & 1) << 2 * w;
            initial[lane] = first;
        }
        for (unsigned i = 0; i < conditional; i++) {
            in[i] = (sg_point){(uint16_t)r16(pulses + 6 * i), (uint16_t)r16(pulses + 6 * i + 2), {{0, 0}}};
            in_bit[i] = (uint16_t)r16(pulses + 6 * i + 4);
            for (unsigned lane = 0; lane < lanes; lane++) if (v[lane] >> in_bit[i] & 1) in[i].lanes.w[lane / 64] |= UINT64_C(1) << lane % 64;
        }
        for (unsigned i = 0; i < outs; i++) tap[i] = (sg_point){(uint16_t)r16(out + 4 * order[i]), (uint16_t)r16(out + 4 * order[i] + 2), {{0, 0}}};
        if ((e = sg_execute_lanes(rt, p, initial, lanes, in, conditional, tap, outs, NULL, status))) { fprintf(stderr, "%s: %s\n", argv[1], sg_error_text(e)); return 1; }
        for (unsigned lane = 0; lane < lanes; lane++) {
            const uint64_t mask = (UINT64_C(1) << w) - 1, want = (v[lane] & mask) + (v[lane] >> w & mask) + (v[lane] >> 2 * w & 1);
            uint64_t got = 0;
            for (unsigned i = 0; i < outs; i++) got |= (tap[i].lanes.w[lane / 64] >> lane % 64 & 1) << order[i];
            if (status[lane]) { fprintf(stderr, "%s: %s\n", argv[1], sg_error_text(status[lane])); return 1; }
            right += got == want;
            if (!check) printf("%llu\n", (unsigned long long)got);
        }
    }
    if (check) printf("cases %llu right %llu\n", total, right);
    sg_program_free(p);
    sg_close(rt);
    return check && right != total;
}
