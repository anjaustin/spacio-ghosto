#include "internal.h"

void sg_start(sg_session *s, sg_order order) {
    if (s) *s = (sg_session){.order = (unsigned)order <= SG_HIGH_FIRST ? order : 255,
                             .candidates = 255};
}

/* Independent check of the drained field. After a pair of probes the
 * working switch is restored. The terminal sinks retain the parity of
 * arrivals, including the snapshot. No clock or stored trace is replayed. */
static uint8_t expected_bank(const sg_round *r, unsigned base, sg_plane *expected) {
    uint8_t live = 255, v = 255, z = 0;
    unsigned tree = 0;
    for (unsigned h = 0; h < 4; ++h) {
        uint8_t x = sg_lesson_word(SG_HIGH_FIRST, h); /* physical layout */
        v ^= x ^ 255;
        z ^= x ^ live;
        unsigned node = 0;
        for (unsigned width = 2; width <= 8; width *= 2) {
            for (unsigned i = 0; i < 8; i += width) {
                if ((live & x) & (((1u << width)-1) << i)) tree ^= 1u << node;
                ++node;
            }
        }
        live &= pop8(r->samples[h]) >= 2 ? x : (uint8_t)~x;
    }
    v ^= (uint8_t)~live;
    for (unsigned i = 0; i < 8; ++i) {
        unsigned site = base+5*i;
        if (!(live & (1u << i))) { put(expected, site); put(expected, site+1); }
        if (v & (1u << i)) put(expected, site+2);
        if (z & (1u << i)) put(expected, site+4);
    }
    for (unsigned i = 0; i < 7; ++i)
        if (tree & (1u << i)) put(expected, base+43+4*i);
    return live;
}

/* With one arbitrary round, the possible stationary truths after two
 * reports are their union. After three, a truth needs two witnesses. */
static uint8_t feasible(const sg_session *s) {
    uint8_t a = s->reports[0], b = s->reports[1], c = s->reports[2];
    if (s->rounds < 2) return 255;
    if (s->rounds == 2) return a | b;
    return (a & b) | (a & c) | (b & c);
}

/* Order and raw rounds determine everything else. No circuit runs here, so
 * the result can veto a saved file or an executor. */
sg_error sg_rebuild(sg_session *s) {
    if (s->order > SG_HIGH_FIRST || s->rounds > 3) return SG_CORRUPT;
    s->field = (sg_plane){{0}};
    for (unsigned j = 0; j < 3; ++j) {
        for (unsigned h = 0; h < 4; ++h)
            if (s->raw[j].samples[h] > (j < s->rounds ? 7 : 0)) return SG_CORRUPT;
        s->reports[j] = j < s->rounds ? expected_bank(&s->raw[j], j*SG_BANK, &s->field) : 0;
    }
    uint8_t eligible = feasible(s);
    s->status = !eligible ? SG_CONFLICT : pop8(eligible) == 1 ? SG_READY : SG_HOLD;
    s->candidates = sg_place(eligible, s->order);
    if (s->rounds == 3 || s->status == SG_READY)
        for (unsigned i = 0; i < 8; ++i)
            if (!(eligible & (1u << i)))
                for (unsigned j = 0; j < 3; ++j) put(&s->field, SG_FINAL+5*i+j);
    return SG_OK;
}

sg_error sg_validate(const sg_session *s) {
    if (!s) return SG_INVALID;
    sg_session want = *s;
    TRY(sg_rebuild(&want));
    return want.status != s->status || want.candidates != s->candidates ||
           memcmp(want.reports, s->reports, sizeof want.reports) ||
           memcmp(&want.field, &s->field, sizeof want.field) ? SG_CORRUPT : SG_OK;
}

/* Check both raw voter rails, snapshot rails, checkpoint and final taps
 * separately from the field that will actually serve subsequent reads. */
sg_error sg_accept(sg_session *s, unsigned first, const sg_step *trace) {
    for (unsigned j = first; j < s->rounds; ++j) {
        unsigned t = sg_begin[j]-sg_begin[first], base = j*SG_BANK;
        for (unsigned k = 0; k < 136; ++k) {
            if (k%33 != 25 && k%33 != 31 && sg_rails(&trace[t+k].active, base))
                return SG_MISMATCH;
        }
        for (unsigned h = 0; h < 4; ++h) {
            const sg_plane *vote = &trace[t+33*h+20].active;
            unsigned tap = base+SG_READER+11;
            unsigned y = pop8(s->raw[j].samples[h]) >= 2;
            if (has(vote, tap) != 1-y || has(vote, tap+12) != y) return SG_MISMATCH;
        }
        uint8_t live = sg_rails(&trace[t+134].active, base+2);
        unsigned excluded = 255 ^ live;
        if (sg_rails(&trace[t+135].active, base+2) != excluded ||
            sg_rails(&trace[t+132].bits, base) != excluded ||
            sg_rails(&trace[t+132].bits, base+1) != excluded) return SG_MISMATCH;
        s->reports[j] = live;
        if (!j) continue;
        uint8_t taps = 0;
        for (unsigned i = 0; i < 8; ++i) {
            unsigned at = t+136+13*i;
            taps |= has(&trace[at+6].active, SG_VOTER+11) << i;
            if (j == 2 && sg_rails(&trace[at+7].active, SG_FINAL) != (taps & (1u << i)))
                return SG_MISMATCH;
            for (unsigned k = 0; k < 12; ++k)
                if (has(&trace[at+12].bits, SG_VOTER+k)) return SG_MISMATCH;
        }
        unsigned expected = j == 1 ? s->reports[0] & s->reports[1] : 255 ^ feasible(s);
        if (taps != expected) return SG_MISMATCH;
    }
    s->field = trace[sg_begin[s->rounds]-sg_begin[first]-1].bits;
    uint8_t eligible = feasible(s);
    s->status = !eligible ? SG_CONFLICT : pop8(eligible) == 1 ? SG_READY : SG_HOLD;
    s->candidates = sg_place(eligible, s->order);
    return SG_OK;
}

/* Two reports may force a unique pin before the three-way vote. The host
 * authorizes that decision, then pulses the same blank record/working cells.
 * Retired banks have no addresses in this short installation program. */
static sg_error install_early(sg_runtime *rt, sg_session *s, sg_stats *stats) {
    sg_program *p = &rt->program;
    sg_reset(p, 3);
    uint8_t live = feasible(s);
    for (unsigned i = 0; i < 8; ++i) {
        TRY(sg_grid(p, 1, 3));
        TRY(sg_record(p, 3*i));
        if (!(live & (1u << i))) TRY(sg_drive(p, 0, 3*i));
    }
    sg_stats extra;
    TRY(sg_execute(rt, p, &(sg_plane){{0}}, rt->trace, SG_TICKS, &extra));
    for (unsigned i = 0; i < 8; ++i)
        for (unsigned k = 0; k < 3; ++k)
            if (has(&rt->trace[2].bits, 3*i+k)) put(&s->field, SG_FINAL+5*i+k);
    stats->ticks += extra.ticks;
    stats->visits += extra.visits;
    stats->idle += extra.idle;
    stats->frames += extra.frames;
    /* The installation occupies disjoint sites of the fresh reader. */
    stats->footprint += extra.footprint;
    stats->written_record_ticks += extra.written_record_ticks;
    return SG_OK;
}

sg_error sg_observe(sg_runtime *rt, sg_session *s, const sg_round *rounds,
                    size_t count, sg_stats *stats) {
    if (!rt || !rounds || !count) return SG_INVALID;
    TRY(sg_validate(s));
    if (s->status != SG_HOLD) return SG_SEALED;
    if (count > 3u-s->rounds) return SG_INVALID;
    sg_session next = *s;
    memcpy(next.raw+next.rounds, rounds, count*sizeof(*rounds));
    next.rounds += count;
    sg_stats measured;
    TRY(sg_compile_recovery(&rt->program, &next, s->rounds));
    TRY(sg_execute(rt, &rt->program, &s->field, rt->trace, SG_TICKS, &measured));
    TRY(sg_accept(&next, s->rounds, rt->trace));
    if (next.rounds == 2 && next.status == SG_READY) TRY(install_early(rt, &next, &measured));
    if (sg_validate(&next)) return SG_MISMATCH;
    *s = next;
    if (stats) *stats = measured;
    return SG_OK;
}

sg_error sg_query(sg_runtime *rt, const sg_session *s, const uint8_t *x,
                  uint8_t *out, size_t count) {
    if (!rt || !x || !out || !count) return SG_INVALID;
    TRY(sg_validate(s));
    if (s->status != SG_READY) {
        memset(out, s->status == SG_HOLD ? SG_DEFER : SG_REJECT, count);
        return SG_OK;
    }
    /* Only the eight working switches cross into the query scratch area. */
    uint8_t live = 255 ^ sg_rails(&s->field, SG_FINAL+1);
    return sg_read(rt, live, s->order, x, out, count);
}

sg_error sg_probe(sg_runtime *rt, const sg_session *s, uint8_t x, sg_answer *answer,
                  sg_step trace[SG_PROBE_TICKS], sg_stats *stats) {
    if (!rt || !trace || !answer) return SG_INVALID;
    TRY(sg_validate(s));
    if (s->status != SG_READY) return SG_INVALID;
    TRY(sg_compile_probe(&rt->program, sg_place(x, s->order)));
    TRY(sg_execute(rt, &rt->program, &s->field, trace, SG_PROBE_TICKS, stats));
    unsigned a = has(&trace[SG_QUERY_TICKS-1].active, SG_TOTAL-1);
    unsigned b = has(&trace[SG_PROBE_TICKS-1].active, SG_TOTAL-1);
    if (a+b != 1 || sg_rails(&trace[SG_PROBE_TICKS-1].bits, SG_FINAL+1) !=
                    sg_rails(&s->field, SG_FINAL+1)) return SG_MISMATCH;
    *answer = a ? SG_YES : SG_NO;
    return SG_OK;
}
