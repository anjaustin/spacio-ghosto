#include "internal.h"
#ifdef __aarch64__
#include <arm_neon.h>
#endif

const char *sg_error_text(sg_error e) {
    static const char *const messages[] = {
        "ok", "invalid input or wiring", "circuit capacity exceeded", "occupied injection",
        "protected site visited", "undrained circuit", "inconsistent computation",
        "session sealed", "invalid saved state", "storage error", "backend unavailable",
        "device execution failed", "out of memory", "recorded by a different circuit",
        "history does not match its witness", "not at the expected position"
    };
    return (unsigned)e < sizeof(messages)/sizeof(*messages) ? messages[e] : "unknown error";
}

const char *sg_backend_name(sg_backend backend) {
    static const char *const names[] = {"scalar", "neon", "opencl", "aie-model", "aie-device"};
    return (unsigned)backend < sizeof(names)/sizeof(*names) ? names[backend] : "unknown";
}

const char *sg_device_name(const sg_runtime *rt) { return rt ? rt->device : "none"; }

sg_error sg_open(sg_runtime **out, sg_backend backend) {
    if (!out) return SG_INVALID;
    *out = NULL;
    if ((unsigned)backend > SG_AIE_DEVICE) return SG_INVALID;
#ifndef __aarch64__
    if (backend == SG_NEON) return SG_UNAVAILABLE;
#endif
    sg_runtime *rt = sg_map(sizeof *rt);
    if (!rt) return SG_NOMEM;
    rt->backend = backend;
    sg_format(rt->device, sizeof rt->device, "%s", sg_backend_name(backend));
    sg_error rc = SG_OK;
    if (backend == SG_OPENCL) rc = sg_cl_open(rt);
    if (backend == SG_AIE_MODEL || backend == SG_AIE_DEVICE) rc = sg_aie_open(rt);
    if (rc) { sg_close(rt); return rc; }
    *out = rt;
    return SG_OK;
}

void sg_close(sg_runtime *rt) {
    if (!rt) return;
    sg_cl_close(rt->cl);
    sg_aie_close(rt->aie);
    sg_unmap(rt, sizeof *rt);
}

void sg_reset(sg_program *p, unsigned ticks) {
    /* Only clear the live part of the schedule. Builders overwrite all links. */
    p->sites = p->grids = p->wires = 0;
    p->ticks = ticks;
    p->east = p->ports = p->records = (sg_plane){{0}};
    memset(p->north, 0, sizeof p->north);
    memset(p->drive, 0, ticks * sizeof(sg_plane));
    memset(p->claimed, 0, ticks * sizeof(sg_plane));
    memset(p->hold, 0, ticks * sizeof(sg_plane));
    memset(p->incoming, 0, ticks * sizeof(uint16_t));
    memset(p->outgoing, 0, ticks * sizeof(uint16_t));
}

sg_program *sg_program_new(unsigned ticks) {
    if (!ticks || ticks > SG_TICKS) return NULL;
    sg_program *p = sg_map(sizeof *p);
    if (p) sg_reset(p, ticks);
    return p;
}
sg_error sg_program_reset(sg_program *p, unsigned ticks) {
    if (!p || !ticks || ticks > SG_TICKS) return SG_INVALID;
    sg_reset(p, ticks);
    return SG_OK;
}
void sg_program_free(sg_program *p) { sg_unmap(p, sizeof *p); }

sg_error sg_grid(sg_program *p, unsigned w, unsigned h) {
    if (!p || !h || !(w == 1 || w == 2 || w == 3 || w == 6)) return SG_INVALID;
    if (h > (SG_SITES - p->sites)/w) return SG_LIMIT;
    unsigned n = w == 6 ? 3 : w - 1;
    p->rect[p->grids++] = (sg_rect){p->sites, w, h};
    for (unsigned y = 0; y < h; ++y) {
        for (unsigned x = 0; x < w; ++x) {
            unsigned i = p->sites++;
            if (!x || !y) put(&p->ports, i);
            if (y+1 < h) put(&p->north[n], i);
            if (x+1 < w) put(&p->east, i);
            p->neighbor[i][0] = y+1 < h ? i+w : SG_SITES;
            p->neighbor[i][1] = x+1 < w ? i+1 : SG_SITES;
        }
    }
    return SG_OK;
}

static sg_error reserve(sg_program *p, unsigned t, unsigned i) {
    if (!p || t >= p->ticks || i >= p->sites || !has(&p->ports, i)) return SG_INVALID;
    if (has(&p->claimed[t], i)) return SG_COLLISION;
    put(&p->claimed[t], i);
    return SG_OK;
}

sg_error sg_drive(sg_program *p, unsigned tick, unsigned site) {
    TRY(reserve(p, tick, site));
    put(&p->drive[tick], site);
    return SG_OK;
}

sg_error sg_wire(sg_program *p, unsigned tick, unsigned site, unsigned later, unsigned dest) {
    if (!p || site >= p->sites || tick >= later) return SG_INVALID;
    if (p->wires == SG_WIRES) return SG_LIMIT;
    TRY(reserve(p, later, dest));
    p->links[++p->wires] = (sg_link){tick, site, later, dest, p->incoming[later], p->outgoing[tick]};
    p->incoming[later] = p->outgoing[tick] = p->wires;
    return SG_OK;
}

sg_error sg_record(sg_program *p, unsigned site) {
    if (!p || site >= p->sites) return SG_INVALID;
    put(&p->records, site);
    return SG_OK;
}

sg_error sg_freeze(sg_program *p, unsigned from, unsigned first, unsigned count) {
    if (!p || from > p->ticks || first >= p->sites || count > p->sites-first) return SG_INVALID;
    sg_plane mask = {{0}};
    for (unsigned i = first; i < first+count; ++i) put(&mask, i);
    for (unsigned t = from; t < p->ticks; ++t)
        for (unsigned k = 0; k < SG_WORDS; ++k) p->hold[t].w[k] |= mask.w[k];
    return SG_OK;
}

sg_error sg_check_start(const sg_program *p, const sg_plane *initial) {
    if (!p || !initial || !p->sites || !p->ticks || p->ticks > SG_TICKS) return SG_INVALID;
    /* No site from p->sites on may be set: the top of its word, then every word above. */
    unsigned k = p->sites / 64;
    uint64_t outside = k < SG_WORDS ? initial->w[k] >> p->sites % 64 : 0;
    while (++k < SG_WORDS) outside |= initial->w[k];
    return outside ? SG_INVALID : SG_OK;
}

/* The audit's counts: visits, protected site-ticks, written record-ticks,
 * idle ticks and every site visited. On ARM, NEON counts bits a byte at a
 * time: three vectors add at most 24 to a byte in one tick. */
#ifdef __aarch64__
typedef struct { uint64x2_t visits, held, written, touched[SG_WORDS/2]; uint64_t idle; } sg_tally;
static inline uint8x16_t bits8(uint64x2_t x) { return vcntq_u8(vreinterpretq_u8_u64(x)); }
static inline uint64x2_t widen(uint8x16_t x) { return vpaddlq_u32(vpaddlq_u16(vpaddlq_u8(x))); }
static inline void tally(sg_tally *c, const sg_plane *a, const sg_plane *hold, const sg_plane *old,
                         const sg_plane *records) {
    uint8x16_t v = vdupq_n_u8(0), h = v, w = v;
    for (unsigned k = 0; k < SG_WORDS; k += 2) {
        uint64x2_t x = vld1q_u64(a->w+k);
        c->touched[k/2] = vorrq_u64(c->touched[k/2], x);
        v = vaddq_u8(v, bits8(x));
        h = vaddq_u8(h, bits8(vld1q_u64(hold->w+k)));
        w = vaddq_u8(w, bits8(vandq_u64(vld1q_u64(old->w+k), vld1q_u64(records->w+k))));
    }
    c->visits = vaddq_u64(c->visits, widen(v));
    c->held = vaddq_u64(c->held, widen(h));
    c->written = vaddq_u64(c->written, widen(w));
}
static inline void settle(const sg_tally *c, sg_stats *stats) {
    uint8x16_t f = vdupq_n_u8(0);
    for (unsigned k = 0; k < SG_WORDS/2; ++k) f = vaddq_u8(f, bits8(c->touched[k]));
    stats->visits += vaddvq_u64(c->visits);
    stats->protected_site_ticks += vaddvq_u64(c->held);
    stats->written_record_ticks += vaddvq_u64(c->written);
    stats->footprint += vaddvq_u64(widen(f));
    stats->idle += c->idle;
}
#else
typedef struct { uint64_t visits, held, written; sg_plane touched; uint64_t idle; } sg_tally;
static inline void tally(sg_tally *c, const sg_plane *a, const sg_plane *hold, const sg_plane *old,
                         const sg_plane *records) {
    for (unsigned k = 0; k < SG_WORDS; ++k) {
        c->touched.w[k] |= a->w[k];
        c->visits += __builtin_popcountll(a->w[k]);
        c->held += __builtin_popcountll(hold->w[k]);
        c->written += __builtin_popcountll(old->w[k] & records->w[k]);
    }
}
static inline void settle(const sg_tally *c, sg_stats *stats) {
    stats->visits += c->visits;
    stats->protected_site_ticks += c->held;
    stats->written_record_ticks += c->written;
    for (unsigned k = 0; k < SG_WORDS; ++k) stats->footprint += __builtin_popcountll(c->touched.w[k]);
    stats->idle += c->idle;
}
#endif

/* The audit checks every intermediate field, including the hardware readback.
 * A failed audit adds nothing to stats. */
sg_error sg_audit(const sg_program *p, const sg_plane *initial, const sg_step *trace,
                  sg_stats *stats) {
    const sg_plane *old = initial;
    sg_tally c;
    memset(&c, 0, sizeof c);
    for (unsigned t = 0; t < p->ticks; ++t) {
        const sg_step *s = trace+t;
        uint64_t any = 0;
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            uint64_t a = s->active.w[k];
            if (a & (p->hold[t].w[k] | (old->w[k] & p->records.w[k]))) return SG_FROZEN;
            if ((a ^ old->w[k]) != s->bits.w[k]) return SG_MISMATCH;
            if (t+1 == p->ticks && s->pending.w[k]) return SG_PENDING;
            any |= a;
        }
        if (stats) {
            tally(&c, &s->active, &p->hold[t], old, &p->records);
            c.idle += !any;
        }
        old = &s->bits;
    }
    if (stats) {
        settle(&c, stats);
        stats->ticks = p->ticks;
        stats->scheduled = p->wires;
        for (unsigned i = 1; i <= p->wires; ++i) {
            const sg_link *l = &p->links[i];
            stats->fired += has(&trace[l->tick].active, l->src);
        }
    }
    return SG_OK;
}

sg_error sg_execute(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                    sg_step *trace, size_t capacity, sg_stats *stats) {
    if (!rt || !trace || !p || capacity < p->ticks) return SG_INVALID;
    TRY(sg_check_start(p, initial));
    const sg_plane start = *initial; /* which may be in the trace, to go on from its end */
    if (stats) *stats = (sg_stats){0};
    switch (rt->backend) {
    case SG_SCALAR:
    case SG_NEON: TRY(sg_run_cpu(p, &start, trace, rt->backend == SG_NEON)); break;
    case SG_OPENCL: TRY(sg_cl_run(rt, p, &start, NULL, 1, trace)); break;
    case SG_AIE_DEVICE:
    case SG_AIE_MODEL: TRY(sg_aie_run(rt, p, &start, trace, stats)); break;
    default: return SG_UNAVAILABLE;
    }
    TRY(sg_audit(p, &start, trace, stats));
    return rt->tape ? sg_tape_add(rt->tape, p, trace) : SG_OK;
}
