# Which estimates could change the answer?

**27 December 2026 · NODES · [Brief](xi_lmm_raw.md) · [Mathematical analysis](xi_lmm_reflect.md)**

1. **Target.** In the [LCM product](xi_lcm.md#the-prime-powers-counted-by-a-row), $\log_2 P_N\le N^3+O(N^2)$ eventually would suffice. The [bridge](xi_bridge.md#how-much-can-the-missing-upper-bound-grow) even tolerates $O_\epsilon(N^{2+\epsilon})$ for every $\epsilon>0$. Any fixed positive fraction of $N^3$ is too expensive.
2. **Detection.** The [four readings](xi_locate.md), [three prime bands](xi_bands.md), and [streaks](xi_streaks.md) expose the growth caused by a hypothetical zero. A more sensitive detector alone leaves node 1 open.
3. **Rounding.** The [integer-division estimate](xi_budget.md#a-mean-square-bound-from-integer-division) controls a separate error at every scale. It does not bound the main sum of prime weights.
4. **Cancellation.** In [grouping the Liouville walk](xi_liouville.md#why-we-must-keep-the-decreases), the halfway score is already too large. An estimate that discards all subsequent decreases cannot recover the final bound.
5. **Arithmetic input.** The [external comparison](xi_bridge.md#what-an-external-theorem-buys) bounds a mixed term after subtracting two contributions. Direct divisibility has access to a different operation: adding nonnegative prime valuations.
6. **Demand.** With $X=N^2$, primes in $(X/2,2X]$ must occur about $N T(X/p)$ times. The profile $T$ has a corner at $p=X$. Looking only at the total log weight discards the location of the demand.
7. **Supply.** A binomial coefficient contributes one carry or zero at each prime power. A multinomial can be split into binomials. **Tension with 6:** one factor can supply many entries, but each extra prime it supplies outside the required band still costs bits.
8. **Scale.** The prime number theorem controls fixed proportions of $X$. **Tension with 7:** thin intervals, arbitrary choices of the top, and summing over many factors can invalidate an error estimate per factor. A uniform argument must account for the entire collection.
9. **Boundary.** Without any restriction, $\binom p1=p$ can simply copy every prime factor of $P_N$. The number of factors and their sizes matter. A denominator can also remove unwanted prime factors. A claim about positive products needs to survive the first example and explicitly address the second.
10. **Decision.** Compare a uniform lower bound for the cost of joint divisibility with a construction that actually spends less than separate central binomials. Stop using this class for node 1 if the lower bound still exceeds one cube by a fixed proportion.
