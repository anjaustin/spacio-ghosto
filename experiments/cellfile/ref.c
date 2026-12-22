/* The conventional references of journal/cell_file.md: one C function per
 * kind of cell, on the same inputs. Their machine code is measured from the
 * object file. With -DREF_MAIN it prints each gate's truth table as the
 * number the gates lists use, and checks the memory functions on every case. */
unsigned g_zero(unsigned a, unsigned b) { (void)a; (void)b; return 0; }
unsigned g_a_and_not_b(unsigned a, unsigned b) { return a & ~b & 1; }
unsigned g_not_b(unsigned a, unsigned b) { (void)a; return ~b & 1; }
unsigned g_b_and_not_a(unsigned a, unsigned b) { return b & ~a & 1; }
unsigned g_not_a(unsigned a, unsigned b) { (void)b; return ~a & 1; }
unsigned g_and(unsigned a, unsigned b) { return a & b; }
unsigned g_a(unsigned a, unsigned b) { (void)b; return a; }
unsigned g_b(unsigned a, unsigned b) { (void)a; return b; }
unsigned g_or(unsigned a, unsigned b) { return a | b; }
unsigned g_one(unsigned a, unsigned b) { (void)a; (void)b; return 1; }
/* state holds two bits per cell; key 0 clears its bit and key 1 sets its bit */
unsigned lesson4(unsigned state, unsigned r, unsigned w) { unsigned at = 2 * r + w; return (state & ~(1u << at)) | w << at; }
unsigned query4(unsigned state, unsigned r, unsigned w) { return state >> (2 * r + w) & 1; }
unsigned query8(unsigned state, unsigned r, unsigned w) { return state >> (2 * r + w) & 1; }
void ref_end(void) {}

#ifdef REF_MAIN
#include <stdio.h>
int main(void) {
    unsigned (*g[])(unsigned, unsigned) = {g_zero, g_a_and_not_b, g_not_b, g_b_and_not_a, g_not_a, g_and, g_a, g_b, g_or, g_one};
    const char *n[] = {"0", "a AND NOT b", "NOT b", "b AND NOT a", "NOT a", "AND", "a", "b", "OR", "1"};
    for (unsigned i = 0; i < 10; i++) {
        unsigned fn = 0;
        for (unsigned c = 0; c < 4; c++) fn |= g[i](c & 1, c >> 1) << c;
        printf("%s|%u\n", n[i], fn);
    }
    unsigned right = 0;
    for (unsigned s = 0; s < 256; s++) for (unsigned r = 0; r < 4; r++) for (unsigned w = 0; w < 2; w++) {
        unsigned m = s >> 2 * r & 3, after = (m & ~(1u << w)) | w << w;
        right += lesson4(s, r, w) == ((s & ~(3u << 2 * r)) | after << 2 * r) && query8(s, r, w) == (m >> w & 1) &&
                 query4(s, r, w) == (m >> w & 1);
    }
    printf("memory|%u of 2048\n", right);
    return 0;
}
#endif
