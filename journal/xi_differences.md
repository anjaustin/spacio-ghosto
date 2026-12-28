# Two estimates from differences of logarithms

**28 December 2026 · [The cube-root calculation](xi_transfer.md#down-to-the-cube-root) · [Sizes of the oscillations](xi_amplitudes.md)**

Here are the classical analytic estimates used in the new bounds. The first controls how expensive a third short Möbius list can be. The second gives an actual saving on every list, including the ones used many times for a single slow frequency.

We give the arguments to separate these inputs from any assumption about zero locations. They use the Euler product, elementary exponential sums and complex analysis. This is the classical Weyl estimate and a zero-free region of Littlewood type. Stronger estimates are known; we do not use an external prime number theorem, Möbius bound, zero table or volume comparison here.

## Two elementary inequalities

Write $e(x)=\exp(2\pi i x)$. For an interval of at most $N$ successive integers and any $1\le H\le N$,

$$
\left|\sum_n e(F(n))\right|^2
 \ll \frac{N^2}{H}+\frac NH\sum_{h=1}^{H-1}
   \left|\sum_{n,n+h\ \mathrm{in\ the\ interval}} e(F(n+h)-F(n))\right|. \tag{1}
$$

Extend the summands by zero, add $H$ shifts of the sum, use Cauchy–Schwarz on the at most $2N$ occupied positions and expand the square. Each difference $h$ occurs with weight $H-h$ before division by $H^2$.

If $F$ has a continuous second derivative of constant sign on an interval of length at most $N$, with $\lambda\le|F''|\le A\lambda$, $A\ge1$, then

$$
\left|\sum_n e(F(n))\right|
 \ll A N\sqrt\lambda+1/\sqrt\lambda . \tag{2}
$$

Use the trivial bound for $\lambda\ge1/16$ (take $N\ge1$). Otherwise cut where $F'$ comes within $\sqrt\lambda$ of an integer. There are $O(AN\lambda+1)$ such pieces, each of length at most $2/\sqrt\lambda$. On each intervening piece the successive differences $d_n=F(n+1)-F(n)$ are monotone in a single unit interval, at least $\sqrt\lambda$ from its ends. Write $e(F(n))=(e(F(n+1))-e(F(n)))/(e(d_n)-1)$ and sum by parts, allowing one end term. Both the maximum and total variation of the reciprocal denominator there are $O(1/\sqrt\lambda)$ by the cotangent formula. This proves (2).

## One difference: the line at one half

For $T=|t|\ge 4$ we get

$$
\boxed{\quad |\zeta(1/2+it)|\ll T^{1/6}\log T,\qquad
        |\zeta'(1/2+it)|\ll T^{1/6}\log^2 T .\quad} \tag{3}
$$

Take $F(x)=-t\log x/(2\pi)$. On any part of $N<n\le2N$ with $1\le N\le T$, bound the unweighted sum divided by $\sqrt N$:

* For $N\le T^{1/3}$ use $\sqrt N$.
* For $N\ge T^{2/3}$, (2) with $\lambda\asymp T/N^2$ gives $O(\sqrt{T/N}+\sqrt{N/T})$.
* In between, take $H=\lfloor N/T^{1/3}\rfloor$. The second derivative after one difference is of size $Th/N^3$ throughout the overlap. Apply (2) inside (1) and use $\sum_{h\le H}h^{-1/2}\ll\sqrt H$. For the **square** of the normalized sum this gives

  $$
  \ll N/H+\sqrt{TH/N}+N^{3/2}/\sqrt{TH}
  \ll T^{1/3}.
  $$

Partial summation therefore costs $O(T^{1/6})$ per block for $\sum n^{-\sigma-it}$ when $|\sigma-1/2|\le 1/\log T$, for large $T$. The [Euler summation argument](xi_screen.md#why-the-first-guarantee-holds) at $m=\lceil T\rceil$ gives $\zeta(s)=\sum_{n\le m}n^{-s}+O(T^{-\sigma})$: the phase derivatives of the sawtooth terms stay away from zero and $m/|s-1|\ll1$. It works uniformly for $1/4\le\sigma\le2$ with this choice of $m$. Sum the blocks, counting 1 separately. Cauchy's estimate on radius $1/(2\log T)$ gives the derivative in (3).

## More differences: close to one

Let $L=\log T$ be sufficiently large, $K=\lfloor(\log L)/8\rfloor$. We claim

$$
|\zeta(\sigma+it)|\le \exp\left(C\frac{\sqrt L}{\log L}\right)
 \qquad (1-L^{-1/2}\le\sigma\le2). \tag{4}
$$

The small integers $n\le T^{1/K}$ together cost at most $(1+L)\exp(\sqrt L/K)$ before taking the log. For blocks beginning at $T^{1/K}\le N\le T$ put

$$
v=\frac L{\log N},\qquad r=\lfloor v-1/2\rfloor,\qquad
H=\lfloor N^{1/(8K)}\rfloor .
$$

Then $0\le r\le K$ and $1/2\le v-r<3/2$. After $r$ differences of positive lengths $h_i<H$ the second derivative is an integral of $F^{(r+2)}$ over a box with those side lengths. Its sign is constant. On the overlap its magnitude lies between $\lambda$ and $3^{r+2}\lambda$, where

$$
\lambda=\frac{(r+1)!\,T\prod_i h_i}{2\pi(3N)^{r+2}} .
$$

Indeed all arguments are between $N$ and $3N$. Uniformly $N^{-13/8}\le\lambda$ and $3^{r+2}\lambda\le N^{-1/4}$ for large $T$: the power $v-r-2$ lies in $[-3/2,-1/2)$, the product costs at most $N^{1/8}$, and $(r+1)!\,3^{r+2}=N^{o(1)}$. Thus (2) costs $O(N^{15/16})$, including the possibility $r=0$.

Divide every sum by $N$ and take maxima over subintervals and previous shifts. One step back in (1) costs at most $C\sqrt{H^{-1}+\text{next maximum}}$. For nonintegral $N$ one can use $\lceil N\rceil$ in (1), changing the absolute constant only. Iterating gives

$$
\frac1N\left|\sum e(F(n))\right|
\ll N^{-1/(16 K 2^K)}\le \exp(-L^{3/4})
$$

eventually. Indeed $H^{-1}\ll N^{-1/(8K)}$, the exponents on the constants form a geometric sum, and $L/(16K^2 2^K)\gg L^{3/4}$. Partial summation with $n^{-\sigma}$ costs at most $O(e^{\sqrt L})$ times this bound per block. Sum up to $\lceil T\rceil$ and apply the same Euler estimate. This proves (4).

## From (4) to a bound for the reciprocal

For some $c>0$ and all sufficiently large $T=|t|$, we obtain

$$
\boxed{
\begin{gathered}
\zeta(\sigma+it)\ne0,\qquad
 |1/\zeta(\sigma+it)|+|\zeta'/\zeta(\sigma+it)|\ll L/\log L,\\
\sigma\ge 1-c\,\log L/L .
\end{gathered}} \tag{5}
$$

Here are details of the local argument, including how repeated and nearby zeros are counted. Set $d=1/(10\sqrt L)$, $s_0=1+d+it$. On $|z|\le4d$ the function $F(z)=\zeta(s_0+z)/\zeta(s_0)$ has $F(0)=1$ and $\log|F|\le M=C\sqrt L/\log L$ by (4) and $|1/\zeta(s_0)|\le\zeta(1+d)$. Choose $3d<B<4d$ with no zeros on the circle. Divide $F$ by the factors $B(z-a)/(B^2-\bar a z)$ for all its zeros $|a|<B$, counting repetitions. They have modulus 1 on the circle. The resulting nonvanishing $G$ satisfies

$$
\sum_a \log(B/|a|)=\log|G(0)|\le M .
$$

On $|z|\le3d/2$, $|G'/G|\ll M/d$ by Borel–Carathéodory on the analytic log with its center value subtracted, followed by Cauchy's derivative estimate. For $|a|\le2d$ there are $O(M)$ factors and each logarithmic derivative differs from $1/(z-a)$ by $O(1/d)$. For $|a|>2d$ its full derivative of the log has magnitude

$$
\frac{B^2-|a|^2}{|z-a|\,|B^2-\bar a z|}
\ll d^{-1}\log(B/|a|).
$$

Thus away from the zeros, for $|s-s_0|\le3d/2$,

$$
\frac{\zeta'}{\zeta}(s)=
\sum_{|\rho-s_0|\le2d}\frac1{s-\rho}+O(L/\log L). \tag{6}
$$

For $\sigma>1$, the Euler product gives $-\zeta'/\zeta(s)=\sum_n\Lambda(n)n^{-s}$. Use $3+4\cos u+\cos(2u)=2(1+\cos u)^2\ge0$ with $u=t\log n$. At $\sigma=1+\delta$, $\delta=c_1\log L/L$, this gives

$$
0\le \frac3\delta-\frac4{1+\delta-\beta}+O(L/\log L)
$$

if there is a zero $\beta+it$ with $\beta\ge1-\delta/10$. Indeed use the Laurent expansion at 1, then (6) at $t$ and $2t$; every other local zero term enters with nonpositive real part, since the Euler product excludes real parts above 1. The displayed upper bound is negative for sufficiently small fixed $c_1$. This rules out the proposed zero. At any fixed nonzero height the same trigonometric inequality excludes a zero on the line 1 by letting $\delta\downarrow0$ and using the orders of vanishing directly. The pole at 1 is isolated.

To check the size assertion, every zero in (6) has $1-\operatorname{Re}\rho\ge\delta/20$ at large $T$ by the just-proved region at its own height. Put $s_1=1+\delta+it$. The sum of the real parts of $1/(s_1-\rho)$ is $O(1/\delta)$ by (6) and the absolute Euler bound at $s_1$. On the horizontal segment from $s_1$ to $1-\delta/40+it$,

$$
\left|\frac1{s-\rho}-\frac1{s_1-\rho}\right|
\ll\frac{\delta}{|s_1-\rho|^2}\le \operatorname{Re}\frac1{s_1-\rho}.
$$

Use (6) twice to bound $|\zeta'/\zeta|$ by $O(1/\delta)$ throughout. Integration over this segment changes $\log|\zeta|$ by $O(1)$. At $s_1$ and farther right the absolute Euler bounds suffice. This proves (5) with a smaller constant. Compactness gives a fixed width at bounded heights, with the logarithmic derivative's pole at 1 treated separately.

## The arithmetic saving

Let $M(y)=\sum_{n\le y}\mu(n)$. For some $c_2>0$ we get, for $y\ge 4$,

$$
\boxed{|M(y)|\ll y\exp(-c_2\sqrt{\log y\,\log\log y}).} \tag{7}
$$

Take $x=\lfloor y\rfloor+1/2$, $U=\exp(\sqrt{\log x\,\log\log x})$, $b=1+1/\log x$. Truncated Perron integrates $x^s/(s\zeta(s))$ on $b-iU$ to $b+iU$, divided by $2\pi i$. To see the error, for each $n$ the difference from $\mathbf1_{n<x}$ in the integral of $(x/n)^s/s$ is $O((x/n)^b/(U|\log(x/n)|))$ by the vertical-line inversion of the step and integration by parts on its two tails. For $x/2<n<2x$ sum the reciprocal distances to the half-integer, and elsewhere use $\zeta(b)$. The total absolute error is $O(x\log x/U)$.

Move to $1-c_3\log\log U/\log U$ for a sufficiently small fixed $c_3>0$. Equation (5) and the compact range give $|1/\zeta|\ll\log U$ throughout the rectangle, with a removable zero at 1. The horizontal integrals cost $O(x\log U/U)$, the new vertical integral

$$
\ll x(\log U)^2\exp\big(-c_3(\log x)\log\log U/\log U\big).
$$

This proves (7). The input (4) comes from cancellation of **ordinary integer** phases; the uses of the exact prime weights and Möbius function are in the two Euler identities. A modified Euler product need not be approximated by those same integer phases. The [altered prime examples](xi_perturb.md) illustrate this distinction. The [numerical checks](xi_twists.md#numerical-checks) include the shifted squares in (1).
