/* For journal/native_network.md. Uses nothing of the library.
 * network cost KIND N SEED    part A for every K; KIND is near or hub
 * network load KIND N SEED    part B
 * network dump                small runs of part A, for network.py */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NODES = 256, LINKS = 4096, CHANGES = 2000, LONGEST = 1 << 24 };
static int n, links, goal, hub;
static int end_[LINKS][2];
static uint8_t up[LINKS], first[LINKS];
static int degree[NODES], to[NODES][NODES], by[NODES][NODES]; /* neighbours and the links to them, by number of link */
static int change[20000];
static uint64_t seed;
static uint64_t draw(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return seed * 0x2545F4914F6CDD1Dull; }
static double unit(void) { return (draw() >> 11) * 0x1p-53; }

static int whole(void) { /* do the links that are up hold all together? */
    static int stack[NODES];
    uint8_t seen[NODES] = {1};
    int top = 0, count = 1;
    stack[top++] = 0;
    while (top) {
        int v = stack[--top];
        for (int k = 0; k < degree[v]; k++) if (up[by[v][k]] && !seen[to[v][k]]) seen[to[v][k]] = 1, count++, stack[top++] = to[v][k];
    }
    return count == n;
}
static int linked(int a, int b) { for (int k = 0; k < degree[a]; k++) if (to[a][k] == b) return 1; return 0; }
static void join(int a, int b) {
    end_[links][0] = a, end_[links][1] = b, up[links] = 1;
    to[a][degree[a]] = b, by[a][degree[a]++] = links;
    to[b][degree[b]] = a, by[b][degree[b]++] = links++;
}
static void make(int s, int changes) {
    static double x[NODES], y[NODES];
    seed = 0x9E3779B97F4A7C15ull * (s + 1) + n * 1000003u + hub;
    for (int i = 0; i < 20; i++) draw();
    links = 0, memset(degree, 0, sizeof degree);
    if (hub) {
        for (int a = 0; a < 4; a++) for (int b = 0; b < a; b++) join(a, b);
        for (int v = 4; v < n; v++) for (int k = 0; k < 3;) {
            int l = draw() % links, w = end_[l][draw() >> 63];
            if (w != v && !linked(v, w)) join(v, w), k++;
        }
    } else {
        for (int v = 0; v < n; v++) x[v] = unit(), y[v] = unit();
        double r2 = 7 / (3.14159265 * n);
        for (int a = 0; a < n; a++) for (int b = 0; b < a; b++) if ((x[a]-x[b])*(x[a]-x[b]) + (y[a]-y[b])*(y[a]-y[b]) < r2) join(a, b);
        while (!whole()) { /* the shortest link between two parts */
            int part[NODES], best[2] = {0, 0};
            double least = 9;
            for (int v = 0; v < n; v++) part[v] = v;
            for (int again = 1; again;) {
                again = 0;
                for (int l = 0; l < links; l++) {
                    int a = part[end_[l][0]], b = part[end_[l][1]];
                    if (a != b) part[end_[l][0]] = part[end_[l][1]] = a < b ? a : b, again = 1;
                }
            }
            for (int a = 0; a < n; a++) for (int b = 0; b < a; b++) if (part[a] != part[b]) {
                double d = (x[a]-x[b])*(x[a]-x[b]) + (y[a]-y[b])*(y[a]-y[b]);
                if (d < least) least = d, best[0] = a, best[1] = b;
            }
            join(best[0], best[1]);
        }
    }
    goal = draw() % n;
    for (int l = 0; l < links; l++) if (draw() % 5 == 0) { up[l] = 0; if (!whole()) up[l] = 1; }
    memcpy(first, up, sizeof first);
    for (int c = 0; c < changes;) {
        int l = draw() % links, on = draw() % 5 != 0;
        if (up[l] == on) continue;
        up[l] = on;
        if (!on && !whole()) { up[l] = 1; continue; }
        change[c++] = l;
    }
    memcpy(up, first, sizeof up);
}
static void distances(int *d) {
    int queue[NODES], head = 0, tail = 0;
    for (int v = 0; v < n; v++) d[v] = n;
    d[goal] = 0, queue[tail++] = goal;
    while (head < tail) {
        int v = queue[head++];
        for (int k = 0; k < degree[v]; k++) if (up[by[v][k]] && d[to[v][k]] == n) d[to[v][k]] = d[v] + 1, queue[tail++] = to[v][k];
    }
}
static int open_(int v) { int o = 0; for (int k = 0; k < degree[v]; k++) o += up[by[v][k]]; return o; }

enum { SWITCH, RANDOM, FRESH, RISE, MEND, WAYS };
static const char *const name[WAYS] = {"switches", "random", "fresh", "rise", "mend"};
typedef struct { double hops, wire, radio; } cost;

static cost carry(int way, int K, int changes, uint64_t starts) {
    int point[NODES], h[NODES], d[NODES];
    cost sum = {0};
    uint64_t coins = starts ^ 0x5555, from = starts;
    memcpy(up, first, sizeof up);
    distances(h);
    for (int v = 0; v < n; v++) point[v] = degree[v] - 1;
    for (int c = 0; c < changes; c++) {
        for (int p = 0; p < K; p++) {
            seed = from;
            int v;
            do v = draw() % n; while (v == goal);
            from = seed, seed = coins;
            for (long hops = 0; v != goal; hops++) {
                if (hops == LONGEST) { fprintf(stderr, "%s lost\n", name[way]); exit(1); }
                int k = 0;
                if (way == SWITCH) {
                    k = point[v];
                    do k = k + 1 == degree[v] ? 0 : k + 1; while (!up[by[v][k]]);
                    point[v] = k;
                } else if (way == RANDOM) {
                    do k = draw() % degree[v]; while (!up[by[v][k]]);
                } else {
                    int low = 1 << 30;
                    for (int j = 0; j < degree[v]; j++) if (up[by[v][j]] && h[to[v][j]] < low) low = h[to[v][j]], k = j;
                    if (way != FRESH && (h[v] < low + 1 || (way == MEND && h[v] > low + 1))) h[v] = low + 1, sum.wire += open_(v), sum.radio++;
                }
                v = to[v][k], sum.hops++;
            }
            coins = seed;
        }
        up[change[c]] ^= 1;
        if (way >= FRESH && up[change[c]]) sum.wire += 2, sum.radio += 2;
        if (way == FRESH) {
            distances(d);
            for (int v = 0; v < n; v++) if (d[v] != h[v]) sum.wire += open_(v), sum.radio++;
            memcpy(h, d, sizeof h);
        }
    }
    return sum;
}

/* Part B. A queue for each way of each link. */
enum { TURN, DRAWN, ONE, SHORT, RULES, UNITS = 20000, ROOM = 1 << 19 };
static const char *const rule[RULES] = {"switches", "random", "one-path", "shortest"};
typedef struct { int next, born, ideal; } packet;
static packet all[ROOM];
static int spare, head_[LINKS][2], tail_[LINKS][2], length[LINKS][2];

static int side(int v, int l) { return end_[l][1] == v; } /* which way out of v */
static void enter(int v, int i, int how, int *point, const int *d) {
    int pick = -1;
    if (how == DRAWN) {
        int count = 0;
        for (int k = 0; k < degree[v]; k++) if (up[by[v][k]] && d[to[v][k]] < d[v] && draw() % ++count == 0) pick = k;
    } else if (how == ONE) {
        for (int k = 0; k < degree[v] && pick < 0; k++) if (up[by[v][k]] && d[to[v][k]] < d[v]) pick = k;
    } else {
        int least = 1 << 30;
        for (int j = 1; j <= degree[v]; j++) {
            int k = (point[v] + j) % degree[v], l = by[v][k];
            if (!up[l] || d[to[v][k]] >= d[v]) continue;
            int wait = how == TURN ? 0 : length[l][side(v, l)];
            if (wait < least) least = wait, pick = k;
        }
        point[v] = pick;
    }
    int l = by[v][pick], s = side(v, l);
    all[i].next = -1;
    if (length[l][s]++) all[tail_[l][s]].next = i; else head_[l][s] = i;
    tail_[l][s] = i;
}
/* The load of the busiest way of a link, for one packet from a drawn node, every split even. */
static double busiest(const int *d) {
    double at[NODES], most = 0;
    int order[NODES], m = 0;
    for (int far = n - 1; far > 0; far--) for (int v = 0; v < n; v++) if (d[v] == far) order[m++] = v;
    for (int v = 0; v < n; v++) at[v] = v == goal ? 0 : 1. / (n - 1);
    for (int i = 0; i < m; i++) {
        int v = order[i], ways = 0;
        for (int k = 0; k < degree[v]; k++) ways += up[by[v][k]] && d[to[v][k]] < d[v];
        for (int k = 0; k < degree[v]; k++) if (up[by[v][k]] && d[to[v][k]] < d[v]) at[to[v][k]] += at[v] / ways;
        most = fmax(most, at[v] / ways);
    }
    return most;
}
static double wait_(int how, int every, double rate, uint64_t starts, long *done) {
    int point[NODES] = {0}, d[NODES], born = 0, c = 0;
    static int landed[LINKS * 2][2];
    uint64_t from = starts, coins = starts ^ 0x5555;
    double sum = 0;
    *done = 0, spare = -1;
    memcpy(up, first, sizeof up), memset(length, 0, sizeof length);
    distances(d);
    for (int t = 0; t < UNITS; t++) {
        seed = coins;
        if (t && t % every == 0) {
            int l = change[c++];
            up[l] ^= 1;
            distances(d);
            if (!up[l]) for (int s = 0; s < 2; s++) {
                int i = head_[l][s], count = length[l][s];
                length[l][s] = 0;
                while (count--) { int next = all[i].next; enter(end_[l][s], i, how, point, d); i = next; }
            }
        }
        coins = seed, seed = from;
        int fresh = 0, start[64];
        for (double p = exp(-rate), q = unit(); q > p && fresh < 64; q *= unit()) { do start[fresh] = draw() % n; while (start[fresh] == goal); fresh++; }
        from = seed, seed = coins;
        for (int k = 0; k < fresh; k++) {
            int i = spare;
            if (i >= 0) spare = all[i].next; else if ((i = born++) == ROOM) { fprintf(stderr, "no room\n"); exit(1); }
            all[i].born = t, all[i].ideal = 0;
            enter(start[k], i, how, point, d);
        }
        int moved = 0;
        for (int l = 0; l < links; l++) for (int s = 0; s < 2; s++) if (length[l][s]) {
            int i = head_[l][s];
            head_[l][s] = all[i].next, length[l][s]--;
            landed[moved][0] = end_[l][!s], landed[moved++][1] = i;
        }
        for (int m = 0; m < moved; m++) {
            int v = landed[m][0], i = landed[m][1];
            all[i].ideal++;
            if (v == goal) { sum += t + 1 - all[i].born - all[i].ideal, ++*done, all[i].next = spare, spare = i; }
            else enter(v, i, how, point, d);
        }
        coins = seed;
    }
    return *done ? sum / *done : 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "dump")) {
        n = 16;
        for (int s = 0; s < 20; s++) {
            hub = s & 1, make(s, 60);
            int K = 1 + s % 3;
            printf("%d %d %d links", n, goal, K);
            for (int l = 0; l < links; l++) printf(" %d,%d,%d", end_[l][0], end_[l][1], first[l]);
            printf(" changes");
            for (int c = 0; c < 60; c++) printf(" %d", change[c]);
            printf(" starts");
            seed = 77 + s;
            for (int p = 0; p < 60 * K; p++) { int v; do v = draw() % n; while (v == goal); printf(" %d", v); }
            printf(" costs");
            for (int w = 0; w < WAYS; w++) if (w != RANDOM) { cost x = carry(w, K, 60, 77 + s); printf(" %.0f %.0f %.0f", x.hops, x.wire, x.radio); }
            putchar('\n');
        }
        return 0;
    }
    if (argc != 5) return 2;
    hub = !strcmp(argv[2], "hub"), n = atoi(argv[3]);
    if (n < 8 || n > NODES) return 2;
    int s = atoi(argv[4]);
    if (!strcmp(argv[1], "cost")) {
        make(s, CHANGES);
        for (int K = 1; K <= 64; K *= 4) for (int w = 0; w < WAYS; w++) {
            cost x = carry(w, K, CHANGES, 1234567 + s);
            double p = (double)K * CHANGES;
            printf("%d/%s %.4f %.4f %.4f\n", K, name[w], x.hops / p, (x.hops + x.wire) / p, (x.hops + x.radio) / p);
        }
    } else if (!strcmp(argv[1], "load")) {
        for (int every = 1; every <= 256; every *= 16) {
            int changes = (UNITS - 1) / every, d[NODES];
            make(s, changes);
            double load = 0;
            int looks = 0;
            for (int c = 0; c <= changes; c++) {
                if (c % (1 + changes / 200) == 0) distances(d), load += busiest(d), looks++;
                if (c < changes) up[change[c]] ^= 1;
            }
            double rate = .7 / (load / looks);
            for (int how = 0; how < RULES; how++) {
                long done;
                double w = wait_(how, every, rate, 7654321 + s, &done);
                printf("%d/%s %.4f %ld %.4f\n", every, rule[how], w, done, rate);
            }
        }
    } else return 2;
    return 0;
}
