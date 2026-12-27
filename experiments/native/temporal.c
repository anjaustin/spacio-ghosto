#include "temporal.h"

/* All links from this site and word into the same destination word with
 * the same delay can copy their selected bits with one masked rotation. */
static void add_copy(time_plan *plan, const sg_link *l) {
    unsigned shift = (l->later - l->tick) % 64;
    uint16_t *head = &plan->head[l->tick/64][l->src];
    unsigned i = *head;
    for (; i; i = plan->copy[i].next) {
        const time_copy *c = &plan->copy[i];
        if (c->word == l->later/64 && c->dest == l->dest && c->shift == shift) break;
    }
    if (!i) {
        i = ++plan->copies;
        plan->copy[i] = (time_copy){0, l->later/64, l->dest, shift, *head};
        *head = i;
    }
    plan->copy[i].mask |= bit(l->tick);
}

sg_error time_compile(time_plan *plan, const sg_program *p) {
    const sg_plane zero = {{0}};
    if (!plan) return SG_INVALID;
    TRY(sg_check_start(p, &zero));
    memset(plan, 0, sizeof *plan);
    plan->p = p;
    unsigned first = 0;
    for (unsigned t = 0; t < p->ticks; ++t) {
        /* A copy to this site or an earlier one must come from a completed
         * window. Cut just before the first delivery that would violate it. */
        bool cut = t && !(t % 64);
        for (unsigned i = p->incoming[t]; i; i = p->links[i].next) {
            const sg_link *l = &p->links[i];
            cut |= l->dest <= l->src && l->tick >= first;
            add_copy(plan, l);
        }
        if (cut) {
            plan->end[plan->windows++] = t;
            first = t;
        }
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            plan->ports[plan->windows].w[k] |= p->claimed[t].w[k];
            for (uint64_t u = p->claimed[t].w[k]; u; u &= u-1) {
                unsigned s = 64*k + __builtin_ctzll(u);
                plan->reserved[t/64][s] |= bit(t);
                if (has(&p->drive[t], s)) plan->drive[t/64][s] |= bit(t);
            }
            for (uint64_t u = p->hold[t].w[k]; u; u &= u-1)
                plan->hold[t/64][64*k + __builtin_ctzll(u)] |= bit(t);
        }
    }
    plan->end[plan->windows++] = p->ticks;
    return SG_OK;
}

static sg_error inject(const time_plan *plan, time_plane events, const time_input *in,
                       unsigned count) {
    const sg_program *p = plan->p;
    if (count > p->sites || (count && !in)) return SG_INVALID;
    for (unsigned i = 0; i < count; ++i) {
        unsigned s = in[i].site;
        if (s >= p->sites || !has(&p->ports, s) || (i && s <= in[i-1].site)) return SG_INVALID;
        for (unsigned w = 0; w < TIME_WORDS; ++w) {
            uint64_t x = in[i].ticks[w];
            if (!x) continue;
            if (64*w >= p->ticks || (64*w+64 > p->ticks && (x >> (p->ticks%64))))
                return SG_INVALID;
            if (plan->reserved[w][s] & x) return SG_COLLISION;
            events[w][s] |= x;
        }
    }
    return SG_OK;
}

sg_error time_run(const time_plan *plan, const sg_plane *start,
                  const time_input *in, unsigned count, sg_plane *final, time_trace *trace) {
    if (!plan) return SG_INVALID;
    const sg_program *p = plan->p;
    TRY(sg_check_start(p, start));
    time_plane events;
    bool fixed = !count && !p->wires;
    if (!fixed) for (unsigned w = 0; w*64 < p->ticks; ++w)
        memcpy(events[w], plan->drive[w], p->sites * sizeof(uint64_t));
    TRY(inject(plan, events, in, count));
    sg_plane state = *start, carry = {{0}};
    uint64_t local[SG_SITES+1] = {0}; /* indexed by destination; last slot absorbs exits */
    sg_error status = SG_OK;
    unsigned lo = 0;
    for (unsigned r = 0; r < plan->windows; ++r) {
        unsigned hi = plan->end[r], w = lo / 64;
        uint64_t first = bit(lo), last = bit(hi-1), mask = 2*last - first;
        uint64_t terminal = hi == p->ticks ? last : 0;
        const uint64_t *drive = fixed ? plan->drive[w] : events[w];
        if (trace && first == 1) {
            /* Start with a constant history. Each window XORs in its
             * changes, including their effect through the rest of the word. */
            memset(trace->active[w], 0, p->sites * sizeof(uint64_t));
            memset(trace->pending[w], 0, p->sites * sizeof(uint64_t));
            for (unsigned s = 0; s < p->sites; ++s)
                trace->bits[w][s] = -(uint64_t)has(&state, s);
        }
        sg_plane ready = plan->ports[r];
        for (unsigned i = 0; i < count; ++i)
            if (in[i].ticks[w] & mask) put(&ready, in[i].site);
        for (unsigned k = 0; k*64 < p->sites; ++k) {
            uint64_t flips = 0, next = 0, blocked = 0;
            /* Visit scheduled ports and local destinations. Every local
             * destination is still ahead of the sweep. */
            ready.w[k] |= carry.w[k];
            while (ready.w[k]) {
                unsigned s = k*64 + __builtin_ctzll(ready.w[k]);
                ready.w[k] &= ready.w[k]-1;
                /* local[s] is pending AT each tick. It arrives one tick later.
                 * Pending from the preceding window enters at the first bit. */
                uint64_t pending = local[s];
                local[s] = 0;
                uint64_t here = ((pending << 1) | (has(&carry, s) * first)) & mask;
                uint64_t added = drive[s] & mask;
                if (here & added) return SG_COLLISION;
                uint64_t a = here | added;
                if (pending & last) next |= bit(s);
                if (trace) trace->pending[w][s] |= pending;
                if (!a) continue;
                uint64_t parity = time_prefix(a);
                uint64_t b = parity ^ -(uint64_t)has(&state, s);
                /* On a visit, a post-flip one means the old switch was zero. */
                uint64_t north = a & b, east = a & ~b;
                unsigned n = p->neighbor[s][0], e = p->neighbor[s][1];
                local[n] |= north;
                local[e] |= east;
                if (north && n != SG_SITES) put(&ready, n);
                if (east && e != SG_SITES) put(&ready, e);
                blocked |= (a & plan->hold[w][s]) | (east & -(uint64_t)has(&p->records, s));
                flips |= (parity >> 63) << (s % 64);
                for (unsigned i = plan->head[w][s]; i; i = plan->copy[i].next) {
                    const time_copy *c = &plan->copy[i];
                    uint64_t x = a & c->mask;
                    events[c->word][c->dest] |= (x << c->shift) | (x >> ((64-c->shift) % 64));
                }
                if (trace) {
                    trace->active[w][s] |= a;
                    trace->bits[w][s] ^= parity;
                }
            }
            state.w[k] ^= flips;
            carry.w[k] = next;
            /* Execution detects collisions before the audit. At the final
             * tick the audit tests protection then drain, word by word. */
            if (blocked & ~terminal) status = SG_FROZEN;
            if (terminal && !status) {
                if (blocked) status = SG_FROZEN;
                else if (next) status = SG_PENDING;
            }
        }
        lo = hi;
    }
    if (!status && final) *final = state;
    return status;
}

/* Exchange off-diagonal blocks at six scales. The same permutation turns
 * 64 sites x 64 ticks into 64 ticks x 64 sites. */
static void transpose(uint64_t *a) {
    uint64_t mask = UINT32_MAX;
    for (unsigned j = 32; j; j >>= 1, mask ^= mask << j) {
        for (unsigned base = 0; base < 64; base += 2*j)
            for (unsigned k = base; k < base+j; ++k) {
                uint64_t x = ((a[k] >> j) ^ a[k+j]) & mask;
                a[k+j] ^= x;
                a[k] ^= x << j;
            }
    }
}

void time_unpack(const time_plan *plan, const time_trace *packed, sg_step *trace) {
    const sg_program *p = plan->p;
    memset(trace, 0, p->ticks * sizeof *trace);
    for (unsigned w = 0; 64*w < p->ticks; ++w) {
        for (unsigned k = 0; 64*k < p->sites; ++k) {
            uint64_t a[64] = {0}, b[64] = {0}, d[64] = {0};
            unsigned n = p->sites - 64*k;
            size_t bytes = (n < 64 ? n : 64) * sizeof(uint64_t);
            memcpy(a, packed->active[w]+64*k, bytes);
            memcpy(b, packed->bits[w]+64*k, bytes);
            memcpy(d, packed->pending[w]+64*k, bytes);
            transpose(a);
            transpose(b);
            transpose(d);
            for (unsigned j = 0; j < 64 && 64*w+j < p->ticks; ++j) {
                sg_step *step = &trace[64*w+j];
                step->active.w[k] = a[j];
                step->bits.w[k] = b[j];
                step->pending.w[k] = d[j];
            }
        }
    }
}
