#include "internal.h"

/* A site that takes n pulses sends half of them each way, and the odd one where
 * its switch points, in whatever order they come. So a site is passed once for
 * all that wait there, not once for each. Every neighbour has a higher number:
 * one sweep empties the grids, and only a wire can leave something for the next. */
enum { SWEEPS = 1 << 20 };

sg_error sg_count(const sg_program *p, const sg_standing *wires, size_t nwires,
                  const sg_plane *initial, const uint64_t *pulses,
                  uint64_t *seen, sg_plane *final) {
    TRY(sg_check_start(p, initial));
    if (!pulses || (nwires && !wires)) return SG_INVALID;
    if (nwires > SG_WIRES) return SG_LIMIT;
    uint64_t waiting[SG_SITES] = {0}, total[SG_SITES] = {0};
    uint16_t first[SG_SITES] = {0}, next[SG_WIRES+1];
    sg_plane bits = *initial;
    for (size_t k = 0; k < nwires; ++k) {
        if (wires[k].site >= p->sites || wires[k].dest >= p->sites || !has(&p->ports, wires[k].dest))
            return SG_INVALID;
        next[k+1] = first[wires[k].site];
        first[wires[k].site] = (uint16_t)(k+1);
    }
    for (unsigned i = 0; i < p->sites; ++i) {
        if (pulses[i] && !has(&p->ports, i)) return SG_INVALID;
        waiting[i] = pulses[i];
    }
    bool more = true;
    for (unsigned sweep = 0; more; ++sweep) {
        if (sweep == SWEEPS) return SG_LIMIT;
        more = false;
        bool over = false;
        sg_plane odd = {{0}};
        const sg_rect *r = p->rect, *end = r + p->grids;
        for (; r < end; ++r) for (unsigned y = 0, i = r->offset; y < r->height; ++y) {
            /* What goes east stays in a register; what goes north waits for the next row. */
            uint64_t east = 0;
            uint64_t *above = y+1 < r->height ? waiting+i+r->width : NULL;
            for (unsigned x = 0; x < r->width; ++x, ++i) {
                uint64_t n;
                over |= __builtin_add_overflow(waiting[i], east, &n);
                waiting[i] = 0;
                over |= __builtin_add_overflow(total[i], n, &total[i]);
                odd.w[i / 64] |= (n & 1) << i % 64;
                east = n/2 + (n & bits.w[i / 64] >> i % 64 & 1);
                if (above) over |= __builtin_add_overflow(above[x], n-east, &above[x]);
                if (n) for (unsigned k = first[i]; k; k = next[k]) {
                    unsigned d = wires[k-1].dest;
                    over |= __builtin_add_overflow(waiting[d], n, &waiting[d]);
                    more |= d <= i;
                }
            }
        }
        for (unsigned k = 0; k < SG_WORDS; ++k) bits.w[k] ^= odd.w[k];
        if (over) return SG_LIMIT;
    }
    if (seen) memcpy(seen, total, p->sites * sizeof *seen);
    if (final) *final = bits;
    return SG_OK;
}
