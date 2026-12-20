// The public header compiles as C++, and its functions keep C linkage.
#include "sg.h"

int main() {
    sg_runtime *rt = nullptr;
    if (sg_open(&rt, SG_SCALAR) != SG_OK) return 1;
    sg_session s;
    sg_start(&s, SG_LOW_FIRST);
    sg_round r = {{7, 7, 0, 7}};
    sg_error rc = sg_observe(rt, &s, &r, 1, nullptr);
    sg_close(rt);
    return rc == SG_OK && s.rounds == 1 ? 0 : 1;
}
