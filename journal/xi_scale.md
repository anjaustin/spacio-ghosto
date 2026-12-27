# How close to one is the integer test?

**27 December 2026 · [The integer](xi_integers.md) · [Direct calculation](../experiments/xi/enclose.py) · [Using a finite zero count](../experiments/xi/scale.py) · [Reproduce](#reproduce)**

There is no finite number of positive rounds that we know would prove RH. But there is a useful numerical target. The [integer test](xi_integers.md) has a natural scale $Q_k^2$. Write

$$
A_k=J_k/Q_k^2,\qquad D_k=A_k-1.
$$

* On RH, $A_k$ **tends to 1**. The first zeta zero determines an exact rate of approach, allowing for oscillations.
* If any zero is misplaced, $A_k$ **tends to minus infinity**. Even proving that $A_k$ stays above some fixed negative number at arbitrarily late rounds would suffice.

Our method still leaves open which case holds. We worked on two ways to measure the difference from 1. One bounds the rounding errors of an integer recurrence. The other uses the first zero and a published theorem about zeros through a finite height. They agree where we compared them.

**Follow-up:** [Why 23 is the cutoff for four readings](xi_locate.md) uses one additional reading to recover the location of the dominant zero in the limit.

**Results.** The [direct calculation](../experiments/xi/out-enclose.txt) certifies $J_k>0$ for rounds 4–13. The [finite-height calculation](../experiments/xi/out-scale.txt) determines which side of 1 the scaled answer falls on at rounds 11–95. In all three overlapping rounds the two methods agree on the sign of $D_k$ and the two consecutive powers of two that bracket its magnitude.

| Round | Terms $L$ | Bits in the original $Q_k$ | Fractional bits used | Certified range for $D_k$ |
|---:|---:|---:|---:|---:|
| 8 | 158 | 388,086 | 858 | $(2^{-108},2^{-107})$ |
| 11 | 1,060 | 18,733,426 | 4,472 | $(-2^{-146},-2^{-147})$ |
| 12 | 2,086 | 72,866,596 | 8,578 | $(-2^{-159},-2^{-160})$ |
| 13 | 4,136 | 287,868,977 | 16,780 | $(-2^{-171},-2^{-172})$ |

The denominator lengths come from the explicit formula for $Q_k$ alone. We did not construct the full numerators past round 8. A negative $D_k$ here means the scaled answer is just below 1; all the $J_k$ in the table are positive.

## Measuring the integer without writing it out

The original program computes the numerators and denominator exactly. At round 8 the denominator already has 388,086 bits. We can instead do the recurrence with 858 fractional bits at that round and prove an error bound for the final answer.

Notation follows the [exact calculation](xi_integers.md#the-exact-calculation): $n=2^k$, $h=4k+2$, $m=n+h+1$, $L=\lceil m/2\rceil+12$, $B=2^{3L}$. Use $S=2^p$ as the working scale. With $g$ guard bits the new program uses

$$
p=2(n+1)+h+6\operatorname{bitlength}(m)+g .
$$

The direct checks use $g=256$. The bit count describes the fixed-point scale. Intermediate products can be larger. The code takes no prime, zero or ζ values as input.

### Same integer inputs

The [program](../experiments/xi/enclose.py) computes the same weights by signed tails of the absolute coefficients of $T_L(1-2x)$. The absolute coefficients start at 1 and their ratio from $i$ to $i+1$ is $2(L^2-i^2)/((i+1)(2i+1))$, by the [Chebyshev formula](https://doi.org/10.1080/10586458.2000.10504632). Their sum is $T_L(3)$.

For the rational series $H(t)$ in the exponents, evaluate by Horner's rule at scale $2^{40}B$, rounding down after each multiplication and in each coefficient. The error in the inner sum is at most $2/(1-t^2)$ units. Multiplying by $t\le1/3$ and rounding once more costs less than two units in total. If the resulting two bounds for $b_r$ disagree, the code uses the original exact fraction. This changes only the cost of obtaining the inputs.

### One error bound for the whole recurrence

For each of the numerator and denominator lists, let

$$
F(z)=\frac{\sum_r W_r e^{b_r z/B}}{\sum_r W_r}
=1+\sum_{j\ge1} f_j z^j,\qquad
u_j=j[z^j]\log F(z).
$$

To approximate $S f_j$, start each term at $\lfloor S |W_r|/\sum W_r\rfloor$. Repeatedly multiply by $b_r/(Bj)$ and round down, restoring the sign of the weight when adding. Denote the sum at step $j$ by $X_j$. Once a term hits zero its rounded values stay zero. Its exact remainder is still included in the error bound.

For $U=\lceil\max b_r/B\rceil$, start $R_0=1$ and use $R_j=1+\lceil U R_{j-1}/j\rceil$. Induction gives $|X_j-S f_j|\le C$, where $C$ is the list length times the largest $R_j$ used. Now set

$$
Y_j=j X_j-\left\lfloor S^{-1}\sum_{i=1}^{j-1} X_iY_{j-i}\right\rfloor .
$$

This corresponds to $F(\log F)'=F'$. The program requires

$$
\sum_{j=1}^m |X_j|\le S,\qquad 2m^2 C\le S,\qquad
\max_{1\le j\le m}|Y_j|\le(m+1)S .
$$

Let $E_j=\max_{1\le i\le j}|Y_i-S u_i|$, with $E_0=0$. In each product use the exact $f_i$ for propagating the old error, and the computed $Y_{j-i}$ for the error in $X_i$. Since $\sum_{i=1}^m|f_i|\le1+mC/S$,

$$
E_j\le(1+mC/S)E_{j-1}+(m+1)^2 C,\qquad
E_m\le2m(m+1)^2 C .
$$

The additive term covers $jC$, the final rounding unit and at most $(j-1)(m+1)C$ from the products. The last bound uses $(1+mC/S)^m\le e^{1/2}<2$.

**Why the coefficient sum is small.** For the denominator $2-e^{b_2 z/B}$ this follows from $b_2/B\le\log 2$. For the numerator, divide the signed Chebyshev coefficients by $T_L(3)$. Their absolute values decrease from at most one. For a moment ignore the rounding of $\log r$. At each degree $j\ge1$ the terms $(\log r)^j/r^2$ are unimodal in $r$, with maximum at most $(j/(2e))^j$. Any alternating partial sum is bounded by that maximum: the indices above any given level form an interval. Partial summation gives the same bound with the decreasing weights.

After division by $j!$ and summation over $j\ge1$ this gives at most $1/e$, since $\log j!\ge j\log j-j+1$. Rounding $\log r$ down by at most $2/B$ adds at most $\sum_{r\le L}(r-e^{b_r/B})/r^2\le 2L/B$ in absolute coefficient sum. The constant coefficient before normalization is above $0.74$ by the first two alternating terms. Thus $\sum_{j\ge1}|f_j|<1/2$ for this list. The program checks the corresponding finite integer bound directly, including rounding.

### Final sign and the cost of cancellation

Subtract the two lists of $Y_j$ from one another as prescribed by the [integer formula](xi_integers.md#what-the-recurrence-computes). Each normalized reading has absolute error at most

$$
\epsilon=\frac{2(3/2)^h 4^{n+1}}{S}\,(E_m^{\rm top}+E_m^{\rm bottom}).
$$

Here $E_m$ can be replaced by its proven upper bound. The program requires $\epsilon<2^{-g}$. For approximate readings $x,y,z$ the error in $1-y^2+xz$ is at most $(|x|+2|y|+|z|+2\epsilon)\epsilon$. All endpoint comparisons are integer operations.

The factor $4^j$ at index $j$ is necessary if all we know is a separate error bound on each input coefficient: $\sum_i\binom ji 3^i=4^j$ and alternating errors attain it. This explains the leading $2n$ bits. One can use a different budget for [coefficients shared across rounds](xi_integers.md#an-obstacle-to-reusing-rounded-coefficients).

The precision rule also works as the round grows. Indeed $R_j\le 2\sum_{i=0}^j U^i/i!\le 2e^U$ by induction, and $U\le1+\log L$ for the top list and $U\le1$ for the bottom. Thus $C_{\rm top}+C_{\rm bottom}\le 2eL^2+4e<6m^2$. This gives $2m^2 C<S$ and

$$
2^g\epsilon < (3/4)^h \frac{24m(m+1)^2m^2}{m^6}<1\qquad(m\ge35).
$$

The moment sums obey the required bound because each individual exponential is rounded toward zero, with at most $mC/S$ extra in the top normalized sum from cancellation. For the bottom list all nonconstant terms have the same sign. The bound on $Y_j$ follows by induction: using $\sum|X_i|\le S$, the recurrence gives $|Y_j|\le jS+1$. This controls the numerical error uniformly. It leaves the signs of the computed centers to be proved for unbounded rounds.

## Why the first zero controls the rate

Use $q_s=(3/2)/(2-s)$, $w_s=1-2q_s$ as in the [three-sign calculation](xi_signs.md#why-zeros-show-up). Let $\rho_1=1/2+i\gamma_1$ be the first upper-half-plane zero. The [interval script](../experiments/xi/scale.py) uses [FLINT's zero isolation and counting routines](https://flintlib.org/doc/acb_dirichlet/index.html#zeros) to check $\gamma_1\in(14,15)$ and that there is exactly one zero below height 20 in the upper half-plane, counting multiplicity. Write $q=q_{\rho_1}=r e^{i\phi}$ and $w=w_{\rho_1}=e^{i\theta}$.

Under RH, the contribution of the first pair to each reading beyond $(-1)^j$ is $4\operatorname{Re}(q^h w^j)$. All the rest is $o(r^h)$:

* The remaining nontrivial zeros contribute at most $(9/40)(1.5/20)^{h-2}$ by the [inverse square bound](xi_signs.md#why-zeros-show-up).
* At each trivial zero, $0<q_s\le3/8$ and $0<w_s\le e^{-2q_s}$. Retain two powers of $q_s$ for summation and maximize $x^{h-2}e^{-2(n-1)x}$ over $x\ge0$. This gives a total bound of $(9/8)((h-2)/(2e(n-1)))^{h-2}$, which decays faster than any geometric sequence in $k$.
* The [integer approximation error](xi_integers.md#propagating-the-error-through-the-cancellations) decays exponentially in $m$, also faster than any geometric sequence in $k$.

If the three readings are $-1+x,1+y,-1+z$, then $D_k=xz-y^2-x-2y-z$. Consequently, writing $t_k=h\phi+n\theta$,

$$
D_k=-4(2+2\cos\theta)\,r^{4k+2}\cos t_k+o(r^{4k+2}).
$$

One cosine could almost vanish. Three consecutive rounds cannot all lose the leading term. Indeed

$$
t_{k+2}-3t_{k+1}+2t_k=-4\phi .
$$

If all three angles were within $\delta$ of $\pi/2$ modulo $\pi$, then $4\phi$ would be within $6\delta$ of a multiple of $\pi$. But $\pi/4<\phi<\pi/2$. Thus at least one cosine has magnitude bounded below by a fixed positive constant. We get the conditional limit

$$
\lim_{k\to\infty}\left(\max_{0\le i\le2}|D_{k+i}|\right)^{1/k}
=r^4=\left(\frac{(3/2)^2}{(3/2)^2+\gamma_1^2}\right)^2
\approx0.000124019038834 .
$$

If RH fails, the [dominant pair calculation](xi_integers.md#one-inequality) instead gives $A_k\to-\infty$ and $\log|A_k|/2^k\to2\log\max_\rho |w_\rho|>0$. These incompatible limits turn the rate into another equivalent formulation. Neither limit is established here for ζ without the corresponding hypothesis.

## What we can certify without assuming RH

For a **finite** range substitute the [Platt–Trudgian theorem](https://arxiv.org/abs/2004.09765) through $T=3\cdot10^{12}$. In the bound for the remaining nontrivial zeros, replace $(1.5/20)^{h-2}$ by the larger of itself and

$$
(1.5/T)^{h-2}\exp(3(n+1)/(2T^2)).
$$

This allows zeros arbitrarily far to the right inside the critical strip above $T$. With the other errors unchanged, intervals separate $D_k$ from zero at every round 11–95. For example,

$$
1.08673444\cdot10^{-372}<D_{95}<1.08673445\cdot10^{-372}.
$$

The exponent $-372$ describes how close the scaled answer is to 1. It carries no probability interpretation. We used the published finite-height result here. The calculation leaves the verified height unchanged.

### A smaller question for round 96

A sufficient condition for $J_{96}>0$ is that **there are no zeros in this rectangle**:

$$
0.91<\operatorname{Re}s<1,\qquad
3\cdot10^{12}<\operatorname{Im}s<3.3\cdot10^{12}.
$$

This would allow zeros closer to the line elsewhere above the verified height. Here is why. At $k=96$ define

$$
g(t,b)=4k\log(t/1.5)-3(b-1/2)(n+1)/t^2 .
$$

For a zero of height at least $t$ and real part at most $b\ge1/2$, $|q_\rho|^{h-2}|w_\rho|^j\le e^{-g(t,b)}$. The two needed gaps are $g(3\cdot10^{12},0.91)>48$ and $g(3.3\cdot10^{12},1)>0.1$. With the rectangle empty, these cover every remaining zero by conjugation. The known zeros through $T$ already satisfy the bound 1 on this product. Thus the total nontrivial contribution is below $9/40$ in each reading. Adding the other errors gives less than $0.229$, so $A_{96}>1-4(0.229)>0$.

The first integer height giving $g(t,1)>0$ is **3,299,983,701,908**. This is a sufficient height for this particular estimate of one round. The script checks the two gaps and the adjacent integers around that crossing. We have **not** established the required empty rectangle independently.

## Reproduce

Run from the repository root. The direct comparison checks all three original fractions through round 8 by integer cross multiplication. The run through 13 can take several minutes. For a shorter standalone check through 12 run `uv run --no-project experiments/xi/enclose.py --compare`; the transcript comparisons below require the full run. The second script uses the direct transcript only to compare the overlapping answers.

```sh
mkdir -p build
uv run --no-project experiments/xi/enclose.py --through 13 --compare > build/xi-enclose.txt
cmp build/xi-enclose.txt experiments/xi/out-enclose.txt
uv run --no-project experiments/xi/scale.py --compare build/xi-enclose.txt > build/xi-scale.txt
cmp build/xi-scale.txt experiments/xi/out-scale.txt
uv run --no-project experiments/xi/scale.py --bits 1024 --compare build/xi-enclose.txt > build/xi-scale-high.txt
cmp build/xi-scale.txt build/xi-scale-high.txt
```

The interval output matched at 512 and 1,024 bits. The analytic estimates are by hand. Neither calculation uses the [external proof replay](xi_proof.md).
