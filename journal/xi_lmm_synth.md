# Can a factorial comparison prove the missing bound?

**27 December 2026 · SYNTHESIZE · [Lincoln Manifold Method](https://github.com/anjaustin/lmm/tree/55719c0a2308d1a3f29ca656ed7b6287be33bca2)**

[Problem brief](xi_lmm_raw.md) · [Dependencies](xi_lmm_nodes.md) · [Sharing prime factors](xi_lmm_reflect.md) · [Removing factors](xi_lmm_signed.md) · [Actual cost and streaks](xi_lmm_mass.md)

**We can eliminate the entire fixed percentage loss. We have no independent proof of RH.** The new construction gives a multiple of the [LCM product](xi_lcm.md) with the correct leading number of bits. We determined how its extra bits depend on the locations of the zeros. The same argument gives a stronger bound on how large both signs of the Liouville tally would have to be if RH fails.

Each of the $N$ entries requires particular prime factors. A binomial coefficient can supply several at once, but it also includes unwanted factors. We let one entry use another entry's spare factors, then tried dividing out the excess from the whole product.

| Method | Asymptotic cost in units of $N^3$ bits |
|---|---:|
| One central binomial per entry, with odd tops adjusted | 1.386294… |
| Pair selected entries and share spare factors | 1.381254… |
| Any joint positive product in the class below | **At least 1.356444…** |
| Our signed factorial quotient | **1** |

The third line covers $N^{1+o(1)}$ binomials with polynomially bounded tops plus an arbitrary multiplier of $o(N^3)$ bits. Choices can depend on all the primes. We proved the lower bound by [pricing each prime according to its size](xi_lmm_reflect.md#pricing-one-carry). The fourth line uses [Möbius inversion and integer rounding](xi_lmm_signed.md#how-to-build-the-multiple). It gives an exact multiple for every $N\ge2$; its limiting cost uses the prime number theorem. These are hand deductions. Neither uses the external volume comparison or the [formal proof replay](xi_proof.md).

## Where the proof stops

The prime number theorem already tells us that the product itself has limiting cost 1. What matters is the difference from $N^3$. We need an upper error of $O_\epsilon(N^{2+\epsilon})$ for every $\epsilon>0$. Even an error of $N^{2.01}$ would leave a gap.

For a balanced factorial quotient, counting factors involves a sum of floors. Our construction bounds a continuous triangular function by that sum. The [best possible exponent](xi_lmm_signed.md#what-is-being-bounded) for the accumulated absolute error in this continuous approximation is

$$
1+2\Theta,\qquad
\Theta=\sup_\rho\operatorname{Re}\rho .
$$

The lower bound applies to every finite balanced choice of real coefficients. The integer construction attains the exponent even after paying the absolute errors from estimating all the factorials. A [separate calculation](xi_lmm_mass.md#from-the-estimates-to-integer-costs) gives the same exponent for the actual extra bits $\log_2(B_N/P_N)$ of this particular multiple. Finding better coefficients alone cannot explain why the exponent of the continuous error should be 2.

**Decision.** Stop optimizing positive products. Keep the signed construction for exact comparisons. In [equation (5)](xi_lmm_signed.md#the-arithmetic-estimate-that-remains) the contribution through $\sqrt X$ already fits the budget, with $X=N^2$. The unpaid part is the integral of the absolute value of a difference of two neighboring Möbius sums above $\sqrt X$. Substituting a bound with exponent $\Theta$ leaves the same dependence as in the [Liouville variation](xi_streaks.md#how-much-can-the-tally-swing).

**Follow-up.** The [frequency estimate](xi_frequencies.md) bounds the accumulated absolute errors outside a list chosen by finite sums. It leaves fewer terms for the actual quotient than for the full variation. The [altered arithmetic](xi_perturb.md) tests why positivity and close agreement with the prime weights alone leave the sizes of those terms open.

## What changed for the square tests

If a zero of multiplicity $m$ has real part $\beta>1/2$, our [two-sided estimate](xi_lmm_mass.md#a-common-estimate-for-three-sums) gives, for each sign of the Liouville tally $A$, at every sufficiently large cutoff,

$$
\frac1X\int_0^X \max(0,\pm A(u))\,du\gg_\rho X^\beta(\log X)^{m-1}.
$$

This removes the previous division by $\log X$ even when we give less weight to the earliest steps. It also gives a direct lower bound for the product of the longest miss streak and the maximum sum of squared swings, without an unspecified loss in the exponent. We still need an independent **upper** bound saving a power in [the longest streak](xi_windows.md#how-often-must-a-pass-break-the-streak).

## What the outside argument still supplies

We traced the [two-band deduction](xi_bridge.md#what-an-external-theorem-buys) back one step. Even the earlier [graph metric inequality at the end of §8.5](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L13549-L13560) suffices, with just two identical integral rows, no change of basis and no limit in the number of copies at the low band. **This paragraph uses that external inequality.** We have not independently proved its scalar case.

Use the notation and contact computations in the linked deduction, with $c=\log2$ and $S(X)=\sum_r\Lambda(r)T(X/r)$. Take $X=N^2$, $N\ge2$, and the power of two $M$ nearest $N$ on a log scale. Over $\mathbb Q(i)$ use the scalar rows $(1),(1)$ and the same shares in each packet: one half, then $M$ copies of $1/(2M)$. In the first packet mark just the half-share on $U=[1,2)$, in the second just the smaller shares on $W=[X,2X)$. The rows span; at each slot at most one is active. All flag weights vanish. The orders are $U,MW$, so

$$
B_h=2c(1+M),\quad \Delta_h=(1+M/X)/2,\qquad
G_h=-\tfrac12\log(1+1/4+4^{-M}) .
$$

The last value follows from the [norm on the single column and its dual](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L12965-L12981). Subtract the two self contacts. By the [scalar rule](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L7719-L7722) the remaining left side counts the prime-power overlaps between the bands. The graph inequality yields, with $w_0=(\log(27/(4\pi))-\gamma)/2$,

$$
\frac{M S(X)}{X}
\le (1+M/X)\big(c(1+M)-G_h\big)+2w_0(1+M^2/X).
$$

The only unbounded term on the right is $cM$. Using $X/M+M\le3N/\sqrt2$ and $-G_h\le\log(3/2)/2$ gives

$$
S(X)\le c(X+1)+2.257\,N.
$$

The [bridge](xi_bridge.md#how-much-can-the-missing-upper-bound-grow) would tolerate even an added $O_\epsilon(N^\epsilon)$ **before** multiplying the graph inequality by $X/M$. Losing a fixed percentage of $cM$ would cost order $X$ after multiplication. The crucial input is the comparison that keeps the entire mixed contact with that leading coefficient. In the source the [local overlap estimate](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L13364-L13382) enters the [summation against the global bound](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L13514-L13552). The contact count alone gives the left side. It supplies no such upper bound.

## Reproduce the checks

From the repository root with `uv`:

```sh
mkdir -p build
uv run --no-project experiments/xi/carries.py > build/xi-carries.txt
uv run --no-project experiments/xi/carries.py --bits 512 > build/xi-carries-high.txt
cmp build/xi-carries.txt build/xi-carries-high.txt
cmp build/xi-carries.txt experiments/xi/out-carries.txt
uv run --no-project experiments/xi/signed_carries.py > build/xi-signed-carries.txt
uv run --no-project experiments/xi/signed_carries.py --bits 512 > build/xi-signed-carries-high.txt
cmp build/xi-signed-carries.txt build/xi-signed-carries-high.txt
cmp build/xi-signed-carries.txt experiments/xi/out-signed-carries.txt
uv run --no-project experiments/xi/mass.py > build/xi-mass.txt
uv run --no-project experiments/xi/mass.py --bits 512 > build/xi-mass-high.txt
cmp build/xi-mass.txt build/xi-mass-high.txt
cmp build/xi-mass.txt experiments/xi/out-mass.txt
```

* [Sharing](../experiments/xi/out-carries.txt): verify the exact products, all integer demands at the listed scales, and the interval bounds on the constants. Reusing one spare 37 twice must fail.
* [Signed quotient](../experiments/xi/out-signed-carries.txt): verify rational cell maxima, balanced exponents, divisibility, and integrals computed in two ways. Matching only the integer demands must allow a negative interval in the control. The transform must vanish at the first zero and remain nonzero at the chosen off-line control point.
* [Both signs](../experiments/xi/out-mass.txt): verify the three alternating divisor identities, the actual quotient error and the positive weight. Alter a prime weight and insert a double zero separately. Check that the unchanged identities distinguish the controls.

The calculations use integers, rationals and Arb at 256 and 512 bits. They exercise the identities and error estimates. The statements about arbitrary scales rest on the proofs above.
