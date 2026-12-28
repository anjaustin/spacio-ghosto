# How much of the Möbius cancellation can we prove?

**27 December 2026 · [Signed factorials](xi_lmm_signed.md) · [Counting the intervals](xi_screen.md) · [Altered prime weights](xi_perturb.md) · [Code](../experiments/xi/frequencies.py) · [Output](../experiments/xi/out-frequencies.txt)**

We can pay the full square-root allowance for part of the signed calculation at **every** scale. The part left over is a short list of oscillations. We can choose the list using finite sums of $n^{-s}$, before computing the Möbius sums. We have no bound of the required strength for the amplitudes on that list. One fixed oscillation could matter at every later scale.

**Follow-up:** [Bounding the amplitudes](xi_twists.md) uses the same lists and shorter Möbius sums to control the absolute sizes of the individual prime contributions, the factorial cell oscillations and the weighted variation.

The distinction between two costs matters here. If a graph rises and falls ten times inside one cell, its variation pays for all ten trips. The factorial quotient uses just the highest point in the cell. Exploiting that distinction reduces the number of frequencies left to handle.

| Cost | Largest frequency kept, up to a constant | Exponent for the number kept, up to $+\epsilon$ |
|---|---:|---:|
| Weighted absolute variation $V_X$ | $X^{1/2}$ | $21-12\sqrt3=0.215390\ldots$ |
| All cell oscillations, including the actual quotient charge | $X^{1/4}$ | $(2\sqrt3-3)/4=0.116025\ldots$ |

The counts include the scales and both signs of the frequencies. They do **not** count the work of evaluating a sum, or bound the fraction of the total error on the list. These are analytic estimates by hand, using classical complex analysis and the zeta functional equation. We [prove the density estimate needed for the finite sums](xi_screen.md). No verified height, external volume inequality or formal proof replay enters.

## The upper bounds

Use $X=N^2$, $T_0(v)=\max(0,\min(2v-1,2-v))$ and

$$
g(v)=\sum_k\mu(k)T_0(v/k).
$$

The quantity inside the absolute value in the variation is exactly the [difference of neighboring Möbius sums](xi_lmm_signed.md#the-arithmetic-estimate-that-remains):

$$
g'(v)=2U(2v)-3U(v)+U(v/2),\qquad U(y)=\sum_{k\le y}\mu(k)/k
$$

away from the corners. For continuous piecewise smooth $f$ on $[1/2,X]$ define

$$
\begin{aligned}
V_X(f)&=\int_{1/2}^X |f'(v)|(1+\log(X/v))\,dv,\\
I_j&=[X/j,X/(j-1)]\qquad(2\le j\le 2X),\\
C_X(f)&=\sum_j(1+\log j)\big(\max_{I_j}f-\min_{I_j}f\big),\\
Q_X(f)&=\sum_j(\log j)\big(\max_{I_j}f-f(X/j)\big).
\end{aligned}
$$

For each $\epsilon>0$ we construct continuous piecewise trigonometric sums in $\log v$, called $f_V$ and $f_C$, from the respective lists in the table, with

$$
\boxed{\quad V_X(g-f_V)+C_X(g-f_C)\ll_\epsilon X^{1/2+\epsilon}.\quad} \tag{1}
$$

Each term is an **accumulated absolute error**. In particular this controls the portion above $\sqrt X$ with the same bound. Below $\sqrt X$ even the elementary $|g'|\ll1$ suffices.

### What this pays for in the integer product

For the [actual multiple](xi_lmm_mass.md#from-the-estimates-to-integer-costs) $B_N$ of $P_N$,

$$
\boxed{\log(B_N/P_N)=N Q_X(f_C)+O_\epsilon(X^{1+\epsilon}).} \tag{2}
$$

Indeed $\log B_N-NS(X)=\sum_j(b_j-Ng(X/j))\log j$, where $b_j=\lceil N\max_{I_j}g\rceil$ and $S(X)=\sum_r\Lambda(r)T_0(X/r)$. The ceilings cost $O(X\log(2X))$ in total and $\log P_N-NS(X)=O(X)$. For **each cell separately**, replacing $g$ by $f_C$ changes the rise from its left endpoint by at most the oscillation of $g-f_C$ there. This proves (2), even with absolute values around all the individual replacement errors.

For the [continuous floor error and absolute factorial estimation charges](xi_lmm_signed.md#accounting-for-all-the-errors) we also get

$$
E_N(F_N)+R(a)\ll_\epsilon X^{1+\epsilon}+N C_X(f_C).
$$

In the linked proof replace each cell variation by its oscillation. The gap above a value in the cell is at most $1+N$ times the oscillation, and the difference of the maxima of adjacent cells is bounded by the sum of their oscillations via the shared endpoint. For $b_2$ telescope from $g(1/2)=0$. The balance and periodicity estimates are unchanged. Thus $X\log(2X)+N C_X(g)$ suffices before applying (1).

## Choosing the list

Work on $Y\le v\le 2Y$ for $Y=1/2,1,2,4,\ldots$ with $Y<X$, cutting the last block at $X$. Let $z=v/Y$, $u=\log z$. Use a real smooth cutoff $w(z)$ supported on $[1/2,4]$ and equal to 1 on $[1,2]$. Only finitely many derivatives are needed: for the small mesh $\eta$ below take $A>20/\eta$ continuous derivatives. One choice is to use the normalized integral from 0 to $t$ of $r^A(1-r)^A$ on the two transitions, with $t=2z-1$ and $t=(4-z)/2$ respectively.

On $[-\pi,\pi]$ expand $w(e^u)g(Ye^u)$ in a Fourier series. Its coefficients are finite arithmetic sums:

$$
c_h(Y)=\frac1{2\pi}\sum_{k\le8Y}\mu(k)
 \int_{1/2}^4 w(z)T_0(Yz/k) z^{-ih}\frac{dz}{z},
\qquad h\in\mathbb Z . \tag{3}
$$

With the polynomial transitions each integral is elementary. We keep selected $c_h(Y)e^{ihu}$ on the central block. Include $-h$ with $h$ for reality. Add a constant on each successive block to make the pieces join, starting at value 0 at $1/2$. These constants cost no variation inside the blocks. For a cell crossing a join, bound its oscillation by the sum on the pieces. We can omit the constant frequency.

Use $\eta=1/(2k_0)$ for a sufficiently large fixed integer $k_0$, and dyadic frequency bands $T\le h<2T$ for $h>0$. Here $T$ is a height, separate from the tent $T_0$.

1. Omit all bands with $T>X$. Of the others, keep all bands with $T\le100 X^\eta$ for both lists.
2. In an intermediate band assign a level $b$ to each $h$. Start at $1/2$. For levels $b'=1/2+\eta,1/2+2\eta,\ldots,1-\eta$, run the [finite rectangle test](xi_screen.md#the-finite-test) at all dyadic heights whose unit intervals meet $[h-3X^\eta,h+3X^\eta]$. Raise $b$ to the highest $b'$ with a marked interval there, if any. The neighboring dyadic bands use their **own** polynomial lengths. The same assignment works for every $Y$.
3. In the variation list keep this $h$ if $T\le X^{p_V(b)}$. In the cell list use $T\le X^{p_C(b)}$, where

   $$
   d=\frac{3(1-b)}{2-b},\qquad
   p_V(b)=\frac{b-1/2}{1-d/2},\qquad
   p_C(b)=\frac{b-1/2}{1+b(1-d)}. \tag{4}
   $$

At fixed $T,b$, write $R$ for the number of assigned positive frequencies. The finite test bounds the number of marked unit intervals, and each can affect $O(X^\eta)$ integers. At the bottom level use $R\le T$. Thus

$$
R\ll_\eta X^{2\eta}T^d. \tag{5}
$$

The upper bound for the number kept is therefore controlled by $\max_b d(b)p(b)$. Both products have derivative with the sign of $2-2b-b^2$ on $[1/2,1]$. Substitution of $b=\sqrt3-1$ gives the two exponents in the table. The functions $p_V,p_C$ themselves are increasing and end at $1/2,1/4$. The first group of bands costs $O(X^\eta)$ frequencies. Factors of $\log X$ from bands and blocks and the $O(\eta)$ in the exponents fit inside $\epsilon$ by taking the mesh small.

## Why a clear interval gives cancellation

For each frequency assigned to $b$ in step 2, we have

$$
|c_h(Y)|\ll_\eta X^{3\eta}Y^b T^{-2}. \tag{6}
$$

First, at **all** nonzero frequencies $|c_h(Y)|\ll_w Y/h^2$. In log coordinates each individual tapered tent in (3) has a first derivative of bounded variation, uniformly in $k,Y$: there are only three corners and $Ye^u/k$ stays bounded wherever the tent is active. Integrate by parts twice and sum over $k$. This also gives absolute convergence of the series and convergence of its differentiated series in $L^2$. It proves (6) when $b+2\eta\ge1$.

Otherwise there are no zeros with real part $\ge b+\eta$ within $3X^\eta$ of $h$ by the test and the Euler product to the right of 1. Throughout

$$
b+2\eta\le\operatorname{Re}s\le2,\qquad
|\operatorname{Im}s-h|\le X^\eta
$$

we have $|1/\zeta(s)|\ll_\eta T^\eta$. This is a **local** use of [Littlewood's argument](xi_directions.md#why-even-a-small-power-saving-in-the-count-suffices): use discs about $2+it$ of radii strictly between $2-b-2\eta$ and $2-b-\eta$, where $t=\operatorname{Im}s$. The whole larger disc is zero-free and misses the pole. The real part of the analytic log is bounded above by $O(\log T)$ from polynomial growth. Borel–Carathéodory bounds the log by $O_\eta(\log T)$ on an intermediate disc. It is bounded on radius $1/2$ by the Euler product. Three circles at radius $2-b-2\eta$ give $O_\eta((\log T)^a)$ with $a<1$. Exponentiating proves the claim.

Write $H(s)=(3-2^s-2^{1-s})/[s(1-s)]$, the transform of the tent, and $\widehat w(s)=\int w(z)z^s dz/z$. By Mellin inversion on the absolutely convergent line,

$$
c_h(Y)=\frac1{2\pi}\frac1{2\pi i}\int_{(2)}
  Y^s\,\frac{H(s)}{\zeta(s)}\,\widehat w(s-ih)\,ds .
$$

On the strip $1/2\le\sigma\le2$, $H(s)\ll(1+|t|)^{-2}$ and $\widehat w(s-ih)\ll_A (1+|t-h|)^{-A}$ by parts. Move only the portion $|t-h|\le X^\eta$ to $b+2\eta$. The tails on the original line and the two horizontal ends together cost $O_\eta(X^{-6})$ by the choice of $A$, even paying $O(X^2)$ for $Y^\sigma$. On the new segment $|t|\asymp T$ and the transform of the taper has bounded integral. This proves (6). No contour crosses an unknown zero and we need no bound on a reciprocal derivative at a zero.

## Adding the absolute errors

Fix one $Y,T,b$ group to be omitted and let $P(u)$ be the corresponding trigonometric polynomial including the negative frequencies. Put $D=X^{3\eta}Y^b T^{-2}$. Orthogonality and (6) give

$$
\|P\|_\infty\ll_\eta RD,\qquad
\|P\|_2\ll_\eta\sqrt R D,\qquad
\|P'\|_2\ll_\eta T\sqrt R D ,
$$

where the $L^2$ norms are on a full period. We suppress factors $O(\log(2X))$ from the weights in the following estimates.

**Variation.** Cauchy–Schwarz on the central block bounds the integral of $|P'|$ by

$$
\ll_\eta X^{4\eta} X^b T^{-1+d/2}.
$$

This is $O_\eta(X^{1/2+4\eta})$ as soon as $T>X^{p_V(b)}$. Orthogonality was used *before* bounding the integral of the absolute value.

**Cells.** Put $J=X/Y\ge1$. At most $O(J)$ cells meet this block, and the full cells in $u$ have lengths comparable to $1/J$. If $J\ge T$, the same variation argument now gives

$$
\ll_\eta X^{4\eta} X^b T^{-1-b+d/2},
$$

since $Y\le X/T$. If $J<T$, there are two ways to bound the sum of the oscillations:

$$
\ll_\eta D\min\{JR,\sqrt{JT R}\}. \tag{7}
$$

The first follows from the uniform bound. For the second, choose a point of maximum absolute value in each intersected cell. For a full cell of length $\ell$ the square there is at most $\ell^{-1}\int |P|^2+2\int |P P'|$ over that cell, by the fundamental theorem of calculus. Summing gives $O_\eta((J+T)RD^2)$. At most two end cells are cut short; for those use $R^2D^2\le T R D^2$ each. Cauchy–Schwarz over the cells, and oscillation at most twice the maximum magnitude, give (7).

Substitute (5) and $Y=X/J$ in (7). Up to $O_\eta(X^{5\eta})$ this costs at most

$$
X^b\min\{J^{1-b} T^{-2+d},\ J^{1/2-b} T^{-3/2+d/2}\}.
$$

The first increases with $J$, the second does not increase. They meet at $J=T^{1-d}$. The resulting bound is

$$
\ll_\eta X^{5\eta} X^b T^{-1-b(1-d)} .
$$

It also covers $J\ge T$ since $b\ge1/2$. This is $O_\eta(X^{1/2+5\eta})$ for every omitted group with $T>X^{p_C(b)}$.

**Infinite tail.** For $T>X$ use $|c_h|\ll_w Y/T^2$ and $R\le T$. The variation of this band on the block is $O_w(Y/\sqrt T)$ by the same $L^2$ calculation. Its sum over dyadic $T>X$ is $O_w(\sqrt X)$ and covers the cell oscillations as well. The Fourier derivative converges in $L^2$, so these estimates pass to the full remainder. Restore the weights, sum the absolute bounds over all blocks, levels and bands, and choose $\eta$ small compared with $\epsilon$. This proves (1).

## What remains and what the computation tests

The estimates allow the entire unpaid amount to sit in a few low frequencies. In particular $T$ fixed will eventually be retained. Counting intervals cannot bound their coefficients. The [prime-weight controls](xi_perturb.md) show how even a decaying error in the alternating identity and nonnegative cell charges can coexist with a growing mode.

The [script](../experiments/xi/frequencies.py) evaluates $Z_T$ by Taylor expansion through degree 36 about the center $3/4+i(h+1/2)$. A radius $3/5$ contains the whole rectangle; with $z=(3/5)\log T$ the absolute remainder is at most $T e^z z^{37}/37!$. The raw counts use no padding. At $T=32$, multiplying the finite sum by $1+(7/4)2^{-s}$ once or twice turns a clear rectangle into a marked one. The guarantees about ordinary zeta apply to the unmodified polynomial.

At $Y=64$ the code evaluates (3) with quintic transitions ($A=2$ for this finite check only). It verifies the neighboring sums on **every** half-step against the tent values, integrates the squared log derivative exactly as a rational, and subtracts $4\pi\sum_{h=1}^H h^2|c_h|^2$ with Arb. By Parseval the difference is the entire omitted derivative energy. Multiplying by $\log 2$ and taking a square root bounds the absolute variation of the remainder on the central block. For $H=256$ the allowance is at most $1.12455772$ against full variation $5.11143666$. This checks the summation method at a hard cutoff. It does not assert that the asymptotic sparse list is small at $Y=64$.

For $X=1024$ this block is exactly the union of cells 9 through 16. On these cells the sum of the residual oscillations with weights $1+\log j$ lies between $0.335901$ and $2.673648$. The lower bound samples the endpoints and every half-step. For the upper bound write $E$ for the omitted energy. The nonconstant tail has uniform norm at most $\sqrt{E/(\pi H)}$ by Cauchy–Schwarz and $\sum_{h>H}h^{-2}\le1/H$. Pay twice this bound on every cell, with its weight. It beats the bound from total variation in this example.

### A sparse list with no largest growth rate

To test what sparsity alone buys, use the [earlier infinite model's frequencies](xi_gaps.md#controls) with explicit amplitudes:

$$
F(v)=\sum_{j\ge1} h_j^{-2}v^{b_j}\cos(h_j\log v),
\qquad h_j=2^{16j},\qquad b_j=3/4-2^{-j-2}.
$$

These are prescribed oscillations, independent of the arithmetic screen. **Only $O(\log X)$ terms** need to be retained to obtain a variation remainder $O(\sqrt X\log(2X))$: the terms with $h_j>X^{1/4}$ cost at most $O(X^{3/4}\log(2X)\sum_{h_j>X^{1/4}}1/h_j)$ by differentiating. Nevertheless the variation and the sum of cell oscillations of the full function are both at least $X^{3/4-o(1)}$ at every sufficiently large square.

To see this, set $A_j=h_j^{-2}X^{b_j}$ and on $-2\pi\le u\le0$ multiply $F(Xe^u)$ by $e^{-11u/16}$. Dropping the factors $e^{(b_j-11/16)u}$ leaves a cosine sum of squared norm $\pi\sum A_j^2$, by integer frequencies even with the phase shifts. The norm of the difference is at most $e^{\pi/8}-1$ times that norm: expand the exponentials, use orthogonality **at each order** with $|b_j-11/16|\le1/16$, and then use $|u|\le2\pi$. The series converge absolutely here. Therefore

$$
\max_{Xe^{-2\pi}\le v\le X}|F(v)|
\ge \frac{(2-e^{\pi/8})e^{-11\pi/8}}{\sqrt2}
          \left(\sum_j A_j^2\right)^{1/2}.
$$

Take any fixed $j$ and then let $j$ increase. Both costs dominate the rise in absolute value from $1/2$ to the peak. The code checks the constant exceeds $1/250$ and at $X=2^{2^{20}}$ the term $j=10$ alone in this lower bound gives a peak above $X^{0.749}$. Thus a small count leaves room for large absolute errors even when no single term grows fastest.

### Reproduction

```sh
mkdir -p build
uv run --no-project experiments/xi/frequencies.py > build/xi-frequencies.txt
uv run --no-project experiments/xi/frequencies.py --bits 512 > build/xi-frequencies-high.txt
cmp build/xi-frequencies.txt build/xi-frequencies-high.txt
cmp build/xi-frequencies.txt experiments/xi/out-frequencies.txt
```
