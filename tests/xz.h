#ifndef SG_XZ_H
#define SG_XZ_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Decoder for the archived captures: a single .xz stream of LZMA2 blocks
 * with CRC64. Every header, size, padding byte and checksum is verified.
 * The output is the dictionary, so nothing is allocated. */
typedef struct {
    const uint8_t *in, *end;
    uint8_t *out;          /* dictionary start */
    size_t at, dict, room; /* bytes since that start, reach, limit */
    uint32_t range, code, rep[4];
    unsigned state, lc, lp, pb;
    bool bad;
    struct {
        uint16_t match[12][16], again[12], again0[12], again1[12], again2[12], single[12][16];
        uint16_t slot[4][64], near[115], align[16], literal[16][0x300];
        struct { uint16_t choice[2], low[16][8], mid[16][8], high[256]; } len[2];
    } p; /* adaptive probabilities only */
} xz;

static uint8_t xz_next(xz *z) {
    if (z->in < z->end) return *z->in++;
    z->bad = true;
    return 0;
}
static void xz_normalize(xz *z) {
    if (z->range >> 24) return;
    z->range <<= 8;
    z->code = z->code << 8 | xz_next(z);
}
static unsigned xz_bit(xz *z, uint16_t *p) {
    xz_normalize(z);
    uint32_t bound = (z->range >> 11)**p;
    if (z->code < bound) {
        z->range = bound;
        *p += (2048-*p) >> 5;
        return 0;
    }
    z->range -= bound;
    z->code -= bound;
    *p -= *p >> 5;
    return 1;
}
static unsigned xz_tree(xz *z, uint16_t *p, unsigned bits) {
    unsigned v = 1;
    for (unsigned i = 0; i < bits; ++i) v = 2*v+xz_bit(z, p+v);
    return v-(1u << bits);
}
static unsigned xz_reverse(xz *z, uint16_t *p, unsigned bits) {
    unsigned v = 1, r = 0;
    for (unsigned i = 0; i < bits; ++i) {
        unsigned b = xz_bit(z, p+v);
        v = 2*v+b;
        r |= b << i;
    }
    return r;
}
static unsigned xz_length(xz *z, unsigned kind, unsigned pos) {
    if (!xz_bit(z, &z->p.len[kind].choice[0])) return 2+xz_tree(z, z->p.len[kind].low[pos], 3);
    if (!xz_bit(z, &z->p.len[kind].choice[1])) return 10+xz_tree(z, z->p.len[kind].mid[pos], 3);
    return 18+xz_tree(z, z->p.len[kind].high, 8);
}

static void xz_reset(xz *z) {
    for (size_t i = 0; i < sizeof z->p/2; ++i) ((uint16_t *)&z->p)[i] = 1024;
    memset(z->rep, 0, sizeof z->rep);
    z->state = 0;
}

static bool xz_lzma(xz *z, size_t limit) {
    uint32_t *rep = z->rep;
    while (z->at < limit && !z->bad) {
        unsigned pos = z->at & ((1u << z->pb)-1), s = z->state, len = 1;
        if (!xz_bit(z, &z->p.match[s][pos])) {
            unsigned before = z->at ? z->out[z->at-1] : 0, v = 1;
            uint16_t *p = z->p.literal[((z->at & ((1u << z->lp)-1)) << z->lc)+(before >> (8-z->lc))];
            if (s >= 7) {
                if (rep[0] >= z->at) return false;
                unsigned like = z->out[z->at-rep[0]-1], half = 0x100;
                while (v < 0x100) {
                    like <<= 1;
                    unsigned want = like & half, b = xz_bit(z, p+half+want+v);
                    v = 2*v+b;
                    half &= b ? want : ~want;
                }
            } else while (v < 0x100) v = 2*v+xz_bit(z, p+v);
            z->out[z->at++] = (uint8_t)v;
            z->state = s < 4 ? 0 : s < 10 ? s-3 : s-6;
            continue;
        }
        if (!xz_bit(z, &z->p.again[s])) {
            rep[3] = rep[2]; rep[2] = rep[1]; rep[1] = rep[0];
            len = xz_length(z, 0, pos);
            unsigned slot = xz_tree(z, z->p.slot[len < 6 ? len-2 : 3], 6), bits = slot/2-1;
            if (slot < 4) rep[0] = slot;
            else if (slot < 14) {
                rep[0] = (2+slot%2) << bits;
                rep[0] += xz_reverse(z, z->p.near+rep[0]-slot, bits);
            } else {
                uint32_t far = 2+slot%2;
                for (bits -= 4; bits; --bits) {
                    xz_normalize(z);
                    z->range >>= 1;
                    bool one = z->code >= z->range;
                    if (one) z->code -= z->range;
                    far = 2*far+one;
                }
                rep[0] = (far << 4)+xz_reverse(z, z->p.align, 4);
            }
            z->state = s < 7 ? 7 : 10;
        } else {
            bool latest = !xz_bit(z, &z->p.again0[s]);
            if (latest && !xz_bit(z, &z->p.single[s][pos])) z->state = s < 7 ? 9 : 11;
            else {
                if (!latest) {
                    unsigned k = !xz_bit(z, &z->p.again1[s]) ? 1 : !xz_bit(z, &z->p.again2[s]) ? 2 : 3;
                    uint32_t chosen = rep[k];
                    for (; k; --k) rep[k] = rep[k-1];
                    rep[0] = chosen;
                }
                len = xz_length(z, 1, pos);
                z->state = s < 7 ? 8 : 11;
            }
        }
        if (rep[0] >= z->at || rep[0] >= z->dict || len > limit-z->at) return false;
        for (; len; --len, ++z->at) z->out[z->at] = z->out[z->at-rep[0]-1];
    }
    xz_normalize(z);
    return !z->bad && !z->code && z->in == z->end;
}

static uint64_t xz_crc(const uint8_t *p, size_t n, uint64_t poly) {
    uint64_t table[256], ones = poly >> 32 ? UINT64_MAX : UINT32_MAX, r = ones;
    for (unsigned i = 0; i < 256; ++i) {
        table[i] = i;
        for (unsigned b = 0; b < 8; ++b) table[i] = table[i] >> 1 ^ (table[i] & 1 ? poly : 0);
    }
    for (size_t i = 0; i < n; ++i) r = r >> 8 ^ table[(r ^ p[i]) & 255];
    return r ^ ones;
}
static uint64_t xz_le(const uint8_t *p, unsigned n) {
    uint64_t v = 0;
    while (n--) v = v << 8 | p[n];
    return v;
}
static bool xz_crc32(const uint8_t *p, size_t n) {
    return xz_crc(p, n, 0xedb88320) == xz_le(p+n, 4);
}
/* Seven bits per byte, in the shortest form. */
static bool xz_size(const uint8_t **p, const uint8_t *end, uint64_t *v) {
    *v = 0;
    for (unsigned i = 0; i < 9 && *p < end; ++i) {
        uint8_t b = *(*p)++;
        *v |= (uint64_t)(b & 127) << (7*i);
        if (!(b & 128)) return b || !i;
    }
    return false;
}

/* LZMA2 chunks up to their end marker. */
static bool xz_chunks(xz *z, const uint8_t **from, const uint8_t *end, uint8_t *out, size_t room) {
    const uint8_t *p = *from;
    bool fresh = true, props = true; /* a dictionary, then properties, are due */
    size_t done = 0;
    while (p < end) {
        unsigned c = *p++;
        if (!c) {
            *from = p;
            z->at += (size_t)(z->out-out);
            return true;
        }
        if (c >= 0xe0 || c == 1) {
            z->out = out+done;
            z->at = 0;
            fresh = false;
            props = true;
        } else if (fresh) return false;
        bool plain = c < 0x80;
        if ((plain && c > 2) || end-p < (plain ? 2 : 4)) return false;
        size_t n = (plain ? 0 : (size_t)(c & 31) << 16)+(size_t)(p[0] << 8 | p[1])+1;
        size_t packed = plain ? n : (size_t)(p[2] << 8 | p[3])+1;
        p += plain ? 2 : 4;
        if (n > room-done) return false;
        if (plain) {
            if ((size_t)(end-p) < n) return false;
            memcpy(z->out+z->at, p, n);
            z->at += n;
        } else {
            if (c >= 0xc0) {
                if (p == end || *p > 224) return false;
                z->lc = *p%9;
                z->lp = *p/9%5;
                z->pb = *p++/45;
                if (z->lc+z->lp > 4) return false;
                props = false;
            } else if (props) return false;
            if (c >= 0xa0) xz_reset(z);
            if ((size_t)(end-p) < packed || packed < 5 || *p) return false;
            z->in = p+5;
            z->end = p+packed;
            z->range = UINT32_MAX;
            z->code = (uint32_t)p[1] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 8 | p[4];
            z->bad = false;
            if (!xz_lzma(z, z->at+n)) return false;
        }
        p += packed;
        done += n;
    }
    return false;
}

/* The decoded size, or SIZE_MAX if anything at all is wrong. */
static size_t xz_decode(const uint8_t *in, size_t n, uint8_t *out, size_t room) {
    enum { BLOCKS = 16 };
    static const uint8_t magic[] = {0xfd,'7','z','X','Z',0,0,4};
    static xz z;
    uint64_t sizes[BLOCKS][2], v;
    unsigned blocks = 0;
    size_t total = 0;
    if (n < 32 || n%4 || memcmp(in, magic, 8) || !xz_crc32(in+6, 2)) return SIZE_MAX;
    const uint8_t *p = in+12, *foot = in+n-12;
    while (p < foot && *p) {
        const uint8_t *start = p;
        size_t head = 4*(size_t)*p+4;
        if (blocks == BLOCKS || (size_t)(foot-p) < head || !xz_crc32(p, head-4)) return SIZE_MAX;
        const uint8_t *q = p+2, *end = p+head-4;
        uint64_t packed = 0, plain = 0;
        if (p[1] & 0x3f) return SIZE_MAX; /* exactly one filter */
        if ((p[1] & 0x40) && !xz_size(&q, end, &packed)) return SIZE_MAX;
        if ((p[1] & 0x80) && !xz_size(&q, end, &plain)) return SIZE_MAX;
        if (end-q < 3 || q[0] != 0x21 || q[1] != 1 || q[2] > 40) return SIZE_MAX;
        z.dict = q[2] == 40 ? UINT32_MAX : (size_t)(2 | (q[2] & 1)) << (q[2]/2+11);
        for (q += 3; q < end; ++q) if (*q) return SIZE_MAX;
        p += head;
        if (!xz_chunks(&z, &p, foot, out+total, room-total)) return SIZE_MAX;
        size_t used = (size_t)(p-start);
        if (((start[1] & 0x40) && packed != used-head) || ((start[1] & 0x80) && plain != z.at))
            return SIZE_MAX;
        while ((p-start)%4) if (p == foot || *p++) return SIZE_MAX;
        if (foot-p < 8 || xz_crc(out+total, z.at, UINT64_C(0xc96c5795d7870f42)) != xz_le(p, 8))
            return SIZE_MAX;
        p += 8;
        sizes[blocks][0] = used+8;
        sizes[blocks++][1] = z.at;
        total += z.at;
    }
    const uint8_t *index = p;
    if (p++ >= foot || !xz_size(&p, foot, &v) || v != blocks) return SIZE_MAX;
    for (unsigned i = 0; i < blocks; ++i)
        for (unsigned j = 0; j < 2; ++j)
            if (!xz_size(&p, foot, &v) || v != sizes[i][j]) return SIZE_MAX;
    while ((p-index)%4) if (p == foot || *p++) return SIZE_MAX;
    if (foot-p != 4 || !xz_crc32(index, (size_t)(p-index)) ||
        4*(xz_le(foot+4, 4)+1) != (uint64_t)(foot-index) ||
        xz_crc(foot+4, 6, 0xedb88320) != xz_le(foot, 4) || memcmp(foot+8, "\0\4YZ", 4))
        return SIZE_MAX;
    return total;
}
#endif
