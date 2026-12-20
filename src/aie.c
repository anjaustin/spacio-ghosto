#include "internal.h"

enum { WIDTH = 120, HEIGHT = 90, MIX = 2*SG_PIXELS, FILTERS = MIX+16 };
typedef uint8_t lookup[512][16];
struct sg_aie {
    sg_submit submit;
    void *user;
    uint8_t packet[SG_PACKET], tensor[SG_TENSOR];
    unsigned location[SG_SITES];
    lookup table;
};

/* The measured two-tick program: centre, west and south convolution taps.
 * For the control change exactly one constant on the second east rail. */
void sg_aie_weights(uint8_t packet[SG_PACKET], bool cut) {
    static const int8_t mix[16] = {16,0, 16,-2, 16,-6, 16,-8, 16,-10, 0,2};
    static const int east[6] = {0,0,0,1,-1,0}, north[6] = {1,-1,-1,1,0,0};
    static const int turn[6] = {1,-1,0,-1,1,0};
    static const int gains[5][3] = {{2,0,0},{0,4,0},{1,2,-1},{1,-2,1},{2,4,0}};
    memcpy(packet+MIX, mix, 16);
    uint8_t *f = packet+FILTERS;
    memset(f, 0, SG_PACKET-FILTERS);
    for (unsigned h = 0; h < 6; ++h) {
        for (unsigned c = 0; c < 5; ++c) {
            unsigned k = 72*c+9*h;
            f[k+3] = gains[c][0]*east[h];
            f[k+7] = gains[c][0]*north[h];
            f[k+4] = gains[c][1]*turn[h] + (h == 5 ? gains[c][2] : 0);
        }
        f[72*5+9*h+4] = 4*east[h];
        f[72*6+9*h+4] = 4*north[h];
    }
    if (cut) f[72*2+9*5+4] -= 2;
}

static int quantize(int acc) { return acc <= 0 ? 0 : acc >= 2032 ? 127 : (acc+8)/16; }

/* CPU model of the programmed quantized filters. The two input planes
 * permit exactly eight values per site, hence 512 local contexts. */
static void compile_table(const uint8_t *packet, lookup table) {
    const int8_t *mix = (const int8_t *)packet+MIX, *f = (const int8_t *)packet+FILTERS;
    int hidden[8][8];
    for (int v = 0; v < 8; ++v)
        for (int h = 0; h < 8; ++h)
            hidden[v][h] = quantize(4*v*mix[2*h]+32*mix[2*h+1]);
    for (unsigned i = 0; i < 512; ++i) {
        for (unsigned c = 0; c < 16; ++c) {
            int total = 0;
            for (unsigned h = 0; h < 8; ++h) {
                unsigned k = 72*c+9*h;
                total += hidden[i & 7][h]*f[k+4] + hidden[(i >> 3) & 7][h]*f[k+3]
                         + hidden[i >> 6][h]*f[k+7];
            }
            table[i][c] = quantize(total);
        }
    }
}

sg_error sg_aie_model(void *user, const uint8_t packet[SG_PACKET], uint8_t out[SG_TENSOR]) {
    lookup local;
    uint8_t (*table)[16] = user ? ((sg_aie *)user)->table : local;
    if (!user) compile_table(packet, table);
    for (unsigned i = 0; i < SG_PIXELS; ++i) {
        if ((packet[i] & ~28u) || packet[SG_PIXELS+i] != 32) return SG_INVALID;
        unsigned center = packet[i]/4;
        unsigned west = i % WIDTH ? packet[i-1]/4 : 0;
        unsigned south = i+WIDTH < SG_PIXELS ? (packet[i+WIDTH] & 28)/4 : 0;
        memcpy(out+16*i, table[center+8*west+64*south], 16);
    }
    return SG_OK;
}

sg_error sg_aie_open(sg_runtime *rt) {
    sg_aie *a = rt->aie = sg_map(sizeof *a);
    if (!a) return SG_NOMEM;
    sg_aie_weights(a->packet, false);
    memset(a->packet+SG_PIXELS, 32, SG_PIXELS);
    if (rt->backend == SG_AIE_MODEL) {
        compile_table(a->packet, a->table);
        a->submit = sg_aie_model;
        a->user = a;
    }
    return SG_OK;
}
void sg_aie_close(sg_aie *a) { sg_unmap(a, sizeof *a); }

sg_error sg_attach_aie(sg_runtime *rt, sg_submit submit, void *user) {
    if (!rt || rt->backend != SG_AIE_DEVICE || !submit) return SG_INVALID;
    rt->aie->submit = submit;
    rt->aie->user = user;
    return SG_OK;
}

/* Leave a moat of blank pixels between boards. When a rectangle cannot
 * fit, map individual sites and use only first departures on every frame. */
static bool place(sg_aie *a, const sg_program *p) {
    unsigned x = 0, y = 0, height = 0;
    for (unsigned j = 0; j < p->grids; ++j) {
        sg_rect r = p->rect[j];
        if (x+r.width > WIDTH) { y += height+1; x = height = 0; }
        if (y+r.height > HEIGHT) {
            for (unsigned i = 0; i < p->sites; ++i) a->location[i] = 2*(i%60)+240*(i/60);
            return false;
        }
        for (unsigned v = 0; v < r.height; ++v)
            for (unsigned u = 0; u < r.width; ++u)
                a->location[r.offset+v*r.width+u] = (HEIGHT-1-y-v)*WIDTH+x+u;
        x += r.width+1;
        if (height < r.height) height = r.height;
    }
    return true;
}

static bool local_only(const sg_program *p, unsigned t) {
    if (t >= p->ticks || p->incoming[t]) return false;
    for (unsigned k = 0; k < SG_WORDS; ++k) if (p->drive[t].w[k]) return false;
    return true;
}

sg_error sg_aie_run(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                    sg_step *trace, sg_stats *stats) {
    sg_aie *a = rt->aie;
    if (!a->submit) return SG_UNAVAILABLE;
    bool adjacent = place(a, p);
    sg_plane bits = *initial, pending = {{0}};
    for (unsigned t = 0; t < p->ticks; ) {
        sg_plane active = p->drive[t];
        for (unsigned k = p->incoming[t]; k; k = p->links[k].next) {
            sg_link l = p->links[k];
            if (has(&trace[l.tick].active, l.src)) put(&active, l.dest);
        }
        for (unsigned k = 0; k < SG_WORDS; ++k) {
            if (pending.w[k] & active.w[k]) return SG_COLLISION;
            active.w[k] |= pending.w[k];
        }
        memset(a->packet, 0, SG_PIXELS);
        for (unsigned i = 0; i < p->sites; ++i)
            a->packet[a->location[i]] = 4*has(&active, i)+16*has(&bits, i);
        if (rt->backend == SG_AIE_DEVICE) memset(a->tensor, 255, sizeof a->tensor);
        TRY(a->submit(a->user, a->packet, a->tensor));
        if (stats) ++stats->frames;
        unsigned steps = adjacent && local_only(p, t+1) ? 2 : 1;
        for (unsigned j = 0; j < steps; ++j) {
            pending = (sg_plane){{0}};
            sg_plane next = {{0}};
            for (unsigned i = 0; i < p->sites; ++i) {
                const uint8_t *o = a->tensor+16*a->location[i];
                unsigned east = o[j ? 2 : 5], north = o[j ? 3 : 6];
                if (o[1] > 1 || o[0] > 1 || o[4] != o[1]+o[0] ||
                    (j && o[0] != has(&active, i)) || east+north != has(&active, i) ||
                    (east && !has(&bits, i)) || (north && has(&bits, i))) return SG_MISMATCH;
                if (o[j ? 4 : 1] & 1) put(&next, i);
                if (east || north) {
                    unsigned dest = p->neighbor[i][east];
                    if (dest != SG_SITES) put(&pending, dest);
                }
            }
            trace[t++] = (sg_step){active, next, pending};
            bits = next;
            active = pending;
        }
    }
    return SG_OK;
}
