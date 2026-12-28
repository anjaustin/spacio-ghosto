# Bounding the prime error from a shorter Möbius list

**28 December 2026 · [The surviving frequencies](xi_frequencies.md) · [Repeated splitting](xi_amplitudes.md) · [Code](../experiments/xi/transfer.py) · [Output](../experiments/xi/out-transfer.txt)**

At $X=16{,}384$ the prime sum uses prime powers through $32{,}768$. We can recover its error from **181 Möbius values**, ordinary integer sums, and integrals. In this calculation the single sums cost only $O(\log X)$ even if we pay for each error separately. The part that can still be large is a sum over **pairs** of short entries. Allowing triples brings the list down to **32 values**. We prove upper bounds for both calculations at every scale.

## The estimates

Use the [same tent](xi_lcm.md#the-prime-powers-counted-by-a-row) $T(v)=\max(0,\min(2v-1,2-v))$, $c=\log2$, and write

$$
S(X)=\sum_n\Lambda(n)T(X/n),\quad
g(X)=\sum_n\mu(n)T(X/n),\quad M(y)=\sum_{n\le y}\mu(n).
$$

Put $Y=\sqrt{2X}$. Define

$$
V_\mu(Y)=\max_{0=n_0<\cdots<n_k=\lfloor Y\rfloor}
 \sum_i |M(n_i)-M(n_{i-1})|^2,\qquad
K_\mu(Y)=\max_{1\le y\le Y} V_\mu(y)/y .
$$

Cuts are integers, chosen after seeing the signs. This is the [squared variation](xi_streaks.md#how-much-can-the-tally-swing) applied to Möbius steps. The earlier $V_X(g)$ instead adds absolute derivatives of the tent sum. For $X\ge2$ we obtain

$$
\boxed{|S(X)-cX|\ll \log^4(2X)\,V_\mu(Y).} \tag{1}
$$

For $X=N^2$ and $I_j=[X/j,X/(j-1)]$, the [cost over all cells](xi_frequencies.md#the-upper-bounds) satisfies

$$
\boxed{C_X(g)=\sum_{j=2}^{2X}(1+\log j)
   \big(\max_{I_j}g-\min_{I_j}g\big)
   \ll \sqrt X\,\log^3(2X)\,K_\mu(Y).} \tag{2}
$$

Consequently the error in $\log P_N$ from $cN^3$ is $O(X+N V_\mu(Y)\log^4(2X))$. The actual extra bits of the [signed factorial multiple](xi_lmm_mass.md#from-the-estimates-to-integer-costs), the continuous floor error, and the sum of absolute factorial estimation charges are all $O(X\log^3(2X)K_\mu(Y))$. Use the [cell estimates](xi_frequencies.md#what-this-pays-for-in-the-integer-product) with $K_\mu\ge1$. This bypasses charging each trip up and down inside a cell.

The proofs of (1) and (2) use integer division, Fourier analysis and the classical zeta functional equation. They use no estimate for the location of nontrivial zeros, no prime number theorem, and no external volume comparison. **We have not proved $V_\mu(Y)\ll_\epsilon Y^{1+\epsilon}$ for every $\epsilon>0$.** That would supply the missing bound. We also give a more precise cost in (11) below that keeps the averages over grids instead of taking their maximum. A [second upper bound](#using-one-short-list-of-each-kind) removes the logarithmic loss by using prime powers through $Y$ as well. The [third calculation](#down-to-the-cube-root) bounds the prime error by

$$
\boxed{|S(X)-cX|\ll\sqrt X\log^8(2X)
               \,K_\mu\big((2X)^{1/3}\big)^{3/2}.}
$$

Taking a shorter list raises the power on its cost. For example if the maximum cumulative sum at length $y$ can reach $y^{0.6}$, the squared variation can reach at least $y^{1.2}$ there. At $y=(2X)^{1/3}$ the resulting allowance in this third calculation is at least of order $X^{0.6}$. The shorter length alone does not reduce that exponent.

## Why the exact weights matter

Write $\mathbf1=\sum_{n\ge1}\delta_n$ for counting measure on the positive integers and $\delta=\delta_1$. Products of measures below are multiplicative convolution: multiply the arguments. A measure $a$ acts on the tent by $(a*T)(x)=\int T(x/v)\,da(v)$. Regard arithmetic functions as atomic measures. With $\gamma$ Euler's constant put

$$
b=\Lambda-\mathbf1_{[1,\infty)}(v)\,dv+\gamma\delta,\qquad
Q=\mathbf1*T,\quad D=\mathbf1*b*T,\quad L=\mathbf1*D.
$$

For $X\ge2$, $(b*T)(X)=S(X)-cX$. The identity $\sum_{r\mid n}\Lambda(r)=\log n$ removes the prime weights from the other kernels:

$$
\begin{aligned}
I(z)&=\int_1^\infty T(z/u)\,du,\\
D(z)&=\sum_{j\le2z}\big((\log j+\gamma)T(z/j)-I(z/j)\big),\\
L(z)&=\sum_{j\le2z}D(z/j). \tag{3}
\end{aligned}
$$

The term $\gamma\delta$ is free at the large endpoint because $T(X)=0$. Its role is to cancel a linear term in $D$.

Take $a_y=\sum_{n\le y}\mu(n)\delta_n$. The remainder $\delta-\mathbf1*a_y$ is supported on integers strictly above $y$. Thus

$$
\mu=a_y+a_z-\mathbf1*a_y*a_z+
 \mu*(\delta-\mathbf1*a_y)*(\delta-\mathbf1*a_z). \tag{4}
$$

Multiply by $\mathbf1$ to check the identity. With $yz\ge2X$, the last term cannot contribute at $X$ after applying either $T$ or $\mathbf1*b*T$. Both kernels vanish at and below $1/2$. In particular, for $y=z=Y$,

$$
\begin{aligned}
g(X)&=2\sum_{m\le Y}\mu(m)T(X/m)
 -\sum_{m,n\le Y}\mu(m)\mu(n)Q(X/(mn)),\\
S(X)-cX&=2\sum_{m\le Y}\mu(m)D(X/m)
 -\sum_{m,n\le Y}\mu(m)\mu(n)L(X/(mn)). \tag{5}
\end{aligned}
$$

This is the finite inverse expansion used in classical combinatorial identities for the von Mangoldt function. We use the same short list twice and center the prime measure **before** estimating the terms. The ordinary integer sums in (3) can still be long. The number of Möbius values alone is not a runtime bound.

## The single sums cost little

For $z\ge2$ we have

$$
Q(z)=cz+O(1/z),\qquad D(z)=O(\log(2z)/z). \tag{6}
$$

Indeed for the functions $T(1/u)$ and $(\log u)T(1/u)$ the trapezoidal sum with mesh $1/z$ differs from the integral by $O(z^{-2})$. Each is compactly supported and its derivative has bounded variation: on each mesh interval bound the deviation from linear interpolation by the length times the variation of the derivative there. Thus the first estimate follows and, with $C=-\int T(v)\log v\,dv/v^2$,

$$
\sum_j (\log j)T(z/j)=cz\log z+Cz+O(\log(2z)/z).
$$

Also $\sum_j I(z/j)=z\int_0^z Q(u)\,du/u^2$. By the first estimate, the integral minus $c\log z$ has a limit and the tail from $z$ is $O(z^{-2})$. To find the limit, change variables in each summand. The integral is

$$
\int_{1/2}^{2}T(v)\left(\sum_{j\le z/v}1/j\right)\frac{dv}{v^2}
=c\log z+C+\gamma c+o(1).
$$

Substituting the limit with the stronger tail bound proves (6). Hence, for $X\ge8$, the first single sum in (5) vanishes and the second costs

$$
2\sum_{m\le Y}|\mu(m)D(X/m)|
\ll \frac{\log(2X)}{X}\sum_{m\le Y}m\ll\log(2X).
$$

## Measuring the pairs

Let $A_y(s)=\sum_{n\le y}\mu(n)n^{-s}$. Two short-list estimates will suffice:

$$
y|A_y(1)|\ll\max_{t\le y}|M(t)|,\qquad
\int_{-2R}^{2R}|A_y(it)|^2\,dt\ll R\,V_\mu(y)\quad(R\ge1). \tag{7}
$$

**The value at 1.** Choose a smooth function $f$ supported inside $(1/2,1)$ of integral 1. Put

$$
J(v)=1/v-\sum_{\ell\ge1}f(\ell v),\qquad 0<v\le1 .
$$

For every $B>0$, $|J(v)|+|vJ'(v)|\ll_B v^B$. Indeed Poisson summation leaves $-v^{-1}\sum_{k\ne0}\widehat f(k/v)$, using the Fourier kernel $e^{-2\pi i t u}$; both $\widehat f$ and its derivative decay faster than any power by integration by parts. By $\mathbf1*\mu=\delta$,

$$
y A_y(1)=f(1/y)+\sum_{n\le y}\mu(n)J(n/y).
$$

Partial summation proves the first part of (7), since $J$ has bounded variation and $M(1)=1$.

**The frequency integral.** Take $h=\log(1+1/R)$ and put

$$
E_y(R)=\frac1h\int_{\mathbb R}
 \left|\sum_{\substack{n\le y\\ e^u<n\le e^{u+h}}}\mu(n)\right|^2du.
$$

Splitting the integral into starts on a grid with spacing $h$ and averaging its shift gives $E_y(R)\le V_\mu(y)$. Each shift uses disjoint intervals. Plancherel in $u$, with Fourier kernel $e^{-itu}$, gives

$$
h E_y(R)=\frac1{2\pi}\int_{\mathbb R}
     |A_y(it)|^2\left|\frac{e^{ith}-1}{t}\right|^2dt .
$$

On $|t|\le2R$ the multiplier in absolute value is $\gg h$, since $Rh\le1$. This proves (7) with $E_y(R)$ in place of $V_\mu(y)$. In fact

$$
E_y(R)=\sum_{m,n\le y}\mu(m)\mu(n)
       \left(1-\frac{|\log(m/n)|}{h}\right)_+ . \tag{8}
$$

For $R\ge y$ only the diagonal contributes. This part of the estimate is unconditional even without any cancellation in the signs.

### The prime error

The transforms, using $x^{-s}dx/x$ for the functions and $v^{-s}$ for the measures, are

$$
H(s)=\frac{3-2^s-2^{1-s}}{s(1-s)},\quad
\mathcal D(s)=-\zeta'(s)-\frac{\zeta(s)}{s-1}+\gamma\zeta(s),\quad
\widehat L(s)=H(s)\zeta(s)\mathcal D(s). \tag{9}
$$

These follow from the tent integral and (3), initially on $\operatorname{Re}s>1$. The poles in $\mathcal D$ at 1 cancel by $\zeta(s)=1/(s-1)+\gamma+O(s-1)$. Thus $\mathcal D$ is entire. There is no reciprocal zeta in (9).

For $0\le\sigma\le2$, $R\le |t|\le2R$, $R\ge2$, we use

$$
|\zeta(\sigma+it)|\ll\sqrt R\log(2R),\quad
|\zeta'(\sigma+it)|\ll\sqrt R\log^2(2R).
$$

For $\sigma\ge1/2$ use [Euler summation](xi_screen.md#why-the-first-guarantee-holds) at $\lceil R\rceil$ and integrate the bounded sawtooth in absolute value. The sum and remainder cost $O(R^{\max(1-\sigma,0)}\log(2R))$ and differentiation costs one further log. For $\sigma\le1/2$ reflect to $1-\sigma$ with the functional equation. Stirling bounds the factor by $O(R^{1/2-\sigma})$ and its derivative by this times $O(\log(2R))$.

The double sum with $L$ in (5) is the inverse Mellin integral of

$$
X^s H(s)\zeta(s)\mathcal D(s) A_Y(s)^2 . \tag{10}
$$

Start at 2 and move to 0 at height $X^6$. The tails on the original line cost $O(X^{-4})$ by absolute convergence. The horizontal ends cost $O(X^2 Y^2\log^3(2X)/X^6)$ using $|A_Y|\le Y$. The only residue is $cX\mathcal D(1)A_Y(1)^2$, of size $O(V_\mu(Y))$ by (7).

On the new line the factor $H\zeta\mathcal D$ is $O(\log^3(2R)/R)$ on a dyadic band. The band costs $O(\log^3(2R)E_Y(R))$ by (7). Include $|t|<1$ in the first band; everything is regular there. Thus, keeping the residue separately and paying for all $R\ge Y$ by the diagonal in (8), we have

$$
|S(X)-cX|\ll
 Y\log^4(2X)+Y^2 |A_Y(1)|^2+
 \sum_{\substack{R=1,2,4,\ldots\\ R<Y}}\log^3(2R)\,E_Y(R). \tag{11}
$$

Alternatively use (7) for every band through $X^6$ to obtain (1), including the single sums since $V_\mu(Y)\ge1$. We bounded absolute integrals on the bands, with no cancellation assumed between different bands.

### The actual quotient

For the Möbius double sum in (5) the multiplier is just $H(s)\zeta(s)$. On the imaginary axis it is $O(R^{-3/2}\log(2R))$ on each band. The shift to 0 is now absolutely convergent, by (7). Use the **same cutoff** $y=\sqrt{2b}$ at all $a\le v\le b$ with $b/a\le2$ and $a$ sufficiently large. The first single sum vanishes throughout. For two arguments in this block with log distance at most $\delta\le1$, subtract the integrals. On each band this introduces a factor at most $\min(2,2R\delta)$. The change in the residue is at most $O(\delta V_\mu(y))$. Hence the oscillation between those arguments is

$$
\ll V_\mu(y)\left(\delta+
 \sum_{R=1,2,4,\ldots} R^{-1/2}\log(2R)\min(1,R\delta)\right)
\ll V_\mu(y)\sqrt\delta\log(2/\delta). \tag{12}
$$

Group $J\le j<2J$ for dyadic $J\ge2$. Use $b=X/(J-1)$ and $a=X/(2J-1)$. Here $b/a\le3$; (12) applies unchanged for this ratio once $a$ is sufficiently large, since only $2\sqrt{2b}\le a$ was needed for the vanishing single sum. Each cell has log length $\le2/J$ and $y\ll\sqrt{X/J}$. After paying for $O(J)$ cells and their weights, this group costs

$$
\ll \sqrt J \log^2(2J)V_\mu(y)
\ll \sqrt X\log^2(2J) K_\mu(Y).
$$

The bounded range near $v=1/2$ costs $O(\log(2X))$ by total variation there. Summing the groups proves (2).

## Using one short list of each kind

We can trade one copy of the short Möbius list for **centered prime weights through the same cutoff**. This gives a bound with no logarithmic loss and allows a smaller measure of the swings. For a real measure $r$ write

$$
W_p(r;Y)=\sup\left(\sum_i|r(I_i)|^p\right)^{1/p}
$$

over finite families of disjoint half-open intervals, restricting $r$ first to $[1,Y]$. For example $W_2(\mu;Y)=\sqrt{V_\mu(Y)}$. For every fixed $2\le p<4$ we have

$$
\boxed{|S(X)-cX|\ll_p W_p(\mu;Y)W_p(b;Y).} \tag{13}
$$

For $b$ a swing away from the first atom is the difference between the prime-power log sum on an interval and its length. The estimate allows, for example, the cube root of the sum of cubes of absolute changes on each side. The two factors are unknown; there is no assertion here that either has square-root size.

Let $b_Y$ be the restriction of $b$ through $Y$. Use

$$
b=\mathbf1*a_Y*b+b_Y-\mathbf1*a_Y*b_Y+
  (\delta-\mathbf1*a_Y)*(b-b_Y).
$$

At $X\ge8$ the last term and $b_Y$ vanish after applying the tent, and the first costs $O(\log(2X))$ as before. The third term uses the multiplier $H\zeta A_Y B_Y$, with $B_Y(s)=\int_{[1,Y]}u^{-s}db(u)$. Its residue costs $O(W_p(\mu;Y)W_p(b;Y))$. For the prime factor use

$$
Y B_Y(1)=\int f(v/Y)\,d(\mathbf1*b)(v)+\int_{[1,Y]}J(v/Y)\,db(v)
$$

with $f,J$ from (7). The first integral is $O(\log(2Y)/Y)$ by the proof of (6) with $T(z)$ replaced by $f(1/z)$; the second is $O(W_p(b;Y))$ by partial summation. The Möbius factor is bounded as in (7). The single sum is absorbed since $W_p(b;Y)\ge\gamma$ and $W_p(\mu;Y)\gg Y^{1/p}$ by the unit steps: at most $Y\sum_{j\ge2}j^{-2}$ integers are divisible by a square greater than one.

Move to $s=-a+it$ for $0<a<2/p-1/2$. On this line, for $r=\mu$ or $b$,

$$
\int_{-2R}^{2R}\left|\int_{[1,Y]}v^{a-it}\,dr(v)\right|^2dt
\ll_{a,p}Y^{2a}R^{2-2/p}W_p(r;Y)^2 . \tag{14}
$$

Use the same shifted grids as in (7). For a cell ending at $e^{u+h}$ and meeting $[1,Y]$, its weighted increment with weight $(v/Y)^a$ is bounded by $\min(1,e^{u+h}/Y)^a$ times the local $W_p$ on the cell. Indeed the increasing weight is an integral of indicators of terminal intervals. The local $p$th powers sum to at most the global $p$th power. For $p>2$, Hölder bounds the sum of squared weighted increments by $W_p^2$ times

$$
\left(\sum_{\rm cells}\min(1,e^{u+h}/Y)^{2ap/(p-2)}\right)^{1-2/p}
\ll_{a,p}R^{1-2/p},
$$

since the endpoints decrease geometrically with ratio $e^{-h}$ from the last intersected cell. For $p=2$ use the maximum weight 1. Averaging shifts and applying Plancherel proves (14).

The functional equation gives $|H\zeta|\ll_a R^{-3/2+a}$ on the new line. Cauchy–Schwarz using (14) on both factors costs

$$
\ll_{a,p} (Y^2/X)^a R^{1/2+a-2/p}W_p(\mu;Y)W_p(b;Y)
$$

per band. The exponent is negative and $Y^2/X=2$. The horizontal ends tend to zero at fixed $X$ by the same growth estimates, extended to $-a$ by reflection. This proves (13). The summation argument stops at $p=4$.

## Down to the cube root

Using a bound for ordinary sums of $n^{-it}$, we can handle **three** copies of a shorter list in the full prime error, without further smoothing. With two copies we can instead use a weaker measure of the swings. Put

$$
K_p(y)=\sup_{1\le u\le y} W_p(\mu;u)/\sqrt u.
$$

Thus $K_2(y)^2=K_\mu(y)$, and $K_p$ decreases with $p$. We obtain

$$
\begin{aligned}
|S(X)-cX|&\ll
 \sqrt X\,\log^8(2X)\,K_2((2X)^{1/3})^3,\\
|S(X)-cX|&\ll
 \sqrt X\,\log^6(2X)\,K_6(\sqrt{2X})^2,\\
C_X(g)&\ll
 \sqrt X\,\log^5(2X)\,K_3(\sqrt{2X})^2. \tag{15}
\end{aligned}
$$

In the second line, for example, a thousand disjoint swings of the same size at a given cutoff enter $W_6^2$ with multiplier 10, compared with 1,000 in $W_2^2$. A single large swing still enters at its full squared size.

**Short inverse.** Choose $k=2$ or $3$, $y=(2X)^{1/k}$, $m=\lfloor y\rfloor+1$. Use the polynomial

$$
Q_y(s)=A_y(s)-m A_y(1)m^{-s}.
$$

This correction at a single integer gives $Q_y(1)=0$ and leaves the list through $y$ intact. In this section $Q_y$ denotes the polynomial; $Q$ without a subscript in (3)–(6) is a tent sum. The finite inverse is

$$
F_k(s)=\sum_{j=1}^{k}(-1)^{j-1}\binom kj \zeta(s)^{j-1} Q_y(s)^j.
$$

Indeed $1-\zeta F_k=(1-\zeta Q_y)^k$ and the latter has no coefficients below $m^k>2X$. Thus $F_k$ agrees with $1/\zeta$ through $2X$. Its terms are individually entire, including at 1. For any $v\le X$ we can recover $g(v)$ by integrating $v^s H(s) F_k(s)$ on the line 2, with measure $ds/(2\pi i)$. For $S(X)-cX$ insert $\mathcal D(s)$ from (9) and take $v=X$. All omitted arguments exceed $2X$ even after that convolution.

**Size on the line $1/2$.** Write $Z=K_p(y)\log(2y)$, $p\ge2$. For $R\ge1$,

$$
\begin{aligned}
\sup_{|t|\le 2R}|Q_y(1/2+it)|&\ll Z R^{1-1/p},\\
\int_{-2R}^{2R}|Q_y(1/2+it)|^2dt&\ll Z^2 R^{2-2/p}. \tag{16}
\end{aligned}
$$

For the polynomial without its correction split into dyadic ranges $D\le n<2D$ truncated at $y$. Each range meets $O(R)$ cells on any shifted grid of spacing $\log(1+1/R)$ in log coordinates. In a cell $I$, partial summation bounds the sum with weight $n^{-1/2-it}$ by $O(D^{-1/2})$ times the local $W_p$ on that cell within the range, since the log length times $|t|$ is bounded. The local $p$th powers sum to at most $(K_p(y)\sqrt{2D})^p$. Hölder over cells gives the first bound per range, without the log. The sum of squares of the cell sums with weight $n^{-1/2}$ is $O(K_p(y)^2 R^{1-2/p})$ by the same argument. Average over grids and use Plancherel as in (7), gaining the extra factor $R$ for the second bound. Sum the norms over ranges. By the first part of (7) the correction costs $O(K_p(y))$ pointwise, which also fits (16) in mean square.

**Band costs.** On $s=1/2+it$, $R\le|t|\le2R$, include $|t|\le1$ when $R=1$. The [one-difference estimate](xi_differences.md#one-difference-the-line-at-one-half) gives $|\zeta|\ll R^{1/6}\log(2R)$ and $|\mathcal D|\ll R^{1/6}\log^2(2R)$. Shift each integral separately from 2 to $1/2$. On the horizontal ends the elementary bounds preceding (10) suffice: at most three factors grow like $\sqrt R$ times logs, $H=O(R^{-2})$ and the polynomial is bounded at fixed $X$. For the moment stop at height a power of two $U$ with $X^{10}\le U<2X^{10}$. The ends cost $O(X^2 y^k U^{-1/2}\log^6(2U))$ and the tails on 2 cost $O(X^2/U)$, using (7) for the correction.

For $2\le j\le k$, bound two factors by the integral in (16) and the rest by the supremum. For the prime error this costs at most

$$
\ll\sqrt X\, Z^j \log^{j+1}(2R)\,
   R^{-2+j/6+j(1-1/p)} . \tag{17}
$$

For $j=1$ use Cauchy–Schwarz on (16), giving the exponent $-2+1/6+3/2-1/p<0$. The exponent in (17) is zero for $(j,p)=(3,2)$ and $(2,6)$, and negative for $(2,2)$. Since $Z\gg1$, summing to $U$ proves the first two lines of (15). The calculation pays the **absolute** cost of each band in each term. For $k=4$ even $p=2$ gives a positive exponent in (17).

For $g$ take $k=2,p=3$. Omitting $\mathcal D$ leaves a band cost $O(\sqrt X\, Z^2 R^{-1/2}\log(2R))$ for $j=2$; the $j=1$ term is smaller in the power of $R$. Now we may pass to infinite height by absolute convergence. Use the upper endpoint $b$ of a group of cells in place of $X$ when choosing $y$, as in (12). Subtraction at log distance $\delta$ again supplies $\min(2,2R\delta)$. Thus the oscillation costs $O(\sqrt b\, Z^2\sqrt\delta\log(2/\delta))$. With $b=X/(J-1)$ and $\delta=2/J$ the weighted group costs $O(\sqrt X\, K_3(\sqrt{2X})^2\log^2(2X)\log^2(2J))$. Sum the groups (and use bounded variation on the bounded end) to prove the last line of (15).

## What was checked

The [program](../experiments/xi/transfer.py) computes both sides of (5) independently. For the shorter side it uses (3), with the integral $I$ evaluated in closed form. For the longer side it factors the integers to build the ordinary prime powers and forms $g$ with rationals. At $X=1024$ two different cutoffs, 16 and 128, give the same answer as using 45 twice. Flipping $\mu(2)$ in one copy breaks both identities. Doubling $\Lambda(1009)$ changes the prime error by more than 6 with **no change** to either short list: this fails precisely because the ordinary identity used in (3) is lost.

The total of the absolute discrepancies for the prime calculations is below $10^{-55}$ with Arb. This includes a second computation with the mixed identity, using a prime cutoff $2X/(\lfloor Y\rfloor+1)$ since the first missing Möbius index is $\lfloor Y\rfloor+1$. At $X=16{,}384$, three copies of the corrected list through 32 recover both tents. The expanded inverse agrees with the ordinary coefficients through $33^3-1=35{,}936$ and fails at $33^3$ by exactly the predicted amount.

At cutoff 1024 the program evaluates every dyadic grid cost $E_{1024}(R)$ for $1\le R\le1024$ by (8) and by sweeping the intervals independently. All are below the maximum squared variation 2328, computed by testing every possible last cut. The maximum sums of cubed and sixth-power changes are 27,582 and 114,318,948. [Repeated splitting](xi_amplitudes.md) treats individual frequencies. [Turning the steps through different angles](xi_twists.md) shortens the Möbius lists further, at the cost of testing them at many frequencies.

```sh
mkdir -p build
uv run --no-project experiments/xi/transfer.py > build/xi-transfer.txt
uv run --no-project experiments/xi/transfer.py --bits 512 > build/xi-transfer-high.txt
cmp build/xi-transfer.txt build/xi-transfer-high.txt
cmp build/xi-transfer.txt experiments/xi/out-transfer.txt
```
