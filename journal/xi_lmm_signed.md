# A factorial quotient that recovers the leading term

**27 December 2026 · [Positive products](xi_lmm_reflect.md) · [LMM results](xi_lmm_synth.md) · [Code](../experiments/xi/signed_carries.py) · [Output](../experiments/xi/out-signed-carries.txt)**

Putting factorials in the denominator lets us remove the entire fixed percentage loss. The construction below gives, for every $N\ge2$, an explicit integer multiple $B_N$ of [our LCM product](xi_lcm.md#the-prime-powers-counted-by-a-row) $P_N$, with

$$
\log_2 B_N=N^3+o(N^3).
$$

The prime number theorem already gives this asymptotic for $P_N$. The gain here is understanding **how accurately the factorial comparison can work**. The construction attains the best possible exponent for a particular absolute error estimate. That exponent still depends on the unknown real parts of the zeros.

## What is being bounded

Let $X=N^2$, $c=\log 2$, $T(v)=\max(0,\min(2v-1,2-v))$. For any finite sequence of real coefficients $a_j$ indexed by positive integers and satisfying $\sum j a_j=0$, write

$$
F(x)=\sum_j a_j\lfloor jx\rfloor,\qquad
E_N(F)=\int_0^\infty |F(x)-N T(Xx)|\,\frac{dx}{x^2},\qquad
R(a)=\sum_j |a_j|(1+\log j).
$$

Balance makes $F$ periodic with period 1. It vanishes near zero. When $a_j$ are integers, $F(1/r)$ is the contribution at the prime power $r$ to the factorial quotient $B=\prod_j(j!)^{a_j}$. In particular,

$$
F(x)\ge NT(Xx)\quad(x>0)
\quad\Longrightarrow\quad
P_N\mid B,\qquad \log B\le cN^3+E_N(F)+R(a). \tag{1}
$$

For divisibility, each required count is either the floor or the ceiling of $NT(X/r)$ by the [row count](xi_lcm.md#the-prime-powers-counted-by-a-row). An integer above the tent pays even the ceiling. All remaining contributions are nonnegative, so $B$ is an integer. For the log bound use

$$
\int_0^\infty F(x)\frac{dx}{x^2}=\sum_j a_j j\log j,\qquad
\int_0^\infty NT(Xx)\frac{dx}{x^2}=cNX.
$$

We prove the first identity below. Comparing the sum of logs through $j$ with the integral of $\log t$ from 1 to $j$ bounds the error in replacing $\log(j!)$ by $j\log j-j$ by $1+\log j$. Balance cancels the linear terms. $R$ pays the **sum of absolute errors**, including every denominator.

Let $\Theta=\sup_\rho\operatorname{Re}\rho$ for the nontrivial zeta zeros. Our result is

$$
\boxed{\begin{aligned}
 E_N(F)&\ge N^{1+2\Theta-o(1)}
 &&\text{for every balanced real choice},\\
 E_N(F_N)+R(a^{(N)})&\le N^{1+2\Theta+o(1)}
 &&\text{for the integer construction below}.
\end{aligned}} \tag{2}
$$

The upper bound is also $o(N^3)$ unconditionally, including if $\Theta=1$. The [positive carry obstruction](xi_lmm_reflect.md#passing-to-ordinary-primes) forces $E_N$ to be at least $0.35644\,cN^3$ for every nonnegative combination of binomial carries: substitute $u=1/(Xx)$ and divide the profile by $N$. Allowing signed coefficients changes what the approximation can achieve.

**Scope.** The lower bound in (2) applies to the continuous absolute error. A proof using only the values at prime powers might avoid this error entirely. For the particular quotient built below, a [separate calculation](xi_lmm_mass.md) gives the same exponent for the actual extra bits $\log_2(B_N/P_N)$.

## Why even a signed sum must pay

For $\operatorname{Re}s>1$, integrate each floor by counting the thresholds $k/j$. This gives

$$
\int_0^\infty F(x)x^{-1-s}\,dx
=\frac{\zeta(s)}s\sum_j a_j j^s .
$$

The left side is holomorphic for $\operatorname{Re}s>0$ by periodicity and vanishing near zero. Balance removes the pole on the right at 1, giving the area identity in (1). At every nontrivial zero $\rho$ the integral vanishes. The corresponding integral for the tent is $NX^\rho H(\rho)$, where

$$
H(s)=\frac{3-2^s-2^{1-s}}{s(1-s)}.
$$

In the open strip $H$ cannot vanish: the numerator would require $2^s=1$ or $2$. This is the mismatch. No choice of the factorials can change the zero in the first integral.

To price that mismatch put $\beta=\operatorname{Re}\rho$. On $(0,1)$ the weight $x^{-1-\beta}$ is at most $x^{-2}$. On $[1,\infty)$ the tent is zero and

$$
\int_1^\infty |F(x)|x^{-1-\beta}\,dx
\le\zeta(1+\beta)\int_0^1 |F(x)|\,dx
\le4\zeta(1+\beta)\int_1^2 |F(x)|\,\frac{dx}{x^2}.
$$

Thus at **every** $N$,

$$
E_N(F)\ge\frac{|H(\rho)|}{4\zeta(1+\beta)}\,NX^\beta . \tag{3}
$$

At the first zero the coefficient exceeds $0.0026954$. A zero at $\beta=0.6$, for example, would demand a constant times $N^{2.2}$, however high it occurred. We use just one zero at a time. Its multiplicity, nearby zeros and ties cannot cancel it here. Taking fixed zeros arbitrarily close to the supremum proves the first part of (2) even when none attains it.

## How to build the multiple

Let $\mu$ be the Möbius function. Make the piecewise linear function

$$
g(v)=\sum_{k\le2v}\mu(k)T(v/k).
$$

It undoes summation over multiples: $\sum_{l\ge1}g(v/l)=T(v)$ by $\sum_{k\mid n}\mu(k)=\mathbf1_{n=1}$. All sums at fixed $v$ are finite.

1. For $2\le j\le2X$ set
   $b_j=\left\lceil N\max_{j-1\le t\le j}g(X/t)\right\rceil$.
   Check the two endpoints and each $2X/d$ in the interval with $d$ a positive integer. The corners in $2v$ occur only at $k,2k,4k$.
2. Set $b_{2X+1}=0$ and $b_1=-\sum_{j=2}^{2X}b_j$.
3. Set $a_j=b_j-b_{j+1}$ for $1\le j\le2X$. These are the exponents in $B_N=\prod (j!)^{a_j}=\prod j^{b_j}$.

Now $\sum j a_j=\sum b_j=0$. For $0<x<1$ expand the floors by counting their jumps, then telescope:

$$
F_N(x)=\sum_{l\le2Xx} b_{\lceil l/x\rceil}
\ \ge\ N\sum_{l\ge1}g(Xx/l)=NT(Xx).
$$

Indeed $l/x>1$ and $\lceil l/x\rceil$ chooses a cell containing $l/x$. Beyond $2X$ the function being covered is zero. At $x=1$ balance gives zero; beyond 1, periodicity gives nonnegativity. This proves divisibility for **all** $N$. For example $N=2$ gives $8!\,6!/(3!\,2!^3)=604800$, divisible by $P_2=180$. Small sizes are expensive.

## Accounting for all the errors

Define the single quantity

$$
V_X=\int_{1/2}^X |g'(v)|\big(1+\log(X/v)\big)\,dv.
$$

We will show

$$
E_N(F_N)+R(a)\ \ll\ X\log(2X)+N V_X. \tag{4}
$$

For $1<t\le2X$ put $\delta(t)=b_{\lceil t\rceil}-Ng(X/t)\ge0$, zero above $2X$. On each unit cell the gap is at most 1 plus $N$ times the total variation of $g(X/t)$ there. The continuous error over one period is exactly

$$
\begin{aligned}
\int_0^1 (F_N(x)-NT(Xx))\frac{dx}{x^2}
&=\int_1^\infty\sum_{l\ge1}\delta(lt)\,dt\\
&=\int_1^{2X}\delta(s)\sum_{l\le s}\frac1l\,ds
\ll X\log(2X)+NV_X .
\end{aligned}
$$

We changed variables first to $t=1/x$, then to $s=lt$. The harmonic sum is at most $1+\log s$, comparable throughout each cell. The variation integral changes variables back to $v=X/s$. The rest of $E_N$ is at most $\zeta(2)\int_0^1 F_N(x)\,dx$ by periodicity. This last integral is at most the one-period error just bounded plus $O(N/X)$ from the tent.

For $2\le j<2X$, the difference $|b_j-b_{j+1}|$ is at most 1 plus $N$ times the variation across the two adjacent cells. The last difference uses $g(1/2)=0$. The cells overlap at most twice apart from endpoints, so the same weighted estimate works for $R$ from $j=2$ on. Finally

$$
-b_1=-\sum_j a_j=2\int_0^1 F_N(x)\,dx,
$$

by integrating the floors and using balance. Also $|b_2|\le1+N V_X$ by variation from the zero endpoint. These pay for $|a_1|$, proving (4).

### The arithmetic estimate that remains

Put $U(y)=\sum_{k\le y}\mu(k)/k$. Except at the corners,

$$
g'(v)=2\big(U(2v)-U(v)\big)-\big(U(v)-U(v/2)\big). \tag{5}
$$

Only the integers between $v/2$ and $2v$ enter. Absolute values term by term give $|g'|=O(1)$, enough for the whole portion $v\le\sqrt X$. For larger $v$ the required saving is in the signed sums **inside** (5).

* For $V_X=o(X)$ the prime number theorem in the form $\sum_{k\le y}\mu(k)=o(y)$ suffices. Partial summation on the two ranges gives $g'(v)=o(1)$ uniformly beyond $\sqrt X$, and the weight has integral $O(X)$. The classical quantitative bound $\sum_{k\le y}\mu(k)\ll y\exp(-a\sqrt{\log y})$ even gives $V_X\ll X\exp(-a'\sqrt{\log X})$ for some $a'>0$ by the same split. See the [estimate used in the merge calculation](xi_merges.md#arithmetic-inputs-for-short-intervals) and [Simonič, after (14)](https://arxiv.org/abs/2109.11744). This proves the unconditional $o(N^3)$ error in (4). The asymptotic for $\log_2 B_N$ follows by (1) and the prime number theorem for its divisor $P_N$.
* If $\Theta<\sigma<1$, the [Littlewood argument](xi_directions.md#why-even-a-small-power-saving-in-the-count-suffices) applied to $1/\zeta(s)$ gives $\sum_{k\le y}\mu(k)\ll_\sigma y^\sigma$. In that proof simply omit the bounded numerator $\zeta(2s)$ in Perron's integral; the coefficients still have modulus at most 1. Thus $|g'(v)|\ll_\sigma v^{\sigma-1}$ for $v\ge1$, and $V_X\ll_\sigma X^\sigma$ by integration. This proves the second half of (2) for $\Theta<1$; the unconditional bound handles $\Theta=1$.

This proves an upper bound with the same exponent as the obstruction for **every** balanced choice. It does not determine $\Theta$. For the desired bound in (1) it would suffice to prove $V_X\ll_\epsilon X^{1/2+\epsilon}$ for every $\epsilon>0$. We have no independent estimate of that strength.

## Checks and a boundary case

The [program](../experiments/xi/signed_carries.py) sweeps the integer corners of $q=2X/t$, using a common integer denominator for all slopes. At $N\le8$ it independently evaluates the rational maxima, expands the factorials, and checks both ends of every constant piece of $F$ in one period, splitting also at the tent peak. It checks exact LCM divisibility through 24 and every integer $r$ in the larger listed cases. The log costs and sums of absolute error charges use Arb. At $N=128$ the log of the multiple in bits divided by $N^3$ is $1.12081922$; the upper bound including the entire error charge gives $1.18583527$.

Through $N=8$ the code independently integrates the cell errors with their harmonic weights and compares with the first-period integral. At $N=4$ it also integrates the constant pieces over all their translates using differences of Hurwitz zeta values, or digammas at 1. It checks the area formula, vanishing at the first zeta zero, and nonvanishing at the control point $0.6+24i$.

**If we only require the integer values**, let $d_r$ be the exact row demand and set $b_j=\sum_{k\ge1}\mu(k)d_{jk}$. Inversion gives $\sum_l b_{rl}=d_r$ and $\sum_j b_j=d_1=0$. The factorial quotient then equals $P_N$ itself. At $N=4$ this exact match has $F(x)=-1$ throughout $[2/9,5/21)$. Thus divisibility can hold while the real inequality in (1) fails. Bounding the size of this exact quotient still requires cancellation. The lower bound (3) explains the cost of uniformly approximating the tent, including the gaps between the arithmetic samples.
