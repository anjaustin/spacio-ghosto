# How large can a surviving oscillation be?

**28 December 2026 · [The frequency list](xi_frequencies.md) · [The two shorter sums](xi_transfer.md) · [Code](../experiments/xi/transfer.py) · [Output](../experiments/xi/out-transfer.txt)**

The [previous estimate](xi_frequencies.md#the-upper-bounds) counted the oscillations we could not discard. Here we bound their **sizes** by multiplying estimates from shorter Möbius lists. We can split a scale into two pieces, three, or a number that increases with the scale. The same frequency occurs in each shorter sum.

For the original coefficient at a fixed frequency we get an upper bound of the form

$$
X\exp\left(-c_0\frac{(\log X)\log\log\log X}{\log\log X}\right).
$$

We [derive the classical arithmetic estimate used here](xi_differences.md) from differences of the phases $t\log n$ and the Euler product. The rate improves on applying that estimate directly to the long list. The exponent of $X$ in this bound still tends to **one**. We need it at most $1/2+o(1)$ at a fixed frequency. We have no independent proof of that saving. Stronger classical zero-free regions are available; we make no claim that this rate is a record.

We also obtain a [fixed power saving](#when-the-average-can-be-wider) for an average over a wider range of scales using only a **fixed length** of Möbius list at each frequency. We spell out what averaging changes. Finally we [sum the absolute costs](#all-frequencies-and-absolute-errors) for the original windows. A [separate argument](xi_twists.md) bounds each possible zero term without widening the window.

## A bound using only finite shorter sums

Keep $T,g,S$ and $c=\log2$ from the [two-list calculation](xi_transfer.md#the-estimates). Use a fixed real cutoff $w$ supported on $[1/2,4]$ and equal to 1 on $[1,2]$, with the smoothness specified below. Define, for real $h$ and $X\ge4$,

$$
\begin{aligned}
G_h(X)&=\frac1{2\pi}\int w(z)g(Xz)z^{-ih}\frac{dz}{z},\\
P_h(X)&=\frac1{2\pi}\int w(z)(S(Xz)-cXz)z^{-ih}\frac{dz}{z}.
\end{aligned}
$$

At integer $h$, $G_h$ is the coefficient [(3) of the previous calculation](xi_frequencies.md#choosing-the-list) with this choice of cutoff. Take $a>0$ fixed. On the shorter list record

$$
M_h(u)=\sum_{n\le u}\mu(n)n^{-ih},\qquad
B_h(Y)=1+\sup_{1\le u\le Y}(u/Y)^{a/2}|M_h(u)|.
$$

Take any $k\ge2$ and real $Y_j\ge1$ with $\prod_{j=1}^k Y_j=8X$. For $R=2+|h|$ and a constant $C_a$ independent of the split, $k,h,X$, we have

$$
\boxed{
\begin{aligned}
|G_h(X)|&\le (C_a k^{3+2a})^k
  R^{(k-1)(1/2+a)-2}\prod_{j=1}^k B_h(Y_j),\\
|P_h(X)|&\le (C_a k^{3+2a})^k
  R^{k(1/2+a)-2}\log(2kR)\prod_{j=1}^k B_h(Y_j).
\end{aligned}} \tag{1}
$$

This estimate uses the ordinary arithmetic identities and the functional equation, with **no assumption on the zeros or on Möbius cancellation**. For two equal lists at a fixed frequency the bound is a constant times $B_h(\sqrt{8X})^2$. For four equal lists it uses fourth powers of sums through $(8X)^{1/4}$. Taking more pieces also raises the cost of each piece, as the explicit factor in (1) shows.

## Removing the pole without changing the first entries

Let $A_Y(s)=\sum_{n\le Y}\mu(n)n^{-s}$. We will use

$$
Q_Y(s)=A_Y(s)-Y^{1-s}A_Y(1)\int_1^2 v^{1-s}\,dv. \tag{2}
$$

The second term is supported on $[Y,2Y]$ as a Mellin transform of a measure: use $Y A_Y(1)v\,dv$ at argument $Yv$. Thus $Q_Y(1)=0$ and the coefficients below $Y$ have not changed. The continuous correction is useful for large frequencies because the integral decays like $1/(1+|t|)$ on $s=-a+it$.

On that line,

$$
|Q_Y(-a+it)|\le C_a Y^a(1+|t-h|) B_h(Y). \tag{3}
$$

For $A_Y$ use partial summation with $M_h(u)$ against $u^{a-i(t-h)}$. The integral costs at most a constant times $(a+|t-h|)Y^{a/2} B_h(Y)\int_1^Y u^{a/2-1}\,du$. For the correction use the [identity for $J$](xi_transfer.md#measuring-the-pairs):

$$
Y A_Y(1)=f(1/Y)+\sum_{n\le Y}\mu(n)n^{-ih}\, n^{ih} J(n/Y).
$$

Here $J(v)$ and $vJ'(v)$ decay faster than any power as $v\downarrow0$. Partial summation against $u^{ih}J(u/Y)$ therefore bounds $Y|A_Y(1)|$ by $C_a(1+|h|)B_h(Y)$. Since $(1+|h|)/(1+|t|)\le1+|t-h|$, this gives (3).

## Repeated splitting

Write $Q_j=Q_{Y_j}$. Start in the domain of absolute convergence. By expanding the product,

$$
\frac1{\zeta(s)}
=\sum_{\varnothing\ne J\subseteq\{1,\ldots,k\}}
 (-1)^{|J|-1}\zeta(s)^{|J|-1}\prod_{j\in J}Q_j(s)
+\frac1{\zeta(s)}\prod_{j=1}^k(1-\zeta(s)Q_j(s)). \tag{4}
$$

Each factor in the last product is supported at arguments $\ge Y_j$ by Möbius inversion. Consequently the entire last term is supported at arguments $\ge8X$. Even after convolution with the measure of transform $\mathcal D(s)$ in [(9)](xi_transfer.md#the-prime-error), whose support starts at 1, it contributes zero to either reading. Indeed $T(Xz/n)=0$ for $n\ge8X$ and $z\le4$, including the endpoint. For $P_h$ use $\mathcal D(s)/\zeta(s)$, since $Xz\ge2$.

Let $\widehat w(s)=\int w(z)z^s dz/z$. For a subset of size $j$ the contribution to $G_h$, apart from the sign and normalization, is

$$
\frac1{2\pi i}\int_{(2)} X^s H(s)\widehat w(s-ih)
       \zeta(s)^{j-1}\prod_{l\in J} Q_l(s)\,ds ,
\qquad H(s)=\frac{3-2^s-2^{1-s}}{s(1-s)}.
$$

For $P_h$ include $\mathcal D(s)$ as another factor. Each retained integrand is entire: the $j$ corrections supply at least $j$ zeros at 1 against at most $j-1$ poles; $H$ and $\mathcal D$ have removable singularities there. This is why the last term in (4) was removed by support **before** moving any line.

### A cutoff usable for all numbers of pieces

Take a nonnegative smooth bump of integral 1 in log coordinates, supported on $[-d,d]$, $d=(\log2)/4$. Convolve it with the indicator of $[-d,\log2+d]$ to obtain $w(e^u)$. For the bump use the distribution of the sum of independent variables uniform on $[-b_j,b_j]$, $b_j=6d/(\pi^2j^2)$ for $j\ge1$. The support claim follows from $\sum b_j=d$. Its transform at $s$ is $\prod_j \sinh(b_js)/(b_js)$. On $-a\le\operatorname{Re}s\le2$ each factor is bounded by

$$
e^{(2+a)b_j}\min\{1,1/(b_j|\operatorname{Im}s|)\}.
$$

There are $\gg\sqrt{|t|}$ indices with $b_j |t|\ge2$ at large $|t|$. The transform therefore decays as $O_a(e^{-c_1\sqrt{|t|}})$ for some $c_1>0$. Fourier inversion with all derivatives shows the distribution has a smooth density. The indicator contributes only a bounded factor, giving the same estimate for $\widehat w$. This cutoff is admissible in the previous [frequency estimates](xi_frequencies.md#why-a-clear-interval-gives-cancellation). The earlier numerical quintic was used for finite checks only.

### Paying for all subsets

Move to the line $-a$, using the decay just proved. There $|H(s)|\ll_a(1+|t|)^{-2}$, while the functional equation and absolute convergence on $1+a$ give

$$
|\zeta(s)|\ll_a(1+|t|)^{1/2+a},\qquad
|\mathcal D(s)|\ll_a(1+|t|)^{1/2+a}\log(2+|t|).
$$

For bounded $t$ use continuity, and for large $t$ use Stirling also on the derivative of the functional-equation factor. The size cost from the lengths in (3) is

$$
X^{-a}\prod_{l\in J}Y_l^a=8^a\prod_{l\notin J}Y_l^{-a}.
$$

In particular it never increases with an omitted length. For fixed $k,h$ and equal lengths, all **proper** subsets together are $O_{A,k,h}(X^{-A})$ for every fixed $A$: take $a$ sufficiently large just on those integrals and use $B_h(Y_l)\le 1+Y_l$. This statement is about a smooth reading; the [original tent](xi_transfer.md#the-single-sums-cost-little) has a different error estimate.

For the uniform bound put $u=t-h$. Use $1+|t|\le R(1+|u|)$, $(1+|t|)^{-1}\le2(1+|u|)/R$ and $B_h(Y_l)\ge1$. After extracting the indicated power of $R$ in (1) and $\prod_l B_h(Y_l)$, the remaining integral is bounded by $C_a^k$ times

$$
\int_{\mathbb R} (1+|u|)^{k(3/2+a)+2} e^{-c_1\sqrt{|u|}}du,
$$

with one additional $\log(2R(1+|u|))$ in the prime case. Substituting $\sqrt{|u|}$ gives a gamma integral. Stirling bounds it by $(C_a k^{3+2a})^k$, with an extra $O_a(\log(2kR))$ for the logarithm (or bound $\log(1+|u|)$ by $1+|u|$ and absorb the polynomial in $k$ in $C_a^k$). The at most $2^k$ subsets are paid for by increasing $C_a$. This proves (1).

## A saving for individual coefficients

Use the [bound for the ordinary Möbius sum](xi_differences.md#the-arithmetic-saving). Partial summation with $n^{-ih}$ and splitting at $\sqrt Y$ give, for $Y\ge4$,

$$
B_h(Y)\ll R Y\exp(-c_3\sqrt{(\log Y)\log\log Y})
$$

for some $c_3>0$. In (1) set $a=1$, $L=\log(8X)$, $D=\log R+\log L$ and

$$
k=\left\lfloor L\log D/(C D^2)\right\rfloor,\qquad Y_j=\exp(L/k).
$$

When $k\ge2$, the factors beyond $8X$ together cost at most

$$
\exp\{C_4 kD-c_3 k\sqrt{(L/k)\log(L/k)}\}.
$$

Choose the fixed $C$ large enough that $c_3\sqrt C>C_4+1$. Indeed $L/k\ge CD^2/\log D$ and $\log(L/k)\ge\log D$. Since $k\ge L\log D/(2CD^2)$, we have proved

$$
\boxed{|G_h(X)|+|P_h(X)|
 \ll X\exp\left(-c_5 L\frac{\log D}{D}\right)}
 \qquad (k\ge2). \tag{5}
$$

The range includes every fixed $h$, or even $|h|\le(\log X)^B$ for any fixed $B$ once $X$ is sufficiently large. In this latter range the only Möbius estimates needed are through $\exp(O_B((\log\log X)^2/\log\log\log X))$. Summing the **absolute** bounds over these integer frequencies, including the factor $|h|$ for a log derivative, preserves $O_B(X\exp(-c_B L\log\log L/\log L))$ with a smaller constant.

For any fixed $1/2<\beta<1$ the allowance in (5) eventually exceeds $X^\beta$ even at one fixed frequency. The loss comes from paying the high moments of the tail of $\widehat w$ in (1) as we split into more pieces.

## When the average can be wider

One way to see the effect of that cost is to average across **more scales** each time we add a piece. We can then get a fixed saving in the exponent for each fixed frequency. This is a different measurement. It controls a signed average and does not control the sum of the absolute errors inside that average.

Let $\kappa$ be the even probability density constructed above from the independent uniform variables, supported on $[-d,d]$. Write $\kappa^{*k}$ for its $k$-fold additive convolution. For $f=g$ or $f(v)=S(v)-cv$ measure

$$
\mathcal A_h(f;X,k)=\int_{\mathbb R} f(Xe^u)
     e^{-(1/2+ih)u}\kappa^{*k}(u)\,du .
$$

Put $D_0=\log(e^e+|h|)$, $b=C D_0^2/\log D_0$ for a sufficiently large absolute constant $C$, $k=\lfloor\log(2X)/b\rfloor$. For $k\ge2$,

$$
\boxed{
|\mathcal A_h(f;X,k)|\ll X^{\,1-c_6(\log D_0)/D_0}.} \tag{6}
$$

In particular the exponent is bounded away from 1 at fixed $h$. To prove this choose equal $Y=e^d(2X)^{1/k}$ in (4). Since $Y^k=2X e^{kd}$, the support argument still removes the remainder. Also $Xe^{-kd}\ge2$ for this choice of $C$ and $k\ge2$. The Möbius lists have length at most $e^{d+2b}$, independent of $X$ at fixed $h$.

Use the same integrals on the line $-1$, replacing $\widehat w(s-ih)/(2\pi)$ by

$$
\left(\int \kappa(u)e^{(s-1/2-ih)u}du\right)^k .
$$

Its magnitude is at most $C_7^k e^{-c_7 k\sqrt{|t-h|}}$. The cost $X^{-1}Y^j$ is at most $2e^{kd}$. All polynomial powers in $1+|t-h|$ in the integral are now absorbed at cost $O(C_8^k)$: reserve one half of the exponential for integration and maximize $(1+v)^4 e^{-(c_7/2)\sqrt v}$ once. A logarithm may be absorbed separately. Including all subsets, the result is at most $(C_9 R^{3/2} B_h(Y))^k\log(2R)$. Substituting the short sum estimate before (5) and $Y^k=2X e^{kd}$ gives

$$
\ll X\exp\{C_{10}kD_0-c_3 k\sqrt{b\log b}\}.
$$

Increasing $C$ and using $k\ge\log(2X)/(2b)$ proves (6).

**Test on one persistent pattern.** For $f(v)=v^{\beta+ih}$ this average is exactly

$$
X^{\beta+ih}\left(\int\kappa(u)\cosh((\beta-1/2)u)\,du\right)^k .
$$

The factor in parentheses is at least 1. A pattern at the chosen frequency survives intact or grows. A pattern at a *different* frequency has an extra phase inside the integral; several patterns can cancel. This example applies the averaging operator only. It makes no claim that the model obeys the arithmetic bound (6). Even for an isolated pattern the exponent on the right of (6) is far above $1/2$.

## All frequencies and absolute errors

There is a second way to estimate the original coefficients, using the [zero-free region and reciprocal estimates](xi_differences.md#from-4-to-a-bound-for-the-reciprocal) directly. It keeps the factor $R^{-2}$ for **every** $h$, which is important for total costs:

$$
|G_h(X)|+|P_h(X)|
 \ll \frac{X}{R^2}\,D\exp\left(-c_{11} L\frac{\log D}{D}\right),
\qquad D=\log R+\log L . \tag{7}
$$

To see this, start at 2 with the multipliers $H(s)/\zeta(s)$ and $H(s)\mathcal D(s)/\zeta(s)$ and the same $\widehat w(s-ih)$. The prime multiplier has no pole at 1 by the centering in [(9)](xi_transfer.md#the-prime-error). For $|t-h|\le B L^2$ and $1-c_{12}(\log D)/D\le\sigma\le 2$ the two quotients $1/\zeta$ and $\mathcal D/\zeta$ are $O_B(D)$, with $c_{12}>0$ sufficiently small depending on fixed $B$. Indeed $\log(2+|t|)\ll_B D$ in this box, and the compact range, including 1, uses regularity. On this strip $|H|\ll(1+|t-h|)^2/R^2$. Choose $B$ sufficiently large that the two horizontal sides and original tails cost $O(X^{-2}/R^2)$ using $e^{-c_1\sqrt{|t-h|}}$ and the bounded quotients on 2. On the horizontal sides one can use $O_B(D)$ when $D\le X$, and when $D>X$ simply use the direct estimate below for (7) instead of shifting. The new vertical integral gives (7). For $D>X$, the elementary $O(X\log(2X)/R^2)$ follows by two integrations by parts per tapered tent and $\Lambda(n)\le\log n$, including the smooth centering term. This suffices since $L(\log D)/D$ is bounded in this case.

For both measurements the sum of absolute coefficient sizes, and for $g$ also the original [weighted variation and cell cost](xi_frequencies.md#the-upper-bounds) at $X=N^2$, satisfy

$$
\boxed{
\sum_{h\in\mathbb Z} (|G_h(X)|+|P_h(X)|)
+V_X(g)+C_X(g)
\ll X\exp(-c_{13}\sqrt{L\log L}).} \tag{8}
$$

For $R\le U=\exp(\sqrt{L\log L})$ use (7), where $L(\log D)/D\gg\sqrt{L\log L}$ for large $L$. Even including one factor $R$ for a log derivative, summing costs only polynomial factors in $L$ beyond the exponential. For $R>U$ use the direct bound, which totals $O(X\log(2X)/U)$ without a derivative. For the differentiated $g$ series, Parseval and Cauchy–Schwarz bound the integral of the absolute derivative of that tail on the central block by $O(X/\sqrt U)$ since $\sum_{n>U}n^{-2}\ll1/U$. Use this block calculation with its own scale on $[Y,2Y]$ for dyadic $Y\ge\sqrt X/2$ through $X$, including any last partial block. The weights cost at most $O(\log(2X))$. The remaining portion costs $O(\sqrt X\log(2X))$ by $|g'|\ll1$. Finally $C_X(g)\ll V_X(g)$ by integrating on each cell with its own weight. This proves (8), paying absolute costs even when a frequency is kept at many scales.

In particular the original prime error at $X$ is bounded by (8) by Fourier inversion at $z=1$. For $X=N^2$, the [integer estimates](xi_transfer.md#the-estimates) then give

$$
|\log P_N-cN^3|+\log(B_N/P_N)
\ll N^3\exp(-c_{14}\sqrt{(\log N)\log\log N})
$$

for large $N$. This is an independent derivation of a subexponential saving. The [stronger classical input used for the prime merges](xi_merges.md#how-much-does-taking-a-signed-sum-lose) would also improve the rate here via the direct partial summation argument for $g$ and the corresponding prime number theorem. Neither rate reaches a fixed power saving on the original windows.

## Checks

The [script](../experiments/xi/transfer.py) checks (2) at 1 with four cutoffs and the expanded product at a zeta zero, an ordinary point to the right of the critical line, and $-1+1009i$. The check multiplies (4) by $\zeta$ before evaluating; it never divides by a ball containing zero.

For an exact support test, use a discrete correction $-(y+1)A_y(1)$ at $y+1$ in place of the continuous one. This tests the algebra and the endpoint, without claiming the uniform frequency decay of (2). For two, three and four unequal integer cutoffs the program expands all subsets with rationals. It recovers every Möbius coefficient strictly below $\prod_j(y_j+1)$ and checks the **nonzero** error at that product against the product of the first missed coefficients. See [reproduction and the direct comparison](xi_transfer.md#what-was-checked).
