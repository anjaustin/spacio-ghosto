// Integer changes in the grouped square sum, one per prime. Run via merges.py.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using i64 = std::int64_t;
using Wide = __int128;

static std::string decimal(Wide n) {
    if (n < 0) return "-" + decimal(-n);
    std::string s;
    do {
        s.push_back(char('0' + n % 10));
        n /= 10;
    } while (n);
    std::reverse(s.begin(), s.end());
    return s;
}

// Prefix sums on keys 0,...,limit. A key of zero means no large odd power.
struct Fenwick {
    std::vector<i64> tree;
    explicit Fenwick(int limit) : tree(limit + 2) {}
    void add(int key, i64 value) {
        for (int j = key + 1; j < int(tree.size()); j += j & -j)
            tree[j] += value;
    }
    i64 below(int key) const {
        i64 value = 0;
        for (int j = key; j; j -= j & -j) value += tree[j];
        return value;
    }
};

int main(int argc, char **argv) {
    const int k = argc == 2 ? std::atoi(argv[1]) : 0;
    if (k < 1 || k > 9) return 2;
    const int n = 1 << (2*k), x = 4*k*n, y = k*k;
    std::vector<int> first(x + 1), key(x + 1);
    std::vector<signed char> step(x + 1, 1);
    for (int p = 2; p <= x; ++p) {
        if (first[p]) continue;
        for (int i = p; i <= x; i += p)
            if (!first[i]) first[i] = p;
        for (i64 power = p; power <= x; power *= p)
            for (i64 i = power; i <= x; i += power) step[i] *= -1;
    }
    // For an admissible common factor b, first[b] becomes its least prime;
    // zero marks invalid b. Process cofactors before their multiples.
    first[1] = x + 1;
    for (int i = 2; i <= x; ++i) {
        const int p = first[i], j = i/p;
        key[i] = j % p == 0 ? key[j/p] : std::max(key[j], p > y ? p : 0);
        if (p <= y || j % p == 0 || !first[j]) first[i] = 0;
    }

    // Each pair first joins at the largest prime where the labels differ.
    // b is their common product of odd-exponent primes ABOVE that prime.
    // After dividing by b the signs both acquire the same factor lambda(b).
    // For distinct residual keys the larger one gets the whole cross term.
    // Tree entries have magnitude <= x^2. Pair totals can reach x^3.
    std::vector<Wide> change(x + 1);
    Wide grouped = 0;
    for (int b = 1; b <= x; ++b) {
        if (!first[b]) continue;
        const int lo = n/b + 1, hi = x/b, limit = std::min(hi, first[b] - 1);
        int balance = 0;
        Fenwick sums(limit);
        for (int i = lo; i <= hi; ++i) {
            const int p = key[i];
            if (p > limit) continue;
            const i64 weight = x + 1 - b*i;
            if (!p) {
                grouped += (2*balance*step[i] + 1)*weight;
                balance += step[i];
            } else {
                change[p] += Wide(2)*step[i]*weight*sums.below(p);
            }
            sums.add(p, step[i]);
        }
        // Larger key at the earlier time: the later time supplies the weight.
        std::fill(sums.tree.begin(), sums.tree.end(), 0);
        for (int i = hi; i >= lo; --i) {
            const int p = key[i];
            if (p > limit) continue;
            if (p) change[p] += Wide(2)*step[i]*sums.below(p);
            sums.add(p, step[i]*(x + 1 - b*i));
        }
    }
    std::cout << "0 " << decimal(grouped) << '\n';
    for (int p = y + 1; p <= x; ++p)
        if (first[p] == p) std::cout << p << ' ' << decimal(change[p]) << '\n';
}
