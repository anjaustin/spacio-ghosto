# How long can the losing streaks be?

**27 December 2026 · [The LCM product](xi_lcm.md) · [Why 23?](xi_locate.md) · [Code](../experiments/xi/gaps.py) · [Output](../experiments/xi/out-gaps.txt)**

We can now prove that **long winning streaks are unavoidable**, even if we check only the hundredth powers. The surprise is how much room that leaves for losses.

Take $L(y)$ to be the least common multiple of the positive integers up to $y$, with empty value 1. Our integer and its unused binary digits are

$$
P_N=\prod_{j=N+1}^{2N}\frac{L(2N^3/j)}{L(N^3/j)},\qquad
B_N=N^3-\operatorname{bitlength}(P_N).
$$

A win means $B_N\ge0$: the product fits in $N^3$ bits. A loss means $B_N<0$. Choose a fixed positive integer $d$ and check $N=u^d$. A run counts consecutive **base indices** $u$.

## What we can prove

For each $d$ there is a fixed $C>1$ with the following properties. For **every** fixed $0<\delta<1$, once $m$ is sufficiently large:

| In the interval $m\le u\le Cm$ | Consequence of the argument |
|---|---|
| Without assuming RH | At least $\lfloor m^{1-\delta}\rfloor$ wins in a row. |
| If RH fails | Also at least $\lfloor m^{1-\delta}\rfloor$ **losses** in a row. |
| If RH holds | Every index wins. |

We do not have a numerical value of $C$ or a starting point. For $d=1$ our [previous argument](xi_lcm.md#why-some-straddles-are-guaranteed) gave runs of length $\exp(c\sqrt{\log m})$ out to $m\sqrt{\log m}$. The new run can exceed $m^{0.999}$ while the ratio of endpoints stays bounded. For $d>1$ we assert the upper test on $P_N$ here, without the lower test on the shifted product.

**A smaller target if we count bits on both sides.** Let $b(m)$ count the binary digits in the number of binary digits of $m$. Use

$$
I_m=\{m,\ldots,m+\lfloor m/b(m)\rfloor\},\qquad
R_d(m)=\frac{\sum_{u\in I_m}|B_{u^d}|}{\sum_{u\in I_m}u^{2d}} .
$$

Then

$$
\boxed{\text{RH}\quad\Longleftrightarrow\quad R_d(m)<1
               \text{ for arbitrarily large }m.} \tag{1}
$$

For $d=100$ this compares **two integers**: add the absolute differences between actual bit lengths and $u^{300}$, and compare the sum with $\sum u^{200}$. We only need occasional successful blocks. The gaps between these blocks can be as large as we like. The block occupies a shrinking fraction of the scale. The underlying products are enormous.

For $d=1$, $I_{800}$ runs from 800 to 1000. The two integers were **60,676,109** and **163,486,700**. With altered prime weights every index in that same block still won the upper test, yet every one left more than $N^2$ bits unused. Recording the size on both sides is essential to the short-block argument.

**Status.** These are hand deductions using the classical explicit formula and Ingham's zero density estimate. They do not use a recent RH proof, its arithmetic inputs, or a verified height. We have not independently proved that (1) keeps passing. By the [four-reading criterion](xi_locate.md), doing so would force $23V>E$ at arbitrarily late rounds.

**Follow-up.** [Adding the bit errors](xi_budget.md) bounds the rounding in mean square at all scales. With published finite-height and density estimates it gives (1) for $d=1$ and **every** $2\le m\le2^{64}$. A [table built from three ranges of primes](xi_bands.md) retains enough signed averages to detect the same growth exponent.

## The size of the worst possible displacement

Use the [tent calculation](xi_lcm.md#the-prime-powers-counted-by-a-row). Write $c=\log 2$, $z=\rho-1/2$ for a nontrivial zero, $a_z=\operatorname{Re}z$, $\gamma_z=\operatorname{Im}z$, and

$$
\alpha=\sup_z a_z,\qquad
H(s)=\frac{3-2^s-2^{1-s}}{s(1-s)}.
$$

The supremum lies in $[0,1/2]$. By reflection, $\alpha=0$ is equivalent to RH. We allow $\alpha>0$ even if every $a_z$ is strictly less than $\alpha$. Define the continuous, centered sum

$$
D(t)=e^{-t/2}\left(\sum_{r\ge2}\Lambda(r)\max(0,\min(2e^t/r-1,2-e^t/r))-c e^t\right),
$$

where $\Lambda(p^a)=\log p$ for $a\ge1$ and all other weights vanish. The [counting identity and explicit formula](xi_lcm.md#why-the-quarter-is-enough-on-rh) give

$$
\begin{aligned}
c B_N/N^2 &= \tfrac14-D(2\log N)+o(1),\\
D(t)&=\sum_z A_z e^{zt}+O(e^{-5t/2}),\qquad
A_z=-\operatorname{mult}(\rho)H(\rho),\quad t\to\infty .
\end{aligned} \tag{2}
$$

Sum once per distinct zero. We have $A_z\ne0$ and $\sum|A_z|<\infty$. Rounding the bit length costs at most $c/N^2$. An $O(1)$ error in the first line suffices for all arguments under failure of RH, so that direction does not require the fractional-part calculation.

The sharper statement behind (1) is the **limit over all blocks**

$$
\boxed{\displaystyle \lim_{m\to\infty}\frac{\log(1+R_d(m))}{\log m}=2d\alpha.} \tag{3}
$$

The upper bound follows from $D(t)=O(e^{\alpha t})$. Under RH the [total weight](xi_lcm.md#why-the-quarter-is-enough-on-rh) gives $|D(t)|<0.188$ eventually. Hence $0<B_N/N^2<2/3$ eventually, proving the RH side of all three claims. Below assume $\alpha>0$.

## Isolating one zero on a short interval

We need to rule out cancellation in **every** sufficiently late block. The idea is to take two readings at a time. Subtract a multiple of the first reading from the second to cancel one unwanted exponential. Preserve the one we want by dividing by its response. A very high frequency can be canceled with a very short step. The significant fact is that we can afford the **sum** of those steps.

Fix $0<\eta<\alpha$ and keep the zeros in $\mathcal Z_\eta=\{z:a_z\ge\eta\}$. The rest of (2) is uniformly $O(e^{\eta t})$. The classical [Ingham zero density estimate](https://arxiv.org/abs/2507.15184) at $\sigma=1/2+\eta$ gives

$$
\#\{z\in\mathcal Z_\eta:|\gamma_z|\le Y\}
\ll_\eta Y^\theta\log^5 Y,\qquad
\theta=\frac{3(1/2-\eta)}{3/2-\eta}<1 .
$$

Thus $\sum_{\mathcal Z_\eta}1/|\gamma_z|<\infty$, and the tail above $Y$ is $O_\eta(Y^{\theta-1}\log^5Y)$ by summing on dyadic intervals. There are no real nontrivial zeros. This estimate concerns zeros a **fixed positive distance** to the right of the critical line.

Select any one $z_*$ with $a_*=a_{z_*}>\eta$. For each $z\ne z_*$ in the kept set, use the operator

$$
(\mathcal L_z F)(v)=
\frac{F(v+h_z)-e^{z h_z}F(v)}{e^{z_*h_z}-e^{z h_z}} .
$$

It kills $e^{zv}$, preserves $e^{z_*v}$, and acts by a scalar on every other exponential. For a large cutoff $Y>2|\gamma_{z_*}|+2$ choose:

* **Above $Y$:** $h_z=\pi/|\gamma_z-\gamma_{z_*}|$. The two terms in the denominator point in opposite directions, so the sum of the absolute values of the operator coefficients is
  $(1+e^{a_z h_z})/(e^{a_* h_z}+e^{a_z h_z})\le1$.
* **Through $Y$:** $h_z=Y^{-2}$. This also handles a different zero at exactly the target height. The small argument estimate $|e^w-1|\ge |w|/2$ for sufficiently small $|w|$ gives a denominator at least $|z-z_*|/(2Y^2)$, uniformly for large $Y$. The fixed target is isolated, so the coefficient sum is $O_{z_*}(Y^2)$. No separation between two unwanted zeros is needed.

Compose these operators through any finite height $J\ge Y$, omitting the target. The order does not matter. The resulting linear combination of translates has total forward shift at most $L$ and sum of absolute coefficients at most $K$, where independently of $J$,

$$
L\ll Y^{\theta-1}\log^5Y,\qquad \log K\ll Y^\theta\log^6Y,\qquad K\ge1. \tag{4}
$$

The bounds follow by adding steps and multiplying coefficient sums. We can take $K$ to be an upper bound, not necessarily the exact norm.

Take an interval $[T,T+w]$, $0<w\le1$, with $L\le w/2$. Integrate the absolute value of the filtered function over $[T,T+w/2]$. From the translates, this is at most $K\int_T^{T+w}|D|$. From the surviving exponential, it is at least

$$
\frac w2\left(|A_{z_*}|e^{a_* T}
  -O(K e^{\eta(T+w)})
  -K e^{\alpha(T+w)}\sum_{|\gamma_z|>J}|A_z|\right).
$$

Send $J\to\infty$ at fixed $T,Y$. This avoids any infinite product of operators. Two choices of $Y$ give the bounds we need:

1. For **any fixed width** $0<w\le1$, take $Y$ large and fixed. Then
   $\int_T^{T+w}|D(v)|dv\gg_{w,z_*,\eta}e^{a_* T}$ for all sufficiently large $T$.
2. For **shrinking width** $w\asymp1/\log T$, take $Y=T$. By (4), $L=o(w)$ and $\log K=o(T)$. The target beats the remainder since $a_*>\eta$. Thus

$$
\max_{T\le v\le T+w}|D(v)|\ge e^{a_*T-o(T)}. \tag{5}
$$

The same argument works for $w\asymp T^{-p}$ if $0<p<1-\theta$. Our choice $1/\log T$ works without knowing how small $\eta$ might have to be.

## Forcing both signs on a fixed interval

The complex coefficients above control the size. A second calculation gives the signs. For each $z\in\mathcal Z_\eta$ of **positive** height, put $s_z=\pi/\gamma_z$ and use

$$
(\mathcal P_z F)(v)=\frac{e^{a_zs_z}F(v)+F(v+s_z)}{1+e^{a_zs_z}} .
$$

This is a positive weighted average and kills both $e^{zv}$ and $e^{\bar z v}$. The sum of the shifts over all pairs is $S_\eta=\sum_{\gamma_z>0,\,z\in\mathcal Z_\eta}\pi/\gamma_z<\infty$.

Take any fixed $W>S_\eta$ and $0<w\le\min(1,W-S_\eta)$. Compose the positive averages through height $J$ to get $\mathcal P$. Every translation of $[T,T+w]$ stays inside $[T,T+W]$. The fixed-width estimate above on each such translate gives

$$
\int_T^{T+w}\mathcal P|D|(v)\,dv\gg e^{a_*T}.
$$

The lower bound is uniform in the shifts and $J$. On the other hand, the absolute integral of $\mathcal P D$ on that interval is at most
$O_W(e^{\eta T})+w e^{\alpha(T+W)}\sum_{|\gamma_z|>J}|A_z|$.
Use $D_\pm=(|D|\pm D)/2$, and note that the integral of $\mathcal P D_\pm$ is at most the integral of $D_\pm$ over the larger interval. Let $J\to\infty$ and then take $T$ large. We get

$$
\int_T^{T+W} D_+(v)\,dv\gg e^{a_* T},\qquad
\int_T^{T+W} D_-(v)\,dv\gg e^{a_* T}. \tag{6}
$$

In particular each sign reaches at least a constant times $e^{a_*T}$ in magnitude. This works for **any** target with $a_*>\eta$, with $W$ fixed once $\eta$ is chosen.

## From peaks to runs of integer comparisons

The [continuity estimate](xi_lcm.md#why-much-sparser-checking-would-suffice) is

$$
|D(t+v)-D(t)|\ll e^{\alpha t}|v|\log^2(2/|v|),\qquad
t\ge2,\quad0<|v|\le1/2.
$$

Take $T=2d\log m$. The full base interval $[m,Cm]$ corresponds to a log interval of width $W=2d\log C$. The block $I_m$ corresponds to width $w=2d\log(1+\lfloor m/b(m)\rfloor/m)\asymp1/\log T$.

Fix any $0<\epsilon<\min(1,2d\alpha)$. Set $\eta=\alpha/2$ and choose a target with $2d(\alpha-a_*)<\epsilon/4$. We only need the definition of a supremum. For large $m$, (5) gives a peak of absolute value at least $m^{2d\alpha-\epsilon/2}$ in the short block. Equation (6) gives peaks of **both** signs at least that large in the full interval, for $W>S_\eta$.

At each peak move in the direction with more room. The next $\lfloor m^{1-\epsilon}\rfloor$ integer bases in that direction are within $O_d(m^{-\epsilon})$ of the peak in the log coordinate, including rounding to the first integer. Both intervals have room for these bases. The change in $D$ costs only $O_{C,d}(m^{2d\alpha-\epsilon}\log^2 m)$, smaller than half the peak eventually. By (2), on this entire run

$$
|B_{u^d}|/u^{2d}\gg m^{2d\alpha-\epsilon/2},
$$

with sign opposite to the peak. This proves the run statements, using $\epsilon<\delta$ if necessary. In the short block these indices alone give $R_d(m)\gg m^{2d\alpha-3\epsilon/2}$ since $\sum_{I_m}u^{2d}=O_d(m^{2d+1})$. Letting $\epsilon$ decrease to zero proves (3) and hence (1).

**If we keep only wins and losses.** There is a second sufficient test. At arbitrarily large $m$, check all $u$ from $m$ to $m b(m)$. It suffices that nowhere in each such block are there $\lfloor m^{1-\delta}\rfloor$ consecutive losses, for some fixed $0<\delta<1$. Eventually $b(m)>C$ for the constant above. Under failure of RH, (6) and the run argument would defeat every sufficiently late block. This weakens the earlier requirement to control gaps everywhere from a fixed point on.

**If we keep both endpoint products.** For $d=1$, every sufficiently late $[m,Cm]$ also contains a run of [straddles](xi_lcm.md#why-some-straddles-are-guaranteed) of length $\lfloor\exp(c_0\sqrt{\log m})\rfloor$ for some $c_0>0$. On RH every index eventually straddles. Otherwise the opposite peaks in (6) give a zero of $D$ in the interval. The prime number theorem spacing argument in the linked proof applies from there, moving in the direction with room. This improves the earlier endpoint ratio $\sqrt{\log m}$ to a constant for this conclusion too.

## What if there is no furthest-right zero?

If RH fails, there are two possibilities for the size of the gaps.

* **The supremum is attained.** Take $a_*=\alpha$ in (6). Each peak has size at least a fixed multiple of $e^{\alpha T}$. By the same continuity estimate it retains its sign and half its lower bound for a sufficiently small **fixed** distance, in the direction with room. Thus every late $[m,Cm]$ has a positive constant times $m$ consecutive wins and also that many consecutive losses.
* **It is not attained.** Then $S_\eta\to0$ as $\eta\uparrow\alpha$ by convergence of the sum for $\eta=\alpha/2$. Given any $C>1$, choose $\eta$ close enough to $\alpha$ for $S_\eta<2d\log C$, then choose $a_*>\eta$ as close to $\alpha$ as needed. Both signs and the $m^{1-\delta}$ runs now occur in **every** such fixed-ratio interval eventually. No run of either sign starting at $m$ can have length comparable to $m$ along an unbounded sequence.

In the second case the relative gaps tend to zero. That by itself would still allow failure of RH.

### If just one conjugate pair is furthest right

There is a more precise prediction for the unthinned sequence $d=1$. Suppose just one upper-half-plane zero $\rho=1/2+\alpha+i\gamma$ attains $\alpha>0$, with multiplicity $q$. Put $\phi=\arg H(\rho)$. Define the crossing centers

$$
x_j=\exp\left(\frac{(j+1/2)\pi-\phi}{2\gamma}\right).
$$

Each successive center is $e^{\pi/(2\gamma)}$ times the preceding one. In the neighborhood $|2\gamma\log(N/x_j)|\le\pi/4$ the length of the longest run of straddles, and the total number of straddles, are both asymptotic to

$$
\frac{x_j^{1-2\alpha}}{8q\gamma |H(\rho)|}. \tag{7}
$$

Thus the spacing would reveal the height, and the exponent of the run length would reveal the real part. We do not need a gap in real part between the leading pair and all other zeros.

To see this, write $D_N=D(2\log N)$. The main term is $-2q|H(\rho)|N^{2\alpha}\cos(2\gamma\log N+\phi)$. The rest is $o(N^{2\alpha})$ by dominated convergence. Its first difference is also $o(N^{2\alpha-1})$: for the other zeros with $a_z\ge\alpha/2$ use $\sum |z A_z|<\infty$ on that set by Ingham's estimate and integrate each derivative over one step. For the lower zeros use the continuity estimate restricted to their sum, replacing $\alpha$ by $\alpha/2$. This costs $O(N^{\alpha-1}\log^2 N)$. The trivial zero tail is smaller still.

Throughout the indicated neighborhood the main derivative has constant sign and magnitude bounded below by a positive multiple of $N^{2\alpha-1}$, since $\gamma>\alpha$. Hence $D_N$ is eventually monotone there and crosses the full range $[-1,1]$. All indices with $|D_N|\le1$ have $N/x_j\to1$, and the absolute step there is asymptotic to $4q\gamma |H(\rho)|x_j^{2\alpha-1}$. This tends to zero because $\alpha<1/2$ when attained. By the two rounding formulas for $P_N,P'_N$, the straddles contain the consecutive indices with $|D_N|<1/4-\epsilon$ and lie inside those with $|D_N|<1/4+\epsilon$ for every fixed small $\epsilon>0$ and all large $j$. Divide the two widths by the step and send $\epsilon$ to zero. This proves (7) without assuming the integer rounding error is monotone.

## Controls

**Finite arithmetic.** The [script](../experiments/xi/gaps.py) uses the [integer log enclosures](xi_lcm.md#checks-credit-and-reproduction) to certify each bit length, requiring both ends to give the same integer after rounding. It checks the actual products through 32, then tests every complete block starting at $m\ge2$ with all $u^d\le1000$, for $d=1,2,3$. There is no claim to have computed a hundredth-power block. In the [altered-weight control](../experiments/xi/lcm.py), the upper test passes 161–361, fails 362–778 and passes 779–1000. For this control the reported bit length is $\lfloor\log_2 P\rfloor+1$ for a positive real product.

**Cancellation.** The finite exponential model includes a repeated target, a second height only $2^{-16}$ away, another zero at the same height, the [equal-growth tie](xi_locate.md#checks-and-controls) and a zero with height $3\cdot10^{12}+1$. The program evaluates all 512 signed translates of the real sum at $T=1200$. The unfiltered value is over $10^{150}$ times the target magnitude. The target is recovered to relative error below $10^{-60}$ for the right-hand terms and $10^{-30}$ after adding their left reflections. A separate 32-term positive average removes all the right-hand terms to absolute error below $10^{-50}$. These are interval checks of finite sums.

**One quartet.** Use the quartet from $0.6+24i$ alone in $D$, with the two exact quarter offsets. At $j=1000$ interval arithmetic certifies monotonicity within one predicted width on each side of $x_j$. Binary searches for both thresholds count 35,942,109,442,421,317,067,077 integer indices between them. Formula (7) predicts the count within $10^{-8}$ relative error. This calculation concerns the model only.

**Infinite model with no maximum.** Take $Q=2^{16}$, $a_j=1/4-2^{-j-2}$, $\gamma_j=Q^j$ for $j\ge1$, with a quartet at $1/2\pm a_j\pm i\gamma_j$. Use just their contributions in (2). At $T_j=3(\log Q)2^{j+2}$ define $E_j=e^{a_jT_j}/\gamma_j^2$. For each right-hand zero, $0.1<\gamma_j^2|H(\rho_j)|<6$ by the triangle inequality. Compared with $E_j$, the size factor for index $j+k$ at $T_j$ is $Q^{3(1-2^{-k})-2k}$, at most $Q^{-k/2}$ for $k>0$ and $Q^{-|k|}$ for $k<0$. On $[T_j,T_j+1]$ all other right-hand terms together, before doubling for conjugates, therefore cost at most

$$
6 e^{1/4}\left(\frac1{255}+\frac1{Q-1}\right)E_j<0.031 E_j .
$$

All left reflections together cost less than 1. Since $E_j\ge 2^{16}$, a cosine of magnitude above $0.87$ in the leading term determines the sign with room to spare. Both signs last for intervals of length $1/(2\gamma_j)$ in the log coordinate. For $d=1$ the starting scale is $e^{T_j/2}=2^{96\cdot2^j}$ and each interval covers at least $2^{96\cdot2^j-16j-2}-1$ integers. The script checks the phases and margins for four $j$. This model illustrates the gap distinction. Its zeros are deliberately inserted; they say nothing about where ζ actually vanishes.

Related classical background: [Montgomery and Vaughan, Chapter 15](https://personal.science.psu.edu/rcv4/personal/Publications/MNTI/19.0_pp_463_485_Oscillations_of_error_terms.pdf) discuss oscillations for prime counting functions, and [Pintz](https://doi.org/10.4064/-17-1-411-417) uses reciprocal summability for zeros separated from the critical line. The earlier [LCM discussion](xi_lcm.md#checks-credit-and-reproduction) credits work on growth over power intervals. We make no claim of priority for the methods.

## Reproduce

```sh
mkdir -p build
uv run --no-project experiments/xi/gaps.py > build/xi-gaps.txt
uv run --no-project experiments/xi/gaps.py --bits 1536 --places 160 > build/xi-gaps-high.txt
cmp build/xi-gaps.txt build/xi-gaps-high.txt
cmp build/xi-gaps.txt experiments/xi/out-gaps.txt
```
