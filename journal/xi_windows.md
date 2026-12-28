# Can we check just a short block of powers?

**27 December 2026 · [Why streaks matter](xi_streaks.md) · [Square tests](xi_directions.md) · [Model calculations](../experiments/xi/windows.py) · [Results](../experiments/xi/out-windows.txt)**

The [streak argument](xi_streaks.md) looks all the way back to the beginning. We can restrict it to a short block near a chosen scale. The trade is simple: **check the size of the tally on both sides of zero**. If we care which side, we have a result on a wider block. We adapt the [two-point averages used for the LCM products](xi_gaps.md#isolating-one-zero-on-a-short-interval) to handle poles of arbitrary order.

Let $A(x)=\sum_{n\le x}(-1)^{\Omega(n)}$, counting repeated prime factors. Write $b(n)$ for the number of binary digits and $D_m=2^{\lfloor\sqrt[3]{b(m)^2}\rfloor}$. Fix any positive integer $d$, including $d=1$ or $100$. Check only

$$
j\in I_N=\{N,\ldots,N+\lfloor N/b(b(N))\rfloor\},\qquad m=j^d.
$$

Keep one bit per $j$: does $|A(j^{2d})|\le j^d D_{j^d}$? Let $R_d(N)$ be the longest consecutive run of **no** answers in the block, zero if all pass.

| Assumption | What the argument gives |
|---|---|
| RH | Every sufficiently late block has $R_d(N)=0$. |
| Any exception | For every fixed $0<\delta<1$, every sufficiently late block has $R_d(N)>N^{1-\delta}$. The tally even keeps the same sign throughout such a run. |

For example, at arbitrarily large $N$ it would be enough to find one pass in every stretch of $\lceil N^{0.99}\rceil$ consecutive indices inside the block. The locations can be chosen after inspecting the walk. At $d=100$ the individual endpoints are $j^{200}$; the reduction in the number of observations does not make the underlying sums cheap.

**We have no independent proof of the required pass spacing.** The implication from pass spacing to RH below is a hand deduction. We include a proof of the zero-counting estimate it needs. The reverse implication uses [Soundararajan's conditional estimate](xi_directions.md#which-part-can-be-settled-by-existing-estimates). A separate result for the original prime windows uses a published prime gap bound.

## What we need from a short interval

Let $\Theta$ be the supremum of the real parts of the nontrivial zeta zeros. Suppose $\Theta>1/2$. Take any one zero $\rho$ with $\beta=\operatorname{Re}\rho>1/2$. For $X\to\infty$ and $w\asymp1/\log\log X$ we will prove

$$
\boxed{\int_0^w |A(Xe^u)|\,du\ \ge X^{\beta-o(1)}.} \tag{1}
$$

This lower bound holds on **every** such interval. It allows a multiple zero and arbitrarily close neighbors of other zeros. It also works in any fixed positive width by taking a shorter interval inside it.

### From a large integral to consecutive indices

Take $1/2<\nu<\Theta$ and any small fixed $\kappa>0$. Divide $[0,w]$ into $B=\lceil X^\kappa\rceil$ equal cells. If every cell contains a point where $|A(Xe^u)|\le X^\nu$, then

$$
\int_0^w |A(Xe^u)|\,du
\le wX^\nu+\frac w{\sqrt B}\sqrt{V(\lceil Xe^w\rceil)}
\le w\big(X^\nu+X^{\Theta-\kappa/2+o(1)}\big). \tag{2}
$$

Here $V$ is the [maximum sum of squared swings](xi_streaks.md#how-much-can-the-tally-swing). In each cell go from the small value to a value of maximum magnitude, in either order. The absolute change bounds the excess over $X^\nu$. These changes use disjoint step intervals after taking integer parts, so their squares sum to at most $V$. Use Cauchy–Schwarz and the upper bound on $V$. This also works for either $A_+=\max(A,0)$ or $A_-=\max(-A,0)$ since taking a positive part cannot increase a difference.

Choose a zero with $\beta>\max(\nu,\Theta-\kappa/2)$, possible by the definition of a supremum. Equation (1) contradicts (2). A whole cell has $|A|>X^\nu$, with constant sign since the jumps are of size one.

Now use $X=N^{2d}$ and $w=2d\log(1+\lfloor N/b(b(N))\rfloor/N)$. A cell covers at least $Nw/(2dB)-1$ integer indices $j$, by the change of variables $j=Ne^{u/(2d)}$. Take $2d\kappa<\delta$. This count exceeds $N^{1-\delta}$ eventually, and the threshold $j^dD_{j^d}=X^{1/2+o(1)}$ is smaller than $X^\nu$ throughout. This proves the second row of the table once we have (1).

## How often must a pass break the streak?

For the original [one-merge test](xi_directions.md#the-integer-calculation) let $R(M)$ be the length of the longest miss streak up to $M$. We obtain, without assuming RH,

$$
\boxed{\text{There is a fixed }c>0\text{ such that }R(M)\le(1-c)M
       \text{ for all sufficiently large }M.} \tag{3}
$$

If RH fails and **no** zero attains $\Theta$, the same proof gives $R(M)=o(M)$. Thus a vanishing fraction for the longest run would still be compatible with the predicted $R(M)>M^{0.99}$ in that case. A power saving is stronger.

On RH the [conditional estimates](xi_directions.md#which-part-can-be-settled-by-existing-estimates) give a pass at every sufficiently late index. Otherwise fix $1/2<\sigma_0<\Theta$ and put

$$
S(\sigma_0)=
\sum_{\substack{\operatorname{Re}z\ge\sigma_0\\ \operatorname{Im}z>0}}
\frac{\pi}{\operatorname{Im}z},
$$

over nontrivial zeta zeros **with multiplicity**. We show below that the sum converges, and for each fixed $W>S(\sigma_0)$ and target $\beta>\sigma_0$,

$$
\int_0^W A_\pm(Xe^u)\,du\ \ge X^{\beta-o(1)}
\quad\text{for each sign}. \tag{4}
$$

Take $X=M^2$ and $C=e^{W/2}$. Apply (2) to the positive part on this fixed width with $\kappa=1/10$ and $\beta>\max(\nu,\sigma_0,\Theta-\kappa/2)$. By (4) there is a stretch of $\gg_C M^{0.8}$ consecutive $m$ in $[M,CM]$ with $A(m^2)>3mD_m$. At each such index with an eligible prime, the score must strictly decrease: a nonpositive drop implies $A(m^2)\le m+h\le3mD_m$ for the chosen prime distance $h$. The [bound from Stadlmann's squared prime gap theorem](xi_directions.md#which-part-can-be-settled-by-existing-estimates) gives $o(\sqrt M)$ empty windows through $CM$. Thus there is a pass in every sufficiently late $[M,CM]$. Empty windows can interrupt the stretch, so this does not assert consecutive passes of that length.

A late run from $a$ through $b$ must therefore have $b<Ca$, giving length at most $(1-1/C)b+1$. The finitely many earlier starting points give only bounded runs. This proves (3). If the supremum is unattained, $S(\sigma_0)\to0$ as $\sigma_0\uparrow\Theta$ by convergence at one smaller fixed cutoff. We can then take **any** fixed $C>1$, proving the little-oh statement. For the negative part in (4) every index in the resulting stretch is a miss, including empty windows.

## Why the distant zeros cost little width

We give details of the classical density argument here to identify exactly what is needed. Fix $1/2<\xi<\sigma_0<1$. Some $a>0$ satisfies

$$
\#\{z:\operatorname{Re}z\ge\sigma_0,\ T\le\operatorname{Im}z\le2T\}
\ll_{\sigma_0} T^{1-a}. \tag{5}
$$

It suffices to use dyadic integers $T$. Choose $0<b<1$ so small that $(1+b)(2-2\xi)<1$. Put $K=\lfloor T^b\rfloor$, $P(s)=\sum_{n\le K}\mu(n)n^{-s}$, $Z(s)=\sum_{n\le T}n^{-s}$. We bound the mean square of $1-\zeta(s)P(s)$ on $s=\sigma+iv$, $T/2\le v\le3T$, uniformly for $\xi\le\sigma\le2$.

* By partial summation,

  $$
  \zeta(s)-Z(s)=\frac{T^{1-s}}{s-1}
       -s\int_T^\infty\{y\}y^{-s}\,\frac{dy}{y}.
  $$

  The integral is the Fourier transform in $\log y$ of a function of squared norm $O_\xi(T^{-2\xi})$. Plancherel and $|s|\ll T$ give $\int|\zeta-Z|^2\,dv\ll_\xi T^{2-2\xi}$ on this range. Multiplying by $P$ costs at most $O_\xi(K^{2-2\xi})$ in the squared estimate. This still saves a power of $T$.
* The coefficients of $1-ZP$ vanish through $K$ by Möbius inversion. The remaining ones through $TK$ are bounded by the divisor function, hence by $O_\epsilon(n^\epsilon)$ for every fixed $\epsilon>0$. Expand the square. The diagonal costs $O(TK^{1-2\xi+2\epsilon})$. For $m<n$ use $\left|\int_{T/2}^{3T}(n/m)^{iv}\,dv\right|\le 2/\log(n/m)\le 2n/(n-m)$. Sum first over $m\le n/2$, then over $n/2<m<n$. The two parts together cost

  $$
  O_\epsilon\left(\sum_{n\le TK}n^{1-2\xi+2\epsilon}\log(2n)\right)
  \ll_\epsilon (TK)^{2-2\xi+2\epsilon}\log(2TK).
  $$

  Both bounds save a power for sufficiently small $\epsilon$.

At each zero counted in (5), $1-\zeta P=1$. Its squared modulus integrates to at least the area of a disc of fixed radius $r<\min(1/10,\sigma_0-\xi)$ about that zero, by the mean value inequality. The discs overlap at most $O(\log T)$ times, counting multiplicities: apply Jensen's formula to $\zeta$ about $2+iv$ with radii $1.7$ and $1.9$. All the centers whose discs contain a point of height $v$ lie in the smaller circle. At its center the Euler product bounds $|\zeta|$ below, and in the larger circle $\zeta$ has polynomial growth, also immediate from the partial summation formula above. Integrating the mean square over $\sigma$ now gives (5), absorbing the logarithm. In particular the tail of $S(\sigma_0)$ above $Y$ is $O_{\sigma_0}(Y^{-a})$ by dyadic summation. There are no real zeros in this strip.

## Keeping one pole in a short interval

We work with a smooth compactly supported weight $f$ and its transform $H(s)=\int f(u)e^{su}\,du$. Mellin inversion, or Fourier inversion of $e^{-2u}A(e^u)$ against the test function, gives

$$
\int f(u)A(Xe^u)\,du
=\frac1{2\pi i}\int_{2-i\infty}^{2+i\infty}
  X^s H(s)\frac{\zeta(2s)}{s\zeta(s)}\,ds . \tag{6}
$$

Absolute convergence after smoothing also follows by using the Dirichlet series on this line. The problem is that $1/\zeta$ can grow near **several** nearby zeros. We will cancel them before moving the line. This avoids any estimate for the reciprocal derivative at a varying zero.

Choose $1/2<\sigma_0<\sigma_1<\beta$, taking $\sigma_1$ different from all zero real parts. Keep track of all zeros $z$ with $\operatorname{Re}z\ge\sigma_0$. Write $q$ for the multiplicity of the fixed target $\rho$, and put $Y=\log X$. A point mass at distance $h$ multiplies the transform by $e^{sh}$ under convolution. Use the following measures:

1. **Above height $Y$**, for each upper zero $z=b+i\gamma$, set $h_z=\pi/\gamma$ and use the probability

   $$
   \frac{e^{b h_z}\delta_0+\delta_{h_z}}{1+e^{b h_z}} .
   $$

   Its transform vanishes at both $z$ and $\bar z$. Use one copy per multiplicity. The convolution exists as the distribution of the sum of independent two-point variables: the sum of all possible shifts is $O(Y^{-a})=o(w)$ by (5). Its transform at the fixed target tends to 1 by the support bound. Each required zero is retained by separating its finitely many factors from the convolution.
2. **Through height $Y$ in absolute value**, take every zero separately, with multiplicity, omitting exactly **one** copy of $\rho$. For each use the complex measure

   $$
   \frac{\delta_h-e^{zh}\delta_0}{1+e^{\operatorname{Re}z\, h}},
   \qquad h=Y^{-2}.
   $$

   The sum of the absolute weights is 1. There are $O(Y^{1-a})$ factors, costing $o(w)$ in total shift. For $z\ne\rho$ the modulus of the transform at $\rho$ is $\gg_\rho h$: use $|e^v-1|\ge |v|/2$ for small $v=(\rho-z)h$ and the isolation of the **fixed** target. For each of the $q-1$ factors at $\rho$ the transform has a simple zero there with derivative of magnitude $\gg_\rho h$.
3. Convolve with a nonnegative smooth bump of mass one scaled to $[0,w/3]$. Its transform tends to 1 at $\rho$. The resulting $f$ is supported in $[0,w]$ for all large $X$, with $\|f\|_\infty\ll1/w$ and $\|f^{(k)}\|_1\ll_k w^{-k}$ by the norm bounds on the measures.

The resulting $H$ cancels every pole in $\operatorname{Re}s\ge\sigma_1$ except for **one order** at $\rho$. Its coefficient of $(s-\rho)^{q-1}$ has magnitude at least

$$
\exp(-O_\rho(Y^{1-a}\log Y))=X^{-o(1)}.
$$

Since $\zeta(2\rho)\ne0$ and $\zeta^{(q)}(\rho)\ne0$, the residue in (6) has magnitude at least $X^{\beta-o(1)}$. The integral after moving to $\sigma_1$ costs only $O(X^{\sigma_1}w^{-k})$ for some **fixed** $k$, as justified next. Using the supremum bound on $f$ proves (1).

### Justifying the contour shift

At large $|v|$, take a disc about $s_0=2+iv$ of radius $r$ in a fixed closed subinterval of $(2-\sigma_1,2-\sigma_0)$, avoiding zeros on the boundary. All zeta zeros inside are canceled by $H$ and the disc misses the fixed target. Divide $\zeta$ and $H$ by the same finite Blaschke product $B$ for the zeros in the disc, including repetitions. In the coordinate $u=(s-s_0)/r$ its factors are $(u-u_j)/(1-\bar u_j u)$ for the zero coordinates $u_j$. They have modulus one on the boundary and at most one inside.

The analytic zero-free function $g=\zeta/B$ has modulus at most $(1+|v|)^C$ by the boundary bound and at least a fixed positive constant **at the center** by the Euler product. Harnack's inequality for the positive harmonic function $(C+1)\log(1+|v|)-\log|g|$ bounds $1/|g|$ by $(1+|v|)^{C'}$ on the smaller disc of radius $2-\sigma_1$. The radii have a fixed margin. Meanwhile integration by parts bounds $H$ on the outer circle by $O_k(w^{-k}(1+|v|)^{-k})$ for any fixed $k$. The same bound holds for $H/B$ inside by the maximum principle.

Thus $H/\zeta=(H/B)/g$ decays sufficiently fast throughout $\sigma_1\le\operatorname{Re}s\le2$ at large height by taking $k>C'+2$. The remaining factor $\zeta(2s)$ is bounded. At bounded height the chosen vertical line avoids zeros and $H$ is uniformly bounded there. The horizontal integrals tend to zero for each fixed $X$. This proves the asserted estimate and also applies to fixed smooth weights with all poles canceled. The pole of $\zeta$ at 1 gives a zero of its reciprocal.

## Forcing each sign

To prove (4), use the **positive** probability in step 1 for *every* upper zero with real part at least $\sigma_0$, repeating factors with multiplicity. The resulting probability is supported in $[0,S(\sigma_0)]$. Convolve with a fixed nonnegative smooth function of mass one supported in $(0,W-S(\sigma_0))$. Call the result $f_0$. It is nonnegative, supported in $[0,W]$, and bounded below by a positive constant on some fixed subinterval. Its transform removes every pole to the right of $\sigma_1$. The same contour argument gives

$$
\int f_0(u) A(Xe^u)\,du=O(X^{\sigma_1}).
$$

On the subinterval where $f_0$ is bounded below, apply (1) starting at its left endpoint in log coordinates. Thus $\int f_0|A|\ge X^{\beta-o(1)}$. Use $2A_\pm=|A|\pm A$ and the fixed upper bound on $f_0$ to prove (4).

**Why this does not rule out the long runs.** To cancel even one exponential $e^{(b+i\gamma)u}$ with nonnegative weights of positive mass, their support must span at least $\pi/|\gamma|$. In any narrower interval a rotation makes the real part strictly positive throughout. A run of order $M^{0.99}$ near $M$ spans only $O(M^{-0.01})$ in log coordinates. With a fixed off-line frequency the positive averaging argument cannot reach that width. The complex weights on narrow intervals supplied a lower bound for the absolute size.

## Checks and reproduction

The [Arb script](../experiments/xi/windows.py) applies the measures before final smoothing to a finite real sum of exponential terms. A double pole at $\rho=0.6+24i$ contributes $(t+7)e^{\rho t}$ and its conjugate. The model includes a neighbor $2^{-16}$ away, a different real part at the same height, another term with the same growth rate, and a pair at height $3\cdot10^{12}+1$. At $t=1200$ the unfiltered magnitude exceeds the desired one by a factor greater than $10^{150}$. All 1,024 translated values together recover $e^{\rho t}H'(\rho)$ with relative error below $10^{-100}$ before left reflections, and below $10^{-45}$ including them. For the positive average one copy at the double pole leaves a large residual; two copies remove it.

For the [infinite model with no rightmost pair](xi_gaps.md#controls), $Q=2^{16}$ and $\rho_j=3/4-2^{-j-2}+iQ^j$. Including each higher pair twice gives total support width $s=2\pi/(Q^j(Q-1))$. The change in the multiplier at $\rho_j$ is bounded by $|\rho_j|s\exp(|\rho_j|s)$, by integrating $e^{\rho_j u}-1$ against a probability on $[0,s]$. The script encloses this bound for four target indices. None of these inserted modes asserts anything about actual zero locations.

```sh
mkdir -p build
uv run --no-project experiments/xi/windows.py > build/xi-windows.txt
uv run --no-project experiments/xi/windows.py --bits 2048 > build/xi-windows-high.txt
cmp build/xi-windows.txt build/xi-windows-high.txt
cmp build/xi-windows.txt experiments/xi/out-windows.txt
```
