# What would pay for the missing upper bound?

**27 December 2026 · RAW · [Lincoln Manifold Method](https://github.com/anjaustin/lmm/tree/55719c0a2308d1a3f29ca656ed7b6287be33bca2) · [Dependencies](xi_lmm_nodes.md)**

The objective is an independent upper bound strong enough to exclude an off-line zeta zero. The immediate risk is spending another round making the failure easier to recognize while leaving its size uncontrolled.

The [last calculation](xi_streaks.md) ended with 30,895 consecutive passes. A misplaced zero is compatible with that result. The [short-block argument](xi_windows.md) explains how a growing oscillation could force future misses. It supplies no date for the first such streak. The squared variation bound still contains the unknown real-part supremum. Fixing it at one half would assume the conclusion.

There are two existing ways to finish with outside inputs: the [formal proof replay](xi_proof.md) and the [volume comparison](xi_bridge.md#what-an-external-theorem-buys). Keep both separate. The second indicates where an arithmetic inequality can supply something the analytic detection arguments lack. It puts two ranges of frequencies in the same calculation.

An elementary candidate for a joint inequality is already on the table. The [LCM product](xi_lcm.md#what-divisibility-gives) needs about one cube of bits. Bounding each row entry by a central binomial coefficient costs about 1.386 cubes. One large binomial coefficient cannot carry enough copies of the same prime. Between these extremes lies a whole class of possible constructions: choose many binomial coefficients together, letting a carry in any one of them serve any entry. Even their top indices could be chosen after examining the primes.

* Can sharing carries recover the missing 0.386 cubes?
* How much does a very unequal split help? What if its top is much larger than the prime range?
* Can one bound every proposed collection at once without assuming a square-root prime estimate?
* Where does such a bound cease to apply, for example when factors can be divided out?

Keep the original target fixed. A result that rules out an entire construction must state its scope and include an example at the boundary.
