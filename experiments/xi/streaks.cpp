// One row per square: m, selected prime (0 if missing), half-drop, tally, variation.
// Run via streaks.py. See journal/xi_streaks.md.
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using i64 = std::int64_t;
using Flags = std::vector<unsigned char>;

// Bit 0 is prime-factor parity. Bit 1 marks nonprimes. The linear sieve
// writes each composite just once, using its least prime factor.
static Flags sieve(int x) {
    Flags flag(x+1);
    flag[1] = 2;
    std::vector<int> primes;
    for (int i = 2; i <= x; ++i) {
        if (!flag[i]) {
            flag[i] = 1;
            if (i <= x/2) primes.push_back(i);
        }
        for (int p : primes) {
            if (i64(p)*i > x) break;
            flag[p*i] = 3-(flag[i]&1);
            if (i%p == 0) break;
        }
    }
    return flag;
}

struct Candidate {
    i64 score = 0;
    int start = 0;
    i64 at(int value) const {
        const i64 d = value-start;
        return score+d*d;
    }
};

// Discrete Li Chao tree. Every two candidates have a linear difference.
// Initially all nodes contain the valid cut at time zero.
class Variation {
    int lo, hi;
    std::vector<Candidate> nodes;

    void add(std::size_t j, int a, int b, Candidate f) {
        const int m = a+(b-a)/2;
        auto& g = nodes[j];
        if (f.at(m) > g.at(m)) std::swap(f, g);
        if (f.at(a) > g.at(a)) add(2*j, a, m, f);
        else if (f.at(b) > g.at(b)) add(2*j+1, m+1, b, f);
    }

public:
    Variation(int a, int b) : lo(a), hi(b), nodes(4ULL*(b-a+1)) {}

    i64 update(int value) {
        i64 best = 0;
        int a = lo, b = hi;
        std::size_t j = 1;
        while (true) {
            best = std::max(best, nodes[j].at(value));
            if (a == b) break;
            const int m = a+(b-a)/2;
            if (value <= m) {
                b = m;
                j *= 2;
            } else {
                a = m+1;
                j = 2*j+1;
            }
        }
        add(1, lo, hi, {best, value});
        return best;
    }
};

static void check_tree() {
    for (int mask = 0; mask < (1<<12); ++mask) {
        Variation tree(-12, 12);
        std::vector<Candidate> cuts{{0, 0}};
        int s = 0;
        for (int i = 0; i < 12; ++i) {
            s += (mask>>i)&1 ? 1 : -1;
            i64 best = 0;
            for (const auto& cut : cuts) best = std::max(best, cut.at(s));
            if (tree.update(s) != best) throw std::logic_error("variation recurrence");
            cuts.push_back({best, s});
        }
    }
}

// Both altered walks keep all prime steps negative. Save the resulting
// step in bit 0, leaving the nonprime bit available for the prime queries.
static std::pair<int,int> prepare(Flags& flag, const std::string& mode) {
    int low = 0, high = 0, s = 0, direction = 1, j = 0;
    int first = 0, last = 0;
    for (int t = 1; t < int(flag.size()); ++t) {
        if (mode != "actual") {
            if (t == (1LL<<(j+1))) ++j;
            const int height = 1<<((3*j)/4);
            if (mode == "slow") direction = s < (j%2 ? -height : height) ? 1 : -1;
            if (flag[t]&2) flag[t] = 2+(direction < 0);
            s += 1-2*(flag[t]&1);
            if (mode == "fast" && direction*s >= height) direction = -direction;
        } else {
            s += 1-2*(flag[t]&1);
            if (t > 1 && s > 0) {
                if (!first) first = t;
                last = t;
            }
            // Tanaka's published checks through 10^9, Tokyo J. Math. 3 (1980).
            if (t == 1000000000 &&
                (first != 906150257 || last != 906488079 || high != 829 || s != -25216))
                throw std::logic_error("Liouville tally through one billion");
        }
        low = std::min(low, s);
        high = std::max(high, s);
    }
    return {low, high};
}

static int choose(int m, const Flags& flag) {
    int b = 0, a = 0;
    for (int j = m; j; j >>= 1) ++b;
    while ((a+1)*(a+1)*(a+1) <= b*b) ++a;
    const int h = m<<a, x = m*m;
    for (int p = std::max(x/2+1, x+1-2*h); p <= x+1-h; ++p)
        if (flag[p] == 1) return p;
    return 0;
}

struct Prefix {
    i64 area = 0, count = 0, sum = 0;
};

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    const int limit = std::stoi(argv[1]);
    const std::string mode = argv[2];
    if (limit < 2 || limit > 32768) return 2;
    if (mode != "actual" && mode != "slow" && mode != "fast") return 2;
    if (mode == "actual") check_tree();
    const int x = limit*limit;
    Flags flag = sieve(x);
    const auto [low, high] = prepare(flag, mode);
    Variation tree(low, high);
    std::vector<int> reset(limit+1), prime(limit+1);
    std::vector<Prefix> before(limit+1);
    std::vector<std::pair<int,int>> queries;
    for (int m = 2; m <= limit; ++m) {
        prime[m] = choose(m, flag);
        if (prime[m]) queries.emplace_back(prime[m]-1, m);
    }
    std::sort(queries.begin(), queries.end());
    std::size_t q = 0;
    Prefix now;
    int value = 0, m = 2;
    for (int t = 1; t <= x; ++t) {
        value += 1-2*(flag[t]&1);
        const i64 score = tree.update(value);
        now.area += value;
        if (flag[t] == 1) {
            ++now.count;
            now.sum += t;
        }
        if (t <= limit) reset[t] = value;
        while (q < queries.size() && queries[q].first == t) {
            before[queries[q].second] = now;
            ++q;
        }
        if (t != m*m) continue;
        const auto& old = before[m];
        const int p = prime[m];
        const i64 drop = p ? now.area-old.area-i64(t+1-p)*reset[m]
                              +(t+1)*(now.count-old.count)-(now.sum-old.sum) : 0;
        std::cout << m << ' ' << p << ' ' << drop << ' ' << value << ' ' << score << '\n';
        ++m;
    }
    if (q != queries.size() || m != limit+1) return 1;
}
