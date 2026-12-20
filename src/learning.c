#include "internal.h"

sg_error sg_clean_start(sg_learner *s, sg_order order, sg_retention retention) {
    if (!s || (unsigned)order > SG_HIGH_FIRST || (unsigned)retention > SG_WORKING_ONLY)
        return SG_INVALID;
    *s = (sg_learner){.order=order, .retention=retention};
    return SG_OK;
}

static sg_error valid(const sg_learner *s) {
    if (!s || s->order > SG_HIGH_FIRST || s->lessons > 4 || s->retention > SG_WORKING_ONLY)
        return SG_INVALID;
    unsigned records = sg_rails(&s->field, 0), working = sg_rails(&s->field, 1);
    if (records != (s->retention == SG_KEEP_RECORDS ? working : 0)) return SG_MISMATCH;
    return SG_OK;
}

sg_error sg_teach(sg_runtime *rt, sg_learner *s, uint8_t triplet, sg_stats *stats) {
    if (!rt || triplet > 7) return SG_INVALID;
    TRY(valid(s));
    if (s->lessons == 4) return SG_SEALED;
    TRY(sg_compile_clean(&rt->program, s, triplet));
    TRY(sg_execute(rt, &rt->program, &s->field, rt->trace, SG_TICKS, stats));
    unsigned y = pop8(triplet) >= 2;
    const sg_plane *taps = &rt->trace[20].active;
    if (has(taps, 79) != 1-y || has(taps, 91) != y) return SG_MISMATCH;
    unsigned word = sg_place(sg_lesson_word(s->order, s->lessons), s->order);
    unsigned excluded = sg_rails(&s->field, 1) | (y ? 255^word : word);
    sg_learner next = *s;
    next.field = rt->trace[33].bits;
    ++next.lessons;
    if (sg_rails(&next.field, 1) != excluded) return SG_MISMATCH;
    TRY(valid(&next));
    *s = next;
    return SG_OK;
}

sg_error sg_predict(sg_runtime *rt, const sg_learner *s, const uint8_t *x,
                    uint8_t *out, size_t count) {
    if (!rt || !x || !out || !count) return SG_INVALID;
    TRY(valid(s));
    return sg_read(rt, 255 ^ sg_rails(&s->field, 1), s->order, x, out, count);
}
