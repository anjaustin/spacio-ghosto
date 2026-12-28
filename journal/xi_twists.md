# Bounding the oscillations one at a time

**28 December 2026 · [Choosing the frequencies](xi_frequencies.md) · [Untwisted sums](xi_transfer.md) · [Repeated splitting](xi_amplitudes.md) · [Code](../experiments/xi/twists.py) · [Output](../experiments/xi/out-twists.txt)**

Take the ordinary Möbius signs through a cutoff $y$. For each frequency $h$ on the earlier list, turn the $n$th step through angle $-h\log n$ before adding it. Measure the largest distance reached, dividing by the square root of the number of steps taken so far. Call the result $K_h(y)$:

$$
K_h(y)=\max_{1\le m\le y}\frac1{\sqrt m}
            \left|\sum_{n\le m}\mu(n)n^{-ih}\right|.
$$

The maximum uses integer $m$. We can now bound the **sum of the absolute sizes of the zero terms** in the prime calculation using these distances only through $X^{1/10}$. Each zero is charged separately, even if two give opposite answers at $X$. There are also bounds for the original Möbius coefficients and what they cost in the factorial quotient.

| What is bounded at scale $X$ | Frequencies to test | Möbius cutoff | Power on the largest distance |
|---|---|---:|---:|
| Sum of absolute prime contributions | Cell list | $X^{1/10}$ | 10 |
| All factorial cell oscillations | Cell list | $(8X)^{1/8}$ | 8 |
| Weighted absolute variation | Variation list | $(8X)^{1/5}$ | 5 |

In each row multiply the indicated power by $O_\epsilon(X^{1/2+\epsilon})$. For example at $X=10^{20}$ the first row uses just the first 100 Möbius values, potentially at many different angles. This example illustrates the cutoff only; the constants in the bound are not calibrated for that scale.

We have **no independent bound** showing that the largest distance grows more slowly than every positive power of $X$. This is important even if a single frequency is responsible. For instance $K_h(y)$ of order $y^{0.1}$ at $y=X^{1/10}$ would leave an allowance of order $X^{0.6+\epsilon}$ in the first row. Taking a short list to a high power can preserve the whole problem.

## Precise bounds

Use the two sets of integer frequencies $\mathcal H_C,\mathcal H_V$ in [the finite selection rule](xi_frequencies.md#choosing-the-list), including 0 and both signs, with mesh $\eta$ sufficiently small in terms of $\epsilon$. The same sets work on all the dyadic blocks. Put $K_{\mathcal H}(y)=\max_{h\in\mathcal H}K_h(y)$. The sets use only finite sums of $n^{-s}$ and interval tests. They can also be enlarged. The counts are at most $O_\epsilon(X^{(2\sqrt3-3)/4+\epsilon})$ for the cells and $O_\epsilon(X^{21-12\sqrt3+\epsilon})$ for variation. Forming the lists and testing many frequencies can still take substantial work.

Write $\rho=\beta+i\gamma$ for a nontrivial zeta zero, and $H(s)=(3-2^s-2^{1-s})/(s(1-s))$ for the tent transform. With the [same costs and conventions](xi_frequencies.md#the-upper-bounds), we prove

$$
\boxed{
\begin{aligned}
\sum_\rho |H(\rho)| X^\beta
 &\ll_\epsilon X^{1/2+\epsilon} K_{\mathcal H_C}(X^{1/10})^{10},\\
C_X(g)&\ll_\epsilon X^{1/2+\epsilon} K_{\mathcal H_C}((8X)^{1/8})^8,\\
V_X(g)&\ll_\epsilon X^{1/2+\epsilon} K_{\mathcal H_V}((8X)^{1/5})^5 .
\end{aligned}} \tag{1}
$$

The first line counts zeros with multiplicity. It controls $|S(X)-X\log 2|$ up to $O(X^{-2})$ by the [explicit formula](xi_lcm.md#why-the-quarter-is-enough-on-rh). The second controls the [actual extra bits of the factorial quotient](xi_frequencies.md#what-this-pays-for-in-the-integer-product) after multiplying by $N=\sqrt X$ and adding $O(X\log(2X))$. The first line bounds the unmodified prime sum. It involves no average over $X$.

## What one zero forces at every cutoff

For $y\ge2$ use the [centered short inverse](xi_amplitudes.md#removing-the-pole-without-changing-the-first-entries)

$$
A_y(s)=\sum_{n\le y}\mu(n)n^{-s},\qquad
Q_y(s)=A_y(s)-y^{1-s} A_y(1)\int_1^2 v^{1-s}\,dv .
$$

In particular $Q_y(1)=0$. For any real $h$,

$$
|Q_y(1/2+it)|\ll (1+|t-h|)K_h(y)\log(2y). \tag{2}
$$

For the sum, use partial summation against $u^{-1/2-i(t-h)}$, with prefix bound $K_h(y)\sqrt u$. For the correction the [smooth identity for $J$](xi_transfer.md#measuring-the-pairs) gives $y|A_y(1)|\ll (1+|h|)\sqrt y K_h(y)$ by partial summation against $u^{ih}J(u/y)$. Both $J(v)$ and $vJ'(v)$ are bounded. The integral in the correction costs $O(1/(1+|t|))$. This gives (2) at the **same twist**, with no factor of $|h|$ left.

Fix an integer $h$ and define a local average

$$
Z_h=1+\int_{\mathbb R}\frac{|\zeta(1/2+it)|}{(1+|t-h|)^{20}}\,dt .
$$

For **every** zero $\rho$ with $|\gamma-h|\le1$, we claim

$$
\boxed{\quad y^{\beta-1/2}\ll \log^2(2y)\,K_h(y) Z_h
         \qquad(y\ge2).\quad} \tag{3}
$$

This does not require that $\rho$ have the largest real part or be simple or separated from any other zero. It even works if the supremum of the real parts is not attained.

**Proof.** If $\beta\le1/2+1/\log(2y)$ the left side is bounded and $K_h,Z_h\ge1$. Otherwise use the weight $(1-u)_+^{24}$ for $u>0$ with transform

$$
\Phi(w)=\frac{24!}{w(w+1)\cdots(w+24)}
       =\int_0^1 (1-u)^{24}u^{w-1}\,du\qquad(\operatorname{Re}w>0).
$$

The measure for $\zeta Q_y$ has mass 1 at 1 and no other support below $y$. This follows by ordinary divisor inversion; the continuous correction starts at $y$. Consequently

$$
(1-1/y)^{24}=\frac1{2\pi i}\int_{(2)}
   \zeta(s)Q_y(s)y^{s-\rho}\Phi(s-\rho)\,ds . \tag{4}
$$

Move to the line $1/2$. The singularity at $1$ is removable by the correction; the only crossed pole of $\Phi$ is at $\rho$, with residue 1, and $\zeta(\rho)=0$. All other poles of $\Phi$ are to the left. The horizontal integrals vanish by polynomial growth on this strip and the 25 factors in the denominator. On the new line

$$
|\Phi(s-\rho)|\ll \log(2y)(1+|t-h|)^{-25}
$$

since $|s-\rho|\ge 1/\log(2y)$ and the other 24 factors stay away from zero. Insert (2) and use $(1-1/y)^{24}\ge2^{-24}$ to prove (3). There is no division by $\zeta'(\rho)$. At an ordinary point $\rho$ in this strip the shift instead contributes $\zeta(\rho)Q_y(\rho)$, which can pay for the whole left side.

For a single possible frequency, the [one-difference bound](xi_differences.md#one-difference-the-line-at-one-half) gives $Z_h\ll (2+|h|)^{1/6}\log(2+|h|)$. Equation (3) holds at **any fixed cutoff** $y$, though it can be vacuous for small $y$. To see the strength available from the arithmetic saving, write $D=\log(e^e+|h|)$ and choose $y=\exp(C D^2/\log D)$. The [short sum estimate](xi_differences.md#the-arithmetic-saving) and partial summation, using the trivial bound through $\sqrt y$, give

$$
K_h(y)\ll (2+|h|)\sqrt y\exp(-c\sqrt{(\log y)\log\log y}).
$$

For a sufficiently large fixed $C$, (3) then gives $\beta\le 1-c'(\log D)/D$. This recovers the scale of the zero-free region used to estimate the short sums. It does not expand that region. In particular the term of one persistent prime oscillation is limited by a fixed power below 1 at a fixed height. The exponent obtained this way remains above $1/2$.

**A fixed frequency with no logarithmic loss.** If $\beta>1/2$, one can move (4) farther to $1/4$ without crossing any more poles. Set $M_h(m)=\sum_{n\le m}\mu(n)n^{-ih}$ and

$$
K_h^\circ(y)=\max_{1\le m\le y}(m/y)^{1/8}|M_h(m)|/\sqrt m .
$$

On the new line partial summation gives $|Q_y(1/4+it)|\ll y^{1/4}(1+|t-h|)K_h^\circ(y)$. Indeed the prefix bound is $y^{1/8}u^{3/8}K_h^\circ(y)$, so the integral for the polynomial uses $u^{-7/8}$ in place of $1/u$. The same bound for the correction follows from the smooth identity above. Now $\Phi$ needs no factor of $\log(2y)$, and $|\zeta(1/4+it)|\ll(2+|t|)^{1/2}\log(2+|t|)$ by reflection. Consequently

$$
y^{\beta-1/2}\ll (2+|h|)^{1/2}\log(2+|h|)\,K_h^\circ(y).
$$

In particular one fixed exception would force $\max_{m\le y}|M_h(m)|/\sqrt m\gg_h y^{\beta-1/2}$ at **every** large cutoff. We keep (3) for summing over many heights because its dependence on height is better.

## Why ten copies are affordable

For a dyadic band $R\le h<2R$ of positive integers and $0\le j\le10$ we have

$$
\sum_{R\le h<2R} Z_h^j
\ll_\delta R^{1+\max(0,j-4)/6+\delta}\qquad(\delta>0). \tag{5}
$$

For $j=4$, apply Hölder with the integrable weight defining $Z_h$. The sum of translates of the weight is bounded, so the part on $[R/2,3R]$ costs $O_\delta(R^{1+\delta})$ by the [fourth moment proved here](xi_screen.md#the-fourth-moment-used-here). The tails are bounded even after summing by the pointwise estimate above. Smaller powers follow since $Z_h\ge1$; for larger powers use the pointwise estimate on the remaining factors. The same proof bounds the sum of the integrals of $|\zeta|^j$ with these weights. At $j=10$ the exponent before $\delta$ is exactly 2; the tent supplies $R^{-2}$.

There are $O(\log(2+|h|))$ zeros in $h\le\gamma<h+1$ with multiplicity. For example at large $h$ apply Jensen on the disc centered at $2+i(h+1/2)$ of radius 3. The interval in the strip fits inside radius $5/2$, the center value is bounded below by the Euler product, and the outer maximum is polynomial by Euler summation and reflection. Use compactness at bounded heights.

Take $y=X^{1/10}$ for sufficiently large $X$. At each retained $h$ use (3) to the tenth power. Since $|H(\rho)|\ll R^{-2}$, the total on a band of retained frequencies is

$$
\ll \sqrt X\,\log^{20}(2X)\,K_{\mathcal H_C}(y)^{10}
   R^{-2}\log(2R)\sum_{R\le h<2R}Z_h^{10}.
$$

Equation (5) pays for this through height $\sqrt X$. Use (3) directly at $h=0$ and conjugation for negative heights. The whole tail above $\sqrt X$ costs $O(\sqrt X\log(2X))$ by the unit count and $\beta\le1$.

The unit count also makes the [unconditional saving for the prime error](xi_amplitudes.md#all-frequencies-and-absolute-errors) valid after putting absolute values around the **individual zero terms**. With $L=\log(8X)$ split at $U=\exp(\sqrt{L\log L})$. Below $U$ the preceding zero-free region gives $X^\beta\ll X\exp(-c\sqrt{L\log L})$ and the weights $|H(\rho)|$ have bounded sum. The entire upper tail costs $O(X\log(2U)/U)$. This saving still permits any one fixed $\beta<1$ eventually.

**Omitted frequencies.** This step allows exactly the smaller **cell list**. For $h=\lfloor\gamma\rfloor$ at level $b$ in the [finite screen](xi_frequencies.md#choosing-the-list), $\beta\le b+\eta$ because the rectangle test covers that ordinate. All the small bands are retained. On an intermediate band at level $b$ there are $O_\eta(X^{2\eta}R^{d(b)})$ such integers, $d(b)=3(1-b)/(2-b)$. If omitted,

$$
R>X^{(b-1/2)/(1+b(1-d(b)))},\qquad
1+b(1-d(b))\le2-d(b).
$$

Thus the absolute contribution at that level is

$$
\ll_\eta X^{3\eta}X^b R^{-2+d(b)}\log(2R)
\ll_\eta X^{1/2+3\eta}\log(2R).
$$

Take $\eta,\delta$ sufficiently small compared with $\epsilon$ and sum over bands and levels. This proves the first line of (1).

## The original Fourier coefficients

Use $G_h(B)$ from [the fixed-window calculation](xi_amplitudes.md#a-bound-using-only-finite-shorter-sums), with $B$ the lower endpoint of a dyadic block. Use $k=5$ or 8 equal lengths $y=(8B)^{1/k}$. For a subset of frequencies $\mathcal H$ in $R\le h<2R$ the bound is

$$
\sum_{h\in\mathcal H}|G_h(B)|
 \ll_\delta \sqrt B\,\log^k(2B)\,K_{\mathcal H}(y)^k
         R^{-1+(k-5)/6+\delta} . \tag{6}
$$

Take $B$ large enough that $y\ge2$ and omit empty groups. The [subset expansion](xi_amplitudes.md#repeated-splitting) removes the remainder by support, and all its other integrands are entire. Shift them to $1/2$. In a term with $j$ factors, apply (2) to each factor and use $|H(1/2+it)|\ll R^{-2}(1+|t-h|)^2$. The smooth window transform absorbs all these polynomial losses and leaves a weight $O((1+|t-h|)^{-20})$. Use (5) in its integral form with exponent $j-1\le k-1$ on $\zeta$. The largest resulting exponent gives (6). This proof applies also for the finite-smoothness windows of the previous construction with at least 32 continuous derivatives. It does not rely on a sum over reciprocals of derivatives at zeros.

The [previous projection estimate](xi_frequencies.md#the-upper-bounds) already pays $O_\epsilon(X^{1/2+\epsilon})$ for the omitted terms. For the retained terms:

* For variation take $k=5$ and $\mathcal H$ from the variation list in each band. The log derivative costs $O(R)$ per coefficient, canceled by $R^{-1}$ in (6).
* For the cells take $k=8$ and the cell list. With $J=X/B$ there are $O(J)$ cells meeting this block. A single exponential of unit amplitude has total oscillation there $O(\min(J,R))$, by counting cells or integrating its absolute derivative. Now $\min(J,R) R^{-1/2}\le\sqrt J$, and $\sqrt{BJ}=\sqrt X$.

Restore the logarithmic weights and sum the absolute bounds over bands and blocks, taking $\delta$ small and using the previous projection estimate with a smaller error exponent if needed. The constant terms used to join blocks cost nothing on the pieces. The bounded initial blocks can be paid for directly by total variation. This proves the remaining lines of (1).

## Numerical checks

The [script](../experiments/xi/twists.py) computes every prefix at seven frequencies through 256 and checks the partial summation in (2). It also checks the shifted squares behind the exponential sum estimate. The [companion script](../experiments/xi/transfer.py) tests the exponents as fractions and expands short inverses with 5, 8 and 10 copies.

For the contour shift we change the product to $Z(s)=\zeta(s)(1+(7/4)2^{-s})^q$, $q=0,1,2$. Use the inverse coefficients of this product through $y=8$ and the same continuous correction at 1. At $\rho=(\log(7/4)+i l\pi)/\log2$ with $l=1,3$, the new factor inserts zeros of equal real part for $q=1$, with a double insertion for $q=2$. We use these variants to test (4) and its residue alone. The arithmetic bounds for the original coefficients do not follow for the variants.

On the line $s=1/2+i(\gamma+v)$ integrate over $|v|\le96$ with Arb. For the tails Euler summation gives $|\zeta(s)|\le |s/(s-1)|+2|s|\le4|v|$ there. The added factors cost at most 9 together and $|Q_y(s)|\le7\sum_{n\le8}|a_n|$ for the inverse coefficients $a_n$, directly from the definition. Also $|y^{s-\rho}|\le1$ and $|\Phi(s-\rho)|\le24!|v|^{-25}$. The combined absolute tail after division by $2\pi$ is at most

$$
4\cdot9\cdot7\left(\sum_{n\le8}|a_n|\right)\frac{24!}{23\cdot96^{23}} .
$$

We compare the integral plus the residue with $(7/8)^{24}$. The ordinary product is the control: omitting its residue changes the answer by more than 1. For the simple and double insertions the residue vanishes. The sum of absolute errors for all four integrals, including the tails, is below $10^{-15}$. The computations check specific identities; the bounds at arbitrary scales are the hand arguments above.

```sh
mkdir -p build
uv run --no-project experiments/xi/twists.py > build/xi-twists.txt
uv run --no-project experiments/xi/twists.py --bits 512 > build/xi-twists-high.txt
cmp build/xi-twists.txt build/xi-twists-high.txt
cmp build/xi-twists.txt experiments/xi/out-twists.txt
```
