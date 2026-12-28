# A product that almost fits in a cube of bits

**27 December 2026 · [Why 23?](xi_locate.md) · [Back to the four readings](xi_bridge.md) · [Code](../experiments/xi/lcm.py) · [Results](../experiments/xi/out-lcm.txt)**

Let $L(y)$ be the least common multiple of the positive integers up to $y$, with the empty value 1. For each positive integer $N$ make a row of $N+1$ integers:

$$
A_j=\frac{L(2N^3/j)}{L(N^3/j)},\qquad j=N,N+1,\ldots,2N .
$$

Each division is exact. Multiply the **last** $N$ entries to get $P_N$, or the **first** $N$ to get $P'_N$. At $N=2$ the row is $70,30,6$: we get $180<256<2100$.

Here is our new arithmetic target:

$$
\boxed{P_N < 2^{N^3}.}
$$

That asks whether the last product fits in $N^3$ binary digits. At $N=1000$ it fits with **439,286 digits to spare**. Moving the product one place to the left takes it **283,584 digits over**. We certified $P_N<2^{N^3}<P'_N$ for every $2\le N\le1000$.

## How often is enough?

The following are hand arguments. We use classical results on primes and exponential sums. The [separate application of a recent volume theorem](xi_bridge.md#what-an-external-theorem-buys) is optional.

* We can prove **arbitrarily long runs** of such straddles without assuming RH. Every sufficiently large interval $[M,M\sqrt{\log M}]$ contains a run of at least $\lfloor\exp(c_0\sqrt{\log M})\rfloor$ consecutive successes for some constant $c_0>0$.
* If the right product fits for **all sufficiently large** $N$, then $23V>E$ at arbitrarily late rounds. Conversely, if 23 keeps winning, **both** products are eventually on the indicated sides.
* It even suffices for the right product to fit **once in every** $[M,M+M^{1-\delta}]$ for some fixed $0<\delta<1$ and all sufficiently large $M$. For instance, just proving the bound eventually at the hundredth powers would do.

The difference is between **how long wins can last** and **how long losses can last**. The product can swing in both directions. The [four-reading test](xi_locate.md) cancels that swing. **We have no independent proof of the short-interval assertion.**

The proof below identifies the bias from moving one position, gives its exact margin under RH and proves the two interval statements. The [companion calculation](xi_bridge.md) explains how an upper bound on these products controls the four integer readings directly.

**Follow-up:** [How long can the losing streaks be?](xi_gaps.md) improves the guaranteed runs even along the hundredth powers. Counting unused bits as well as excess bits gives a test that only needs to pass on arbitrarily late blocks.

## What divisibility gives

The closest familiar benchmark for $P_N^2$ is the central binomial coefficient $C_N=\binom{2N^3}{N^3}$. It lies between $4^{N^3}/(2N^3+1)$ and $4^{N^3}$ by the binomial theorem. Our [checks](../experiments/xi/out-lcm.txt) give $P_N^2<C_N$ throughout $4\le N\le1000$; at 2 and 3 the comparison goes the other way. The difference between the two benchmarks is only $O(\log N)$ bits, so the eventual comparison is again equivalent to RH by the margin below.

**Can we make the smaller integer divide the larger?** For every $N\ge8$ this is impossible. Bertrand's postulate gives a prime $N^2/2<p\le N^2$ (apply it to $\lceil N^2/2\rceil$). It occurs in $A_{2N}$ and hence at least twice in $P_N^2$. But $p^2>2N^3$, so the factorial formula gives at most one copy in $C_N$. In the other direction, a prime between $N^3$ and $2N^3$ occurs in $C_N$ and is too large for any row entry.

More generally the gcd of $P_N$ with **any** product of $o(N)$ ordinary binomial coefficients of polynomially bounded top indices has only $o(N^3)$ bits. There are $O(N^2/\log N)$ candidate primes. In a binomial coefficient of top index $b$ each prime power at most $b$ contributes at most one carry, so a single prime contributes at most $\log b$ to its log. Sum over the candidate primes and factors. Yet $\log P_N\sim N^3\log2$ by the prime number theorem in each row, uniformly as $N^3/j\ge N^2/2$.

**One bound per entry.** For $Y=\lfloor2N^3/j\rfloor$, $A_j$ divides $Y!/\lfloor Y/2\rfloor!^2$. Indeed each prime power in $(Y/2,Y]$ contributes 1 to the valuation at its prime, and all other contributions are nonnegative. Stirling's formula gives $Y+O(\log Y)$ bits. Adding these costs gives

$$
\log_2 P_N\le (2\log2)N^3+O(N^2).
$$

That spends about **38.6% too many bits**. Even choosing a different split in $\binom{Y}{a}$ and allowing a polynomial multiplier cannot reduce the leading cost in this particular argument. Take $a\le Y/2$ by symmetry. Every prime in $(Y/2,Y-a]$ divides $A_j$ and misses the binomial. If $a\le(1/2-\epsilon)Y$ along a sequence, these missing primes have log product at least $(\epsilon+o(1))Y$ by the prime number theorem. No polynomial multiplier covers them. Thus $a/Y\to1/2$, still costing $Y+o(Y)$ bits. This obstruction concerns separate divisibility with the specified top indices.

**Follow-up:** [Sharing prime factors across entries](xi_lmm_synth.md) saves some of that overhead. We proved a lower bound for joint products and constructed a signed factorial quotient that removes the full fixed percentage loss.

## The prime powers counted by a row

Write $c=\log 2$, $x=N^2$ and $\psi(y)=\log L(y)=\sum_{r\le y}\Lambda(r)$, where $\Lambda(p^a)=\log p$ for $a\ge1$ and other weights vanish. Use the tent function

$$
T(v)=\begin{cases}
2v-1&1/2\le v\le1,\\
2-v&1<v\le2,\\
0&\text{otherwise},
\end{cases}
\quad S(x)=\sum_r\Lambda(r)T(x/r),\qquad
D(t)=e^{-t/2}\big(S(e^t)-c e^t\big).
$$

Each $r$ contributes once for every integer $j$ in $(N,2N]\cap(N^3/r,2N^3/r]$. The length is $NT(x/r)$. For $x/2<r\le x$ the count exceeds the length by $\{N^3/r\}$, and for $x<r\le2x$ it falls short by $\{2N^3/r\}$. Braces denote fractional parts. Hence exactly

$$
\log P_N=N S(x)+\sum_{x/2<r\le x}\Lambda(r)\{N^3/r\}
                 -\sum_{x<r\le2x}\Lambda(r)\{2N^3/r\}. \tag{1}
$$

**Coarse version.** The two rounding sums cost $O(x)$ in total by Chebyshev's bound. This alone suffices for the implication from an eventual upper bound to the four readings. The sharper version explains the choice of endpoint:

$$
\begin{aligned}
\frac{\log P_N-cN^3}{N^2}&=D(2\log N)-\tfrac14+o(1),\\
\frac{\log P'_N-cN^3}{N^2}&=D(2\log N)+\tfrac14+o(1).
\end{aligned} \tag{2}
$$

Indeed the two fractional parts have weighted means tending to $1/2$ by the argument below. By the prime number theorem their total weights are asymptotic to $x/2$ and $x$. This gives $x/4-x/2=-x/4$. Replacing the last term by the first adds exactly $\psi(2x)-2\psi(x)+\psi(x/2)=x/2+o(x)$.

### Why the rounding averages to a half

Here are details so the small bias in (2) does not depend on a random-rounding assumption. Fix $0<a<b$ and a nonzero integer $h$. For $X=N^2$ we claim

$$
\sum_{aX<r\le bX}\Lambda(r)e(hX^{3/2}/r)=o(X),\qquad e(y)=\exp(2\pi i y).
$$

The claim for every such $h$ and the prime number theorem give uniform distribution modulo 1 with these positive weights by Weyl's criterion. Approximation from above and below applies also to the fractional part, whose only discontinuity modulo 1 has measure zero. Use $h$ and $2h$ for the two intervals in (1).

Use the classical van der Corput second derivative bound: on any subinterval of a range of length $R$, if $|f''|\asymp\lambda>0$ then $\sum e(f(n))\ll R\sqrt\lambda+1/\sqrt\lambda$. Constants below may depend on $a,b,h$. Write $U=X^{1/8}$, split the Möbius function $\mu$ and $\Lambda$ at $U$ into parts $\le U$ and $>U$, and let $*$ denote Dirichlet convolution. Vaughan's identity here is just

$$
\Lambda=\mu_{\le U}*\log-\mu_{\le U}*\mathbf1*\Lambda_{\le U}
             +\Lambda_{\le U}+(\mu_{>U}*\mathbf1)*\Lambda_{>U}.
$$

It follows by using $\log=\mathbf1*\Lambda$ and the fact that $\mu*\mathbf1$ is the convolution identity. The third term has no support in the interval eventually.

* In the first two terms fix the product $m\le U^2$ of the short factors. Its coefficient costs at most $1+\log m$ by $\sum_{d\mid m}\Lambda(d)=\log m$. For the free variable $l\asymp X/m=R$, the second derivative has size $\asymp\sqrt X/R^2$. Allowing also a logarithm by partial summation, the total is
  $O(\log^2 X\sum_{m\le U^2}(X^{1/4}+X^{3/4}/m))=o(X)$.
* Split the last term into dyadic rectangles $m\asymp A$, $l\asymp B$ with $AB\asymp X$, interchanging variables so $A\ge B\gg U$. Both coefficients are $O_\epsilon(X^\epsilon)$ by the elementary divisor bound. Apply Cauchy–Schwarz in $m$ and expand the square in $l$. For $l\ne l'$ with $d=|l-l'|$, the phase difference has second derivative in $m$ of size $\asymp \sqrt X\,d/(BA^2)$. The two product restrictions leave an interval. The inner sum divided by $A$ is
  $O(X^{1/4}/A+X^{-1/4}\sqrt{B/d})$.
  Averaging over pairs costs $O(X^{-1/4})$ since $A\gg\sqrt X$ and $\sum_{d\le 2B}\sqrt{B/d}=O(B)$. Diagonal pairs cost $O(1/B)$. The squared rectangle sum is therefore $O_\epsilon(X^{2+4\epsilon}(1/B+X^{-1/4}))$. Choose $\epsilon=1/100$ and sum over $O(\log^2 X)$ rectangles.

This proves the claim. No estimate for zeros off the critical line enters (2).

## Why the quarter is enough on RH

The Mellin transform and the exact formula for $x\ge2$ are

$$
H(s)=\int_0^\infty T(v)v^{-s}\frac{dv}{v}
 =\frac{3-2^s-2^{1-s}}{s(1-s)},\qquad
S(x)=cx-\sum_\rho H(\rho)x^\rho-\sum_{j\ge1}H(-2j)x^{-2j}. \tag{3}
$$

The singularities at 0 and 1 are removable. In the open critical strip $H$ has **no zeros**: $2^s+2/2^s=3$ requires $2^s=1$ or 2. The sum over nontrivial zeros includes multiplicities and both signs of the height.

For details, put $R(y)=\sum_{r\le y}(y/r-1)\Lambda(r)$. For $y\ge1$,

$$
R(y)=y(\log y-1-\gamma)+\log(2\pi)
   +\sum_\rho\frac{y^\rho}{\rho(1-\rho)}
   -\sum_{j\ge1}\frac{y^{-2j}}{2j(2j+1)}. \tag{4}
$$

This is the integrated von Mangoldt explicit formula. Integrate $(-\zeta'/\zeta)(s)y^s/[s(s-1)]$ on $\operatorname{Re}s=2$ with measure $ds/(2\pi i)$. The two simple kernel poles give the ramp on each Dirichlet term. Moving left gives the double pole at 1, the constant at 0 and the indicated zero residues. For a fixed left edge $-2J-1$, take horizontal edges at heights tending to infinity a distance $\gg1/\log |t|$ from zero ordinates. The classical unit-interval zero count $O(\log |t|)$ and the local partial fraction formula for $\zeta'/\zeta$ give $O_J(\log^2 |t|)$ there. On the left edge the functional equation gives $O(\log(2+J+|t|))$, so the remaining integral is $O(y^{-2J-1}\log(2+J)/J)$ even at $y=1$. Both zero sums converge absolutely. Finally $S(x)=R(2x)-3R(x)+2R(x/2)$ gives (3).

On RH each $H(\rho)=(3-2\sqrt2\cos(c\operatorname{Im}\rho))/|\rho|^2$ is positive. We can add all these weights exactly. At $y=1,2$, $R(y)=0$. The trivial sums in (4) there are $1-c$ and $1+c-\tfrac32\log3$, by the series for $\log$ and $\operatorname{atanh}$. Use $\rho\leftrightarrow1-\rho$ to obtain

$$
\sum_\rho H(\rho)
=3\sum_\rho\frac1{\rho(1-\rho)}
 -2\sum_\rho\frac{2^\rho}{\rho(1-\rho)}
=\log\frac{27}{4\pi}-\gamma=0.1875969541335\ldots .
$$

The evaluation itself does not need RH. It is the bound by the sum that needs the positive weights and $|x^{\rho-1/2}|=1$. Thus $|D(\log x)|\le0.187597+O(x^{-5/2})$ under RH as $x\to\infty$. The gap to $1/4$ exceeds $0.0624$. Equation (2) now proves both strict inequalities eventually. The argument gives no explicit starting index.

## Why some straddles are guaranteed

We need a positive weighted average of $D$ that tends to zero. [A factorial identity](xi_bridge.md#a-positive-average-from-integer-division) suffices for an unbounded sequence. A faster decaying weight gives the stated interval length.

Take $f(v)=(2z^2-3z)e^{-z}$ with $z=\pi v^2$, and

$$
b(t)=e^{-t/2}\sum_{n\ge1}f(ne^{-t}).
$$

With Fourier kernel $e(-v\xi)$ this $f$ is its own transform, by twice and four times differentiating the Gaussian transform. In particular $\int_0^\infty f=0$. Poisson summation and $f(0)=0$ give $b(t)=b(-t)$. All terms are positive for $t\le0$, hence $b>0$ everywhere and $b(t)\ll\exp(-2e^{2|t|})$. This is the classical theta kernel for ξ up to normalization.

Write

$$
d\nu(u)=\sum_r\frac{\Lambda(r)}{\sqrt r}\delta_{\log r}(du)-e^{u/2}du,
\qquad K(u)=e^{-u/2}T(e^u).
$$

Here $\delta_v$ denotes a unit mass at $v$, and $*$ now denotes ordinary convolution on the real line. We have $D=K*\nu$ by $H(1)=c$. With $y=e^t$, the divisor identity gives

$$
(b*\nu)(t)=y^{-1/2}\sum_{m\ge1} f(m/y)\log m
           -y^{1/2}\int_{\mathbb R}e^{-u/2}b(u)\,du .
$$

The integral equals $\int_0^\infty f(v)\log v\,dv$: first replace $1/2$ in the exponent by $s-1/2$ for $s>1$. Termwise integration gives $\zeta(s)\int_0^\infty f(v)v^{s-1}dv$. Let $s\downarrow1$ and use the zero integral of $f$. Comparing the sum to its integral now gives $O((1+t)e^{-t/2})$ as $t\to\infty$, since the total variation of $f(v)\log(yv)$ is $O(1+\log y)$. All convolutions converge absolutely. In particular $(b*D)(t)\to0$ by the compact support of $K$.

Center the interval $[2\log M,2\log M+\log\log M]$ at $t$ and put $d=\tfrac12\log\log M$. Outside it, $|D(u)|\ll e^{u/2}$ by Chebyshev's estimate, so the absolute contribution to $(b*D)(t)$ is

$$
\ll e^{t/2}\int_{|v|>d}b(v)e^{-v/2}\,dv
\ll M(\log M)^{1/4}e^{-2\log M}=o(1).
$$

Consequently the minimum of $|D|$ on that interval tends to zero: continuity would otherwise give one sign throughout and the positive weight inside has mass bounded below. We can move to the nearest $2\log N$ inside the interval at cost $o(1)$. Indeed $S(x)=cx+o(x)$ and, away from the corners,

$$
S'(x)=2\sum_{x<r\le2x}\frac{\Lambda(r)}r-
           \sum_{x/2<r\le x}\frac{\Lambda(r)}r=c+o(1)
$$

by the prime number theorem and partial summation. Thus $D'(u)=o(e^{u/2})$ on the smooth pieces, while the local spacing is $O(e^{-u/2})$. This proves

$$
\min_{M\le N\le M\sqrt{\log M}}|D(2\log N)|\longrightarrow0 .
$$

Apply (2) to get both strict inequalities at the same index. The same spacing estimate applies to any fixed number of its neighbors. This already gives arbitrarily long runs.

For a rate, use the classical de la Vallée Poussin prime number theorem $\psi(x)=x+O(x\exp(-a\sqrt{\log x}))$ for some $a>0$. Partial summation on $[x/2,2x]$ now gives both $S(x)/x-c$ and $S'(x)-c$ of size $O(\exp(-a'\sqrt{\log x}))$ for any fixed $0<a'<a$, off the corners for the derivative. Integrating the resulting bound for $D'$ over a step from $2\log N$ to $2\log(N+1)$ gives a change $O(\exp(-a'\sqrt{2\log N}))$. From the selected index take $\lfloor\exp(c_0\sqrt{\log M})\rfloor$ consecutive indices in whichever direction has more room, with $0<c_0<a'$. The total change is $o(1)$. The errors in (2) are uniformly $o(1)$ for $N\ge M$, so both inequalities hold throughout this run. No step here assumes RH.

## Why much sparser checking would suffice

Suppose that in every sufficiently late $[M,M+M^{1-\delta}]$ we can find one $N$ with $\log P_N\le cN^3+O(N^2)$, with a uniform constant. By (1), $D(2\log N)$ is bounded above at each such point. Let $\alpha=\sup_\rho(\operatorname{Re}\rho-1/2)\ge0$. Even if the supremum is never attained, (3) gives, for $t\ge2$ and $0<|v|\le1/2$,

$$
|D(t+v)-D(t)|\ll e^{\alpha t}|v|\log^2(2/|v|).
$$

Indeed each nontrivial zero costs $O(e^{\alpha t}\min(1,|\rho v|)/(1+|\rho|^2))$. Split the sum at $1/|v|$ and use the unit-interval count; the trivial sum has bounded derivative here. Take $M=\lceil e^{t/2}\rceil$. The sample is within $O(e^{-\delta t/2})$ in the logarithmic coordinate. Therefore

$$
D(t)\le C\big(1+(1+t)^2 e^{(\alpha-\delta/2)t}\big).
$$

Set $\lambda=\max(0,\alpha-\delta/2)$. Positivity of $b$, the boundedness of $b*D$ for $t\ge2$, and the fast decay of $b$ now bound
$\int_{t-1}^{t+1}|D(u)|du\ll (1+t)^2e^{\lambda t}$. In detail, integrate $|D|=2\max(D,0)-D$ against $b(t-u)$ and use its positive minimum on $[-1,1]$.

For $\operatorname{Re}s>1$, termwise integration and $S(x)=0$ for $x\le1$ give

$$
\int_0^\infty D(t)e^{-(s-1/2)t}\,dt
=H(s)\frac{-\zeta'(s)}{\zeta(s)}-\frac{c}{s-1}.
$$

The left side is holomorphic for $\operatorname{Re}s>1/2+\lambda$ by the integral bound. Every zero strictly there would give a pole on the right, since $H$ is nonzero in the strip. This forces $\alpha\le\lambda$, impossible for $\alpha>0$. Reflection proves RH, hence [23 wins from round 7](xi_locate.md#why-a-single-loss-from-round-7-onward-would-matter). The hundredth-power example follows since their gaps are $O(M^{99/100})$, so we can take $\delta=1/200$.

Equivalently, a counterexample to RH would require **arbitrarily late runs of failures of length at least $M^{1-\delta}$ starting near $M$**, for every fixed $\delta>0$ small enough. The wide-interval result permits runs this long.

### A model where long winning runs coexist with longer losses

Take just a quartet with right-hand zero $\rho=0.6+24i$ in the nontrivial zero sum of (3). Its contribution at the squares is

$$
-2|H(\rho)|N^{1/5}\cos(48\log N+\arg H(\rho))+O(N^{-1/5}).
$$

At each large real root $N_0$ of the cosine, its derivative with respect to $N$ is $O(1/N_0)$ nearby. So on a stretch of length $\epsilon N_0^{4/5}$ centered there, the displayed contribution stays below $1/8$ in absolute value for small enough fixed $\epsilon$. The model comparisons with the two quarter offsets would both pass throughout that stretch. In the middle of a negative cosine lobe, the contribution exceeds $1/4$ on a stretch of length proportional to $N_0$, defeating the right comparison. Meanwhile 23 eventually loses in the corresponding four-reading model. This is a model of the oscillating term and bias, not a construction of alternative LCMs.

## Checks, credit and reproduction

The [program](../experiments/xi/lcm.py) constructs the products directly through 32. Through 1000 it sieves every prime power up to two million. For each it encloses $\log_2 p$ with Arb and rounds down on a grid of $2^{-96}$, treating 2 exactly. Each positive row sum loses at most $2N^2$ grid units. Prefix sums use integers; the two product comparisons include all $N$ row errors. The tent is checked using a second prefix for $\Lambda(r)/r$. The printed gaps are rounded; the tests compare intervals.

With positive weights multiplied by $1+\cos(2\log r)/(2r^{1/4})$ before summation, the right inequality fails 45 times through 100. These are altered sums. In [planted-zero models](xi_locate.md#checks-and-controls), the changes in (3) attain both signs while the ratio exceeds 23. In the tied model the larger real part controls the tent's long-term growth; the four readings select the lower of the two heights. The controls do not describe actual exceptions.

Related work: Alexandre Dumas's [LCM inequalities](https://doi.org/10.5281/zenodo.24447003) also exploit square sampling and zeros with absolutely summable weights. Those products use consecutive LCMs up to a cutoff. Here the indices are reciprocal, and rounding them accounts for the two quarter terms. The [two-interval comparison](https://doi.org/10.5281/zenodo.25415108) motivated the tent. We make no priority claim.

```sh
mkdir -p build
uv run --no-project experiments/xi/lcm.py > build/xi-lcm.txt
uv run --no-project experiments/xi/lcm.py --bits 512 --places 160 > build/xi-lcm-high.txt
cmp build/xi-lcm.txt build/xi-lcm-high.txt
cmp build/xi-lcm.txt experiments/xi/out-lcm.txt
```
