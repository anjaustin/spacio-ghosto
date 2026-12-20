#include "internal.h"

/* In both orders, physically adjacent siblings are separated last. */
uint8_t sg_place(uint8_t word, sg_order order) {
    uint8_t out = 0;
    for (unsigned i = 0; i < 8; ++i) out |= ((word >> i) & 1) << permute(i, order);
    return out;
}

uint8_t sg_lesson_word(sg_order order, unsigned lesson) {
    static const uint8_t patterns[2][4] = {{0xaa,0xcc,0xf0,0x69}, {0xf0,0xcc,0xaa,0x69}};
    return patterns[order][lesson];
}

uint8_t sg_rails(const sg_plane *field, unsigned base) {
    uint8_t result = 0;
    for (unsigned i = 0; i < 8; ++i) result |= has(field, base+5*i) << i;
    return result;
}

static sg_error bank(sg_program *p, bool teachers) {
    for (unsigned i = 0; i < 8; ++i) {
        unsigned record = p->sites;
        TRY(sg_grid(p, 1, 3));
        TRY(sg_record(p, record));
        TRY(sg_grid(p, 2, 1));
    }
    for (unsigned i = 0; i < 7; ++i) TRY(sg_grid(p, 2, 2));
    if (teachers) {
        TRY(sg_grid(p, 3, 4));
        TRY(sg_grid(p, 3, 4));
    }
    return SG_OK;
}

static sg_error reduction(sg_program *p, unsigned start, unsigned base) {
    unsigned layer[8], dest = base+40;
    for (unsigned i = 0; i < 8; ++i) layer[i] = base+5*i+2;
    for (unsigned n = 8; n > 1; n /= 2, start += 3) {
        for (unsigned i = 0; i < n; i += 2, dest += 4) {
            for (unsigned j = 0; j < 2; ++j) {
                TRY(sg_wire(p, start, layer[i],   start+1+j, dest+2));
                TRY(sg_wire(p, start, layer[i+1], start+2+j, dest+1));
            }
            layer[i/2] = dest+3;
        }
    }
    return SG_OK;
}

sg_error sg_compile_reader(sg_program *p) {
    sg_reset(p, SG_QUERY_TICKS);
    TRY(bank(p, false));
    TRY(reduction(p, 1, 0));
    for (unsigned i = 0; i < 8; ++i) TRY(sg_freeze(p, 0, 5*i, 1));
    return SG_OK;
}

/* Balance a 3 x 4 voting rectangle after its observation at t+6. */
static sg_error balance(sg_program *p, unsigned t, unsigned v) {
    TRY(sg_drive(p, t+4, v+9));
    for (unsigned i = 0; i < 3; ++i) TRY(sg_drive(p, t+7, v+i));
    return SG_OK;
}

static sg_error teach(sg_program *p, unsigned base, unsigned t, uint8_t x, uint8_t samples,
                      bool bypass) {
    if (samples > 7) return SG_INVALID;
    TRY(reduction(p, t+11, base));
    for (unsigned label = 0; label < 2; ++label) {
        unsigned voter = base+SG_READER+12*label;
        for (unsigned j = 0; j < 3; ++j) {
            unsigned delay = ((samples >> j) & 1) == label ? 0 : 4;
            TRY(sg_drive(p, t+14+delay, voter+3*j));
        }
        TRY(balance(p, t+14, voter));
    }
    for (unsigned i = 0; i < 8; ++i) {
        unsigned r = base+5*i, w = r+1, v = r+2, g = r+3, z = r+4;
        if (x & (1u << i)) {
            TRY(sg_drive(p, t+i, g));
            TRY(sg_drive(p, t+10+i, g));
        }
        TRY(sg_drive(p, t+8, g));
        TRY(sg_drive(p, t+9, g));
        TRY(sg_wire(p, t+9, z, t+10, w));
        TRY(sg_wire(p, t+9, z, t+11, w));
        for (unsigned label = 0; label < 2; ++label) {
            unsigned u = t+21+6*label, src = base+SG_READER+12*label+11;
            TRY(sg_wire(p, t+20, src, u, g));
            TRY(sg_wire(p, t+20, src, u+4, g));
            TRY(sg_wire(p, t+9+label, z, u, w));
            TRY(sg_wire(p, t+9+label, z, u+1, w));
            TRY(sg_wire(p, u+1, v, u+2, g));
            TRY(sg_wire(p, u+1, v, u+3, g));
            /* A blank record would route its first pulse north to W one
             * tick later. Only a working-only learner can omit this write. */
            TRY(sg_wire(p, u+3, z, u+4+bypass, r+bypass));
        }
    }
    return SG_OK;
}

sg_error sg_compile_lesson(sg_program *p, uint8_t drive, uint8_t samples) {
    sg_reset(p, 34);
    TRY(bank(p, true));
    return teach(p, 0, 0, drive, samples, false);
}

sg_error sg_compile_clean(sg_program *p, const sg_learner *s, uint8_t samples) {
    uint8_t x = sg_place(sg_lesson_word(s->order, s->lessons), s->order);
    if (s->retention == SG_KEEP_RECORDS) return sg_compile_lesson(p, x, samples);
    sg_reset(p, 34);
    TRY(bank(p, true));
    for (unsigned i = 0; i < 8; ++i) TRY(sg_freeze(p, 0, 5*i, 1));
    return teach(p, 0, 0, x, samples, true);
}

/* The saved checkpoint contains both rails (one is the complement of
 * the other). No resampling or replay of the retired bank on resume. */
static sg_error vote(sg_program *p, const sg_session *s, unsigned first, unsigned j,
                     unsigned pin, unsigned t) {
    bool final = j == 2;
    TRY(balance(p, t, SG_VOTER));
    for (unsigned row = 0; row < 3; ++row) {
        unsigned dest = SG_VOTER+3*row;
        if (row > j) {
            TRY(sg_drive(p, t+4, dest));
        } else if (row < first) {
            unsigned eligible = (s->reports[row] >> pin) & 1;
            TRY(sg_drive(p, t+4*(eligible == final), dest));
        } else {
            unsigned snap = sg_begin[row]-sg_begin[first]+133;
            unsigned src = row*SG_BANK+5*pin+2;
            TRY(sg_wire(p, snap+1+final, src, t, dest));
            TRY(sg_wire(p, snap+2-final, src, t+4, dest));
        }
    }
    if (final) TRY(sg_wire(p, t+6, SG_VOTER+11, t+7, SG_FINAL+5*pin));
    return SG_OK;
}

static sg_error recovery_layout(sg_program *p) {
    for (unsigned i = 0; i < 3; ++i) TRY(bank(p, true));
    TRY(sg_grid(p, 3, 4));
    return bank(p, false);
}

sg_error sg_compile_probe(sg_program *p, uint8_t physical) {
    sg_reset(p, SG_PROBE_TICKS);
    TRY(recovery_layout(p));
    TRY(sg_freeze(p, 0, 0, SG_FINAL));
    TRY(reduction(p, 1, SG_FINAL));
    TRY(reduction(p, 1+SG_QUERY_TICKS, SG_FINAL));
    for (unsigned i = 0; i < 8; ++i) {
        unsigned t = (physical & (1u << i)) ? 0 : SG_QUERY_TICKS;
        unsigned r = SG_FINAL+5*i;
        TRY(sg_freeze(p, 0, r, 1));
        TRY(sg_drive(p, t, r+1));
        TRY(sg_drive(p, t+1, r+1));
    }
    return SG_OK;
}

sg_error sg_compile_recovery(sg_program *p, const sg_session *s, unsigned first) {
    if (first >= s->rounds || s->rounds > 3 || s->order > SG_HIGH_FIRST) return SG_INVALID;
    sg_reset(p, sg_begin[s->rounds]-sg_begin[first]);
    TRY(recovery_layout(p));
    if (first) TRY(sg_freeze(p, 0, 0, first*SG_BANK));
    for (unsigned j = first; j < s->rounds; ++j) {
        unsigned t = sg_begin[j]-sg_begin[first], base = j*SG_BANK;
        for (unsigned h = 0; h < 4; ++h) {
            uint8_t drive = sg_place(sg_lesson_word(s->order, h), s->order);
            TRY(teach(p, base, t+33*h, drive, s->raw[j].samples[h], false));
        }
        for (unsigned i = 0; i < 8; ++i) {
            TRY(sg_drive(p, t+133, base+5*i+1));
            TRY(sg_drive(p, t+134, base+5*i+1));
            if (j) TRY(vote(p, s, first, j, i, t+136+13*i));
        }
        TRY(sg_freeze(p, t+136, base, SG_BANK));
    }
    return SG_OK;
}

sg_error sg_gate(sg_runtime *rt, uint16_t *state, unsigned a, unsigned b, unsigned *answer) {
    if (!rt || !state || !answer || a > 1 || b > 1) return SG_INVALID;
    sg_program *p = &rt->program;
    sg_reset(p, 12);
    TRY(sg_grid(p, 3, 3));
    TRY(sg_drive(p, a ? 0 : 4, 1));
    /* Slot four is the state-changing symbol. Slot five restores the grid. */
    TRY(sg_drive(p, b ? 1 : 4, 3));
    TRY(sg_drive(p, 2, 0));
    TRY(sg_drive(p, 6, 0));
    TRY(sg_drive(p, 7, 2));
    TRY(sg_drive(p, 9, 6));
    sg_plane start = {{*state}};
    TRY(sg_execute(rt, p, &start, rt->trace, SG_TICKS, NULL));
    *answer = has(&rt->trace[6].active, 8);
    *state = rt->trace[11].bits.w[0];
    return SG_OK;
}
