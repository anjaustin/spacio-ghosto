/* OpenCL C 1.2. Stringified by the host compiler, so the installed binary
 * has no kernel file or build-time code generator dependency. A work item
 * owns its history. The twelve little-endian limbs span 384 sites. */
SG_KERNEL(
__kernel void route(__global const uint *p, __global uint *history,
                    __global uint *failures) {
    uint lane = get_global_id(0), ticks = p[0], at = 74;
    __global uint *tr = history + lane*ticks*36;
    uint bits[12], pending[12], drive[12], overlap = 0;
    for (uint k = 0; k < 12; ++k) {
        bits[k] = p[62+k];
        pending[k] = 0;
    }
    for (uint t = 0; t < ticks; ++t) {
        for (uint k = 0; k < 12; ++k)
            drive[k] = p[1] && t < 2 ? p[p[1]+12*lane+k] : p[at+k];
        at += 12;
        uint n = p[at++];
        for (uint j = 0; j < n; ++j) {
            uint l = p[at++], src = (l >> 9) & 511, dst = l & 511;
            uint pulse = tr[(l >> 18)*36 + (src >> 5)] >> (src & 31);
            drive[dst >> 5] |= (pulse & 1u) << (dst & 31);
        }
        uint carry = 0;
        for (uint k = 0; k < 12; ++k) {
            overlap |= pending[k] & drive[k];
            uint a = pending[k] | drive[k], b = bits[k], north = a & ~b;
            uint d1 = (a & b & p[2+k]) | (north & p[14+k]);
            uint d2 = north & p[26+k], d3 = north & p[38+k], d6 = north & p[50+k];
            pending[k] = carry | (d1 << 1) | (d2 << 2) | (d3 << 3) | (d6 << 6);
            carry = (d1 >> 31) | (d2 >> 30) | (d3 >> 29) | (d6 >> 26);
            bits[k] = b ^ a;
            tr[36*t+k] = a;
            tr[36*t+12+k] = bits[k];
            tr[36*t+24+k] = pending[k];
        }
    }
    failures[lane] = overlap;
}
)
