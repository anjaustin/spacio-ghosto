/* For journal/native_cover.md. Uses nothing of the library.
 * cover run N S LAYOUT     every method; S 0 for walls that never move
 * cover dump               small runs, every step, for cover.py */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 64, CELLS = (MOST + 2) * (MOST + 2) };
static int n, W, step_[4]; /* north, east, south, west */
static uint8_t inside[CELLS], first[CELLS], open_[CELLS];
static uint64_t world, coins; /* one stream for the walls, one for the ties */
static uint64_t draw(uint64_t *s) { *s ^= *s << 13; *s ^= *s >> 7; *s ^= *s << 17; return *s * 0x2545F4914F6CDD1Dull; }

static int stack[CELLS];
static int reach(int from, uint8_t *seen) {
    int top = 0, count = 1;
    memset(seen, 0, CELLS);
    seen[from] = 1, stack[top++] = from;
    while (top) {
        int c = stack[--top];
        for (int k = 0; k < 4; k++) { int d = c + step_[k]; if (open_[d] && !seen[d]) seen[d] = 1, count++, stack[top++] = d; }
    }
    return count;
}
static int cells(void) { int o = 0; for (int c = 0; c < W * W; c++) o += open_[c]; return o; }
static int start(int side, int layout) { /* returns where the walker begins */
    static uint8_t seen[CELLS];
    n = side, W = n + 2;
    step_[0] = W, step_[1] = 1, step_[2] = -W, step_[3] = -1;
    memset(inside, 0, sizeof inside);
    for (int y = 1; y <= n; y++) for (int x = 1; x <= n; x++) inside[y * W + x] = 1;
    world = 0x9E3779B97F4A7C15ull * (layout + 1) + n * 1000003u;
    for (int i = 0; i < 20; i++) draw(&world);
    for (;;) {
        for (int c = 0; c < W * W; c++) open_[c] = inside[c] && draw(&world) % 5 != 0;
        int c;
        do c = draw(&world) % (W * W); while (!open_[c]);
        if (reach(c, seen) * 10 < n * n * 6) continue;
        for (int d = 0; d < W * W; d++) open_[d] = seen[d];
        memcpy(first, open_, sizeof first);
        return c;
    }
}
/* Turns one cell; returns it. */
static int move_wall(int walker) {
    static uint8_t seen[CELLS];
    for (;;) {
        int c = (draw(&world) % n + 1) * W + draw(&world) % n + 1, to = draw(&world) % 5 != 0;
        if (c == walker || open_[c] == to) continue;
        int near = 0, one = 0;
        for (int k = 0; k < 4; k++) if (open_[c + step_[k]]) near++, one = c + step_[k];
        if (!near) continue;
        if (to) { open_[c] = 1; return c; }
        /* Going round the eight cells about it: one stretch that is open keeps its neighbours together. */
        const int ring[8] = {W, W + 1, 1, 1 - W, -W, -W - 1, -1, W - 1};
        int stretches = 0;
        for (int i = 0; i < 8; i++) stretches += open_[c + ring[i]] && !open_[c + ring[(i + 1) & 7]];
        open_[c] = 0;
        if (stretches > 1 && near > 1 && reach(one, seen) != cells()) { open_[c] = 1; continue; }
        return c;
    }
}

enum { SWITCH, RANDOM, OLDEST, FEWEST, MARK2, MARK4, NEAREST, WORTH, WAYS };
static const char *const name[WAYS] = {"switches", "random", "oldest", "fewest", "mark-2", "mark-4", "nearest", "worth"};
static int last[CELLS], count[CELLS], round_[CELLS], since[CELLS]; /* last: step of the last visit, -1 for none */
static uint8_t point[CELLS], mark[CELLS];
static int dist[CELLS], from[CELLS], queue[CELLS];

/* Distances from a cell; stops at a cell not visited in this round if told to, and returns it. */
static int spread(int c, int round) {
    int head = 0, tail = 0;
    memset(dist, -1, sizeof dist);
    dist[c] = 0, queue[tail++] = c;
    while (head < tail) {
        int v = queue[head++];
        if (round && round_[v] != round) return v;
        for (int k = 0; k < 4; k++) { int d = v + step_[k]; if (open_[d] && dist[d] < 0) dist[d] = dist[v] + 1, from[d] = v, queue[tail++] = d; }
    }
    return -1;
}

typedef struct { double worst, cover, mean, open; } result;
static result patrol(int way, int side, int layout, int S, int steps, int show) {
    int c = start(side, layout), fresh = 0, never, round = 1, target = -1, moved = 1, looks = 0;
    result r = {0, steps, 0, 0};
    coins = 0xD1B54A32D192ED03ull * (layout + 1) + way;
    for (int i = 0; i < 20; i++) draw(&coins);
    memset(count, 0, sizeof count), memset(round_, 0, sizeof round_), memset(since, 0, sizeof since);
    memset(point, 3, sizeof point), memset(last, -1, sizeof last), memset(mark, 0, sizeof mark);
    never = cells() - 1, last[c] = 0, count[c] = 1, round_[c] = 1;
    const int bits = way == MARK4 ? 4 : 2, period = way == MARK4 ? n * n / 4 : n * n, all = (1 << bits) - 1;
    if (show) {
        printf("%d %d %s open", n, S, name[way]);
        for (int d = 0; d < W * W; d++) if (first[d]) printf(" %d", d);
        printf(" path %d", c);
    }
    if (!never) r.cover = 0;
    for (int t = 1; t <= steps; t++) {
        int go = -1, ties = 0;
        if (way == SWITCH) {
            int k = point[c];
            do k = (k + 1) & 3; while (!open_[c + step_[k]]);
            point[c] = k, go = c + step_[k];
        } else if (way == RANDOM) {
            do go = c + step_[draw(&coins) >> 62]; while (!open_[go]);
        } else if (way <= MARK4) {
            long low = 0;
            for (int k = 0; k < 4; k++) {
                int d = c + step_[k];
                if (!open_[d]) continue;
                long v = way == OLDEST ? last[d] : way == FEWEST ? count[d] : -(long)((t / period - mark[d]) & all);
                if (!ties || v < low) low = v, go = d, ties = 1;
                else if (v == low && draw(&coins) % ++ties == 0) go = d;
            }
        } else if (way == NEAREST) {
            int v = spread(c, round);
            if (v < 0) round++, round_[c] = round, v = spread(c, round);
            while (from[v] != c) v = from[v];
            go = v;
        } else {
            if (target < 0 || target == c || !open_[target]) {
                double best = -1;
                spread(c, 0);
                for (int d = 0; d < W * W; d++) if (open_[d] && d != c) {
                    double v = (double)(t - (last[d] > since[d] ? last[d] : since[d])) / dist[d];
                    if (v > best) best = v, target = d;
                }
                moved = 1;
            }
            if (moved) spread(target, 0), moved = 0;
            for (int k = 0; k < 4; k++) { int d = c + step_[k]; if (open_[d] && dist[d] == dist[c] - 1) { go = d; break; } }
        }
        c = go;
        if (last[c] < 0) never--;
        last[c] = t, count[c]++, round_[c] = round, mark[c] = (t / period) & all;
        if (show) printf(" %d", c);
        if (!never && !fresh) r.cover = t, fresh = 1;
        if (S && t % S == 0) {
            int d = move_wall(c);
            moved = 1;
            if (open_[d]) since[d] = t, never += last[d] < 0; else never -= last[d] < 0;
            if (show) printf(" ~%d", d);
            if (!never && !fresh) r.cover = t, fresh = 1;
        }
        if (t > steps / 2 && t % n == 0) {
            int most = 0, o = 0;
            double sum = 0;
            for (int d = 0; d < W * W; d++) if (open_[d]) {
                int age = t - (last[d] > since[d] ? last[d] : since[d]);
                if (age > most) most = age;
                sum += age, o++;
            }
            r.worst += most, r.mean += sum / o, r.open += o, looks++;
        }
    }
    r.worst /= looks, r.mean /= looks, r.open /= looks;
    if (show) printf(" worst %.9f cover %.0f mean %.9f\n", r.worst, r.cover, r.mean);
    return r;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "dump")) {
        for (int l = 0; l < 6; l++) for (int s = 0; s < 3; s++) for (int w = 0; w < WAYS; w++) patrol(w, 8, l, s * s * 2, 1200, 1);
        return 0;
    }
    if (argc != 5 || strcmp(argv[1], "run")) return 2;
    int side = atoi(argv[2]), S = atoi(argv[3]), l = atoi(argv[4]);
    if (side < 8 || side > MOST) return 2;
    for (int w = 0; w < WAYS; w++) {
        result r = patrol(w, side, l, S, 100 * side * side, 0);
        printf("%s %.6f %.6f %.6f %d\n", name[w], r.worst / r.open, r.cover / r.open, r.mean / r.open, r.cover == 100 * side * side);
    }
    return 0;
}
