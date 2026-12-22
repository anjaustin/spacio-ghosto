/* Exhaustive search for write frames in the 3x3 rectangle, for each two-word
 * layout of the read-restore gate. See journal/combined_grid.md.
 *
 *   search LAYOUTS     lines "program site0 site1" from read.py
 *
 * A frame is 10 ticks. The key enters as one pulse at a boundary site, at
 * tick k0 for key 0 or k1 for key 1. Up to three more pulses are fixed. The
 * contract "set" makes the addressed bit 1 from either value; "toggle" flips
 * it. Every other bit must return and every pulse must leave in time. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 3, T = 10, FIXED = 3, SLOTS = 5 * T, MAXL = 64 };
static const unsigned ports[5] = {0, 1, 2, 3, 6};
static const uint32_t FULL = 0x1FF, EAST = 0xDB, NORTH = 0x3F;

/* Mirrors fabric.Frame.run without probes: 0 if an injection meets a pulse
 * or a pulse remains after the last tick. */
static int run(uint32_t bits, const uint32_t inj[T], uint32_t *out) {
    uint32_t pulses = 0;
    for (unsigned t = 0; t < T; t++) {
        if (pulses & inj[t]) return 0;
        pulses |= inj[t];
        uint32_t east = (pulses & bits & EAST) << 1, north = (pulses & ~bits & NORTH) << W;
        bits ^= pulses;
        pulses = (east | north) & FULL;
    }
    if (pulses) return 0;
    *out = bits;
    return 1;
}

typedef struct { uint32_t base; unsigned s[2]; } layout;
static layout L[MAXL];
static unsigned nl;
static unsigned slot_site(unsigned i) { return ports[i % 5]; }
static unsigned slot_tick(unsigned i) { return i / 5; }
static uint32_t store(const layout *l, unsigned v) { return (v & 1) << l->s[0] | (v >> 1 & 1) << l->s[1]; }

/* Frames with a key: which contracts hold for layout l. Bit 0 set, bit 1 toggle. */
static unsigned keyed(const layout *l, const uint32_t fixed[T], unsigned site, unsigned k0, unsigned k1) {
    unsigned ok = 3;
    for (unsigned a = 0; a < 2 && ok; a++) {
        uint32_t inj[T];
        memcpy(inj, fixed, sizeof inj);
        unsigned k = a ? k1 : k0;
        if (inj[k] >> site & 1) return 0;
        inj[k] |= 1u << site;
        for (unsigned v = 0; v < 4 && ok; v++) {
            uint32_t out;
            if (!run(l->base | store(l, v), inj, &out)) return 0;
            if (out != (l->base | store(l, v | 1u << a))) ok &= ~1u;
            if (out != (l->base | store(l, v ^ 1u << a))) ok &= ~2u;
        }
    }
    return ok;
}

/* Frames for one fixed address, as a dispatcher would start: contracts for address a. */
static unsigned single(const layout *l, const uint32_t inj[T], unsigned a) {
    unsigned ok = 3;
    for (unsigned v = 0; v < 4 && ok; v++) {
        uint32_t out;
        if (!run(l->base | store(l, v), inj, &out)) return 0;
        if (out != (l->base | store(l, v | 1u << a))) ok &= ~1u;
        if (out != (l->base | store(l, v ^ 1u << a))) ok &= ~2u;
    }
    return ok;
}

int main(int argc, char **argv) {
    if (argc != 2) { fprintf(stderr, "usage: search LAYOUTS\n"); return 2; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 2; }
    while (nl < MAXL && fscanf(f, "%u %u %u", &L[nl].base, &L[nl].s[0], &L[nl].s[1]) == 3) nl++;
    fclose(f);
    FILE *sol = fopen("solutions.txt", "w");
    if (!sol) { perror("solutions.txt"); return 2; }

    unsigned long long frames = 0, found[2][FIXED + 1] = {{0}}, single_found[2][FIXED + 2] = {{0}};
    unsigned layouts_with[2] = {0};
    for (unsigned li = 0; li < nl; li++) {
        unsigned long long here[2] = {0};
        /* Every set of at most FIXED fixed slots, as increasing indices. */
        unsigned idx[FIXED + 1];
        for (unsigned n = 0; n <= FIXED; n++) {
            for (unsigned i = 0; i < n; i++) idx[i] = i;
            for (;;) {
                uint32_t fixed[T] = {0};
                for (unsigned i = 0; i < n; i++) fixed[slot_tick(idx[i])] |= 1u << slot_site(idx[i]);
                for (unsigned p = 0; p < 5; p++)
                    for (unsigned k0 = 0; k0 < T; k0++)
                        for (unsigned k1 = 0; k1 < T; k1++) {
                            if (k0 == k1) continue;
                            frames++;
                            unsigned ok = keyed(&L[li], fixed, ports[p], k0, k1);
                            for (unsigned c = 0; c < 2; c++)
                                if (ok >> c & 1) {
                                    found[c][n]++;
                                    here[c]++;
                                    fprintf(sol, "%s %u %u %u %u %u", c ? "toggle" : "set", li, ports[p], k0, k1, n);
                                    for (unsigned i = 0; i < n; i++) fprintf(sol, " %u:%u", slot_site(idx[i]), slot_tick(idx[i]));
                                    fprintf(sol, "\n");
                                }
                        }
                /* Single-address frames with one more fixed pulse in place of the key. */
                for (unsigned a = 0; a < 2; a++) {
                    unsigned ok = n ? single(&L[li], fixed, a) : 0;
                    for (unsigned c = 0; c < 2; c++) if (ok >> c & 1) single_found[c][n]++;
                }
                if (n == 0) break;
                int i = (int)n - 1;
                while (i >= 0 && idx[i] == SLOTS - n + (unsigned)i) i--;
                if (i < 0) break;
                idx[i]++;
                for (unsigned j = (unsigned)i + 1; j < n; j++) idx[j] = idx[j - 1] + 1;
            }
        }
        for (unsigned c = 0; c < 2; c++) layouts_with[c] += here[c] > 0;
    }
    fclose(sol);
    printf("{\n  \"layouts\": %u, \"keyed_frames_tested\": %llu,\n", nl, frames);
    const char *name[2] = {"set", "toggle"};
    for (unsigned c = 0; c < 2; c++) {
        printf("  \"%s_keyed_by_fixed_pulses\": [", name[c]);
        for (unsigned n = 0; n <= FIXED; n++) printf("%s%llu", n ? ", " : "", found[c][n]);
        printf("], \"%s_layouts_with_keyed\": %u,\n", name[c], layouts_with[c]);
        printf("  \"%s_single_address_by_pulses\": [", name[c]);
        for (unsigned n = 0; n <= FIXED; n++) printf("%s%llu", n ? ", " : "", single_found[c][n]);
        printf("],\n");
    }
    printf("  \"solutions_file\": \"solutions.txt\"\n}\n");
    return 0;
}
