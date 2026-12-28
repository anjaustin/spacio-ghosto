# Where do the late prime merges stop helping?

**27 December 2026 · [Grouping the walk](xi_liouville.md) · [A sign test](xi_directions.md) · [Code](../experiments/xi/merges.py) · [Results](../experiments/xi/out-merges.txt)**

Once we reach primes above half the endpoint, every outstanding group is just one down step. A prime near the middle has a long stretch of the walk left to correct. A prime near the end has very little. The **largest fractional drop** tells us how much squared error survives.

Here is what we can prove without assuming RH, using the short-interval estimates specified below:

* The total size of the late increases, counted as fractions of the score just before each merge, tends to **zero**. We bound an entire sum of absolute errors.
* Just before the largest late fractional drop the score is asymptotic to **three times the final score**. The remaining merges, including the largest drop, have fractional reductions summing to $\log 3+o(1)$.
* We can locate that drop in terms of the final score. **We cannot yet bound the final score independently at the required scale.** A control changes very few prime signs, keeps every early merge identical, and moves the location to the wrong scale.

The [one-merge sign test](xi_directions.md) removes the final score from the calculation by using many different endpoints.

## At round 9

For $N=4^k$, $X=4kN$, write $L(t)=\sum_{N<n\le t}\lambda(n)$, with $\lambda(n)=(-1)^{\Omega(n)}$. Count prime factors with repetitions. For $N<t\le X$ group the steps by the product of their odd-exponent primes above $z$. Let $G(z)$ be the sum, over **all** these times, of the squares of the separate group balances. Start at $G_k=G(k^2)$ and finish at $E=G(X)=\sum_t L(t)^2$. As in the [merge identity](xi_liouville.md#merging-two-groups-at-a-time), $r_p=1-G(p)/G(p^-)$; an increase has $r_p<0$.

The [calculation](../experiments/xi/out-merges.txt) now visits **every** merge through $k=9$. At 9 there are 629,664 primes between 81 and $X=9{,}437{,}184$.

| Quantity | $p\le X/2$ | $p>X/2$ |
|---|---:|---:|
| Sum of $r_p$ | −8.72250870 | +8.91847030 |
| Extra amount in $\sum -\log(1-r_p)$ | 0.19030255 | 0.00022256 |

The signed sum is **+0.19596160**. The previous sufficient target $\sum r_p\ge-\sqrt{k}$ passed at each of the nine rounds. We do not have a uniform bound on the loss from using the signed sum for the early primes. For the late primes we obtain an asymptotic for that loss.

At $p_*=9{,}099{,}113$ the score dropped by $5{,}799{,}221{,}916$ from $55{,}953{,}000{,}699{,}096$. This was the largest **fractional** drop among the late primes. The score just before it was $2.98667$ times the final $18{,}734{,}233{,}682{,}220$. The sum from there to the end was $1.09411$; $\log 3$ is about $1.09861$.

## One prime at a time

For $X/2<p\le X$ prime, let $h=X+1-p$ and $P_p(t)=\#\{q\text{ prime}:p\le q\le t\}$. Immediately before this merge the main balance is $L(t)+P_p(t)$ and there are $P_p(t)$ separate minus ones. Write

$$
U_p=\sum_t(P_p(t)^2+P_p(t)),\qquad
D_p=2\sum_{t=p}^X P_p(t)=2\sum_{q\ge p,\ q\le X\ {\rm prime}}(X+1-q).
$$

Merging $p$ subtracts one from $P_p(t)$ at each $t\ge p$, so $U_p$ decreases by $D_p$. Exactly,

$$
\begin{aligned}
G(p^-)&=E+U_p+2\sum_t L(t)P_p(t),\\
r_p&=\frac{D_p+2\sum_{t=p}^X L(t)}{G(p^-)} .
\end{aligned} \tag{1}
$$

Put $\ell=\log X$, $V=E^{1/3}$ and $H=(3E\ell^2)^{1/3}$. Our estimate is, for every fixed $A>0$,

$$
\boxed{\displaystyle
\sum_{X/2<p\le X}\left|r_p-\frac{D_p}{E+U_p}\right|
\ll_A \ell^{-A}.} \tag{2}
$$

Since the approximating terms are positive, (2) also bounds $\sum_{p>X/2}\max(0,-r_p)$ through $X$. The unknown $E$ stays in every denominator. Dropping it would lose the information we are looking for.

## How large a stretch do we need?

We first give a lower bound **independent of any zeta zero**:

$$
\sum_{N<t\le X}|L(t)|\gg X^{3/2},\qquad E\gg X^2. \tag{3}
$$

Take a fixed nonnegative smooth bump of positive integral supported in $[1/8,3/8]$. Convolve it with $k$ probability densities uniform on $[0,2N/X]$, obtaining $\phi$. The support lies in $[1/8,7/8]$, its integral is fixed, and any fixed number of derivatives have uniformly bounded supremum by differentiating the original bump. Putting one derivative on each uniform instead gives $\|\phi^{(k)}\|_1\ll(X/N)^k$, since each differentiated density has total variation $X/N$.

Let $f(t)=\sum_{j\ge1}(-1)^{j-1}\phi(jt/X)$. The [alternating divisor identity](xi_liouville.md#two-cancellations) and Riemann summation give

$$
\sum_{d\le X}\lambda(d) f(d)=
\sum_{r\ge1}\big(\phi(r^2/X)-2\phi(2r^2/X)\big)
=(1-\sqrt2)\sqrt X\int_0^\infty\phi(u^2)\,du+O(1).
$$

The integral is bounded away from zero by the support and area, and the Riemann error is uniform by bounded variation. The [alternating difference bound](xi_liouville.md#removing-every-term-through-n) gives

$$
\sum_{d\le N}|f(d)|\ll X2^{-k}\sum_{d\le N}d^{-1}(d/N)^k
\le X2^{-k}(1/k+1/N)=o(\sqrt X).
$$

For the last inequality compare the increasing function $v^{k-1}$ with its integral. Applying just two differences to $g(v)=v\phi'(v)$ gives $|tf'(t)|\le(t/X)\|g''\|_1/4\ll t/X$. Partial summation after $N$, with $f(X)=0$, proves the first bound in (3); Cauchy–Schwarz proves the second.

### Arithmetic inputs for short intervals

We use two published estimates, both in ranges well inside their validity. See [Matomäki and Teräväinen, (1.1) and the end of §2.1](https://arxiv.org/html/1911.09076v2) for Huxley's prime number theorem and Ramachandra's stronger error for the Möbius sum. In intervals $(u,u+s]$ contained in $[X/3,X]$, $s\ge X^{0.63}$, they give

$$
\pi(u+s)-\pi(u)\sim s/\ell,\qquad
\sum_{u<n\le u+s}\lambda(n)\ll_A s/\ell^A. \tag{4}
$$

For the latter use $\lambda(n)=\sum_{d^2\mid n}\mu(n/d^2)$. For $d\le\ell^{A+2}$ the divided interval has length at least $(u/d^2)^{0.61}$ eventually, so the cited Möbius estimate applies. The rest costs $O(s/\ell^{A+2}+\sqrt X)$ by counting. Split intervals into comparable pieces if a cited bound requires $s\le u$. The global classical Möbius estimate also gives $\sup_{N\le t\le X}|L(t)|\ll_A X/\ell^A$ by the [square-divisor argument](xi_liouville.md#why-we-must-keep-the-decreases). Thus

$$
X^{2/3}\ll V\ll_A X/\ell^A .
$$

**Using the measured energy.** In fact

$$
\max_{X/2\le t\le X}|L(t)|\ll_A V/\ell^A. \tag{5}
$$

For each such $t$ look back $R=\lceil V\ell^{2A}\rceil$ steps, eventually less than $X/6$. Among these steps there is a balance of magnitude at most $\sqrt{E/R}\le V/\ell^A$. From there to $t$ use (4) with exponent $3A+1$ if the length is at least $X^{0.63}$. Shorter distances cost at most $O(X^{0.63})$ by counting. This argument works even if $V$ has nearly the same exponent as $X$.

## Summing the absolute errors

For $h\ge X^{0.65}$, (4) implies uniformly

$$
D_p\sim h^2/\ell,\qquad U_p\sim h^3/(3\ell^2). \tag{6}
$$

Indeed apply the estimate to $P_p(t)$ for $t-p\ge X^{0.63}$ and bound the initial part trivially. For all $h$ we have $D_p\le 2h^2$. In particular $E+U_p\ge V^3$ everywhere and $E+U_p\gg h^3/\ell^2$ for $h\ge V$.

Write $B=\max_{X/2\le t\le X}|L(t)|$. By (1) the denominator correction is at most $2Bh^2$. Relative to $E+U_p$ this costs $O(B\ell^2/V)$ uniformly, splitting at $h=V$. The numerators change by at most $2Bh$ and

$$
\sum_{X/2<p\le X}\frac{h}{E+U_p}
\ll \sum_{h\le V}\frac{h}{V^3}+\ell^2\sum_{h>V}h^{-2}
\ll\ell^2/V .
$$

The sum of $D_p/(E+U_p)$ is at most $\log(1+U_{\rm first}/E)=O(\ell)$ by telescoping $-\log(1-D_p/(E+U_p))$. Here $U_{\rm first}$ denotes $U_p$ at the smallest late prime. Apply (5) with a few extra logarithms to obtain (2). This controls individual errors in absolute value before adding.

## The location and size of the largest drop

On writing $u=h/H$, equations (1), (5) and (6) give

$$
\frac H\ell r_p=\frac{3u^2}{1+u^3}+o(1) \tag{7}
$$

uniformly on compact subintervals of $0<u<\infty$. There are primes at all fixed relative distances on this scale by (4). The tails cannot give a larger maximum:

* For $h\ge H$, $|r_p|\ll\ell/h$ by the same estimates.
* For $X^{0.65}\le h\le H$, $(H/\ell)|r_p|\ll u^2+o(1)$ using $G(p^-)\gg E$ and $B\ell/H=o(1)$. For $h<X^{0.65}$ replace $u^2$ by $\ell u^2=o(1)$ using the trivial bound on $D_p$ and $H\gg X^{2/3}$.

The function in (7) has a unique maximum at $u=\sqrt[3]2$. For **any** maximizing prime $p_*$ with $h_*=X+1-p_*$ this proves

$$
\boxed{h_*^3\sim 6 E\ell^2,\qquad h_*r_{p_*}\sim 2\ell,\qquad
       G(p_*^-)\sim 3E.} \tag{8}
$$

At 9 the distance was 338,072 versus about 307,206 from the leading term. The approximation concerns the limit, with no finite error guarantee.

### How much does taking a signed sum lose?

In fact the total late loss is

$$
\sum_{X/2<p\le X}\left[-\log(1-r_p)-r_p\right]
\sim \frac{2\pi}{\sqrt3}\,\frac{\ell}{H}. \tag{9}
$$

For fixed $0<a<b$, (4) gives $(b-a+o(1))H/\ell$ primes with $aH\le h\le bH$. Thus $(H/\ell)\sum r_p^2$ on any compact range tends to the integral of the square of (7)'s profile there. The part $h<aH$ for fixed small $a$ costs $O(a)$ after scaling, by the uniform maximum and the same prime count. For $h>bH$, $b>1$, sum $O(\ell^2/h^2)$ in dyadic intervals, each containing $O(h/\ell)$ primes at that scale by (4), giving $O(1/b)$ after scaling. The integral over the full range is

$$
\int_0^\infty \frac{9u^4}{(1+u^3)^2}\,du
=3\Gamma(5/3)\Gamma(1/3)=4\pi/\sqrt3.
$$

Since $\max|r_p|=O(\ell/H)=o(1)$ over these primes, the log loss is $(1/2+o(1))\sum r_p^2$. This proves (9). The loss is nonnegative term by term. Telescoping from $p_*$ now proves the $\log 3$ claim, and from $X/2$ gives

$$
\sum_{X/2<p\le X}r_p
=\log\frac{X^3}{24\ell^2 E}+o(1), \tag{10}
$$

using the [halfway asymptotic](xi_liouville.md#why-we-must-keep-the-decreases). The global Vinogradov–Korobov bound for Möbius sums [quoted here after (14)](https://arxiv.org/abs/2109.11744) gives $E\ll X^3\exp(-c\ell^{3/5}/(\log\ell)^{1/5})$ by the same square-divisor split. So the late sum is at least a positive constant times $\ell^{3/5}/(\log\ell)^{1/5}$. Full recovery on the logarithmic scale would require a leading term of $\ell$.

## The remaining exponent

Let $\Theta$ be the supremum of the real parts of the nontrivial zeros. The [reset lower bound](xi_liouville.md#why-a-reset-cannot-hide-a-zero) for each $\beta>1/2$ that occurs, together with (3), gives $\liminf\log E/\ell\ge 1+2\Theta$. The [classical upper bound](xi_directions.md#why-even-a-small-power-saving-in-the-count-suffices) gives the reverse inequality for the limsup. By (8) and (10),

$$
\lim_{k\to\infty}\frac{\log h_*}{\log X}=\frac{1+2\Theta}{3},
\qquad
\lim_{k\to\infty}\frac{\sum_{X/2<p\le X}r_p}{\log X}=2(1-\Theta).
$$

The first limit equals $2/3$ exactly on RH, and the second equals 1 exactly on RH. Proving even $h_*\le X^{2/3+o(1)}$ along an unbounded sequence would suffice. The late gains are understood in terms of $E$, which remains unknown at the required scale. In particular, a large late gain by itself is insufficient.

### A control that keeps the early merges

Flip the sign at every $d$-th prime in $(X/2,3X/4]$, starting at the $d$-th there, for $d=2^{\lfloor\sqrt[3]{k^2}\rfloor}$. Extend completely multiplicatively. Only those primes themselves change through $X$. Every merge through $X/2$ has the same score as before because each changed step still occupies a singleton. All steps after $3X/4$ are also unchanged.

At 9, changing 9,464 prime signs made the signed total **−3.68844**, below $-\sqrt9=-3$, and moved the peak to distance 858,936. The [exact output](../experiments/xi/out-merges.txt) includes the altered final energy.

In fact the altered energy $E'$ is $X^{3-o(1)}$ in the exponent sense, regardless of RH:

* If $\Theta<1$, the old balances are $O(X^{1-\epsilon})$ for some $\epsilon>0$. On the last quarter we added twice the number of flipped primes, of order $X/(d\ell)=X^{1-o(1)}$ by the prime number theorem.
* If $\Theta=1$, the unchanged part through $X/2$ alone has square sum $X^{3-o(1)}$. In the [reset argument](xi_liouville.md#removing-every-term-through-n) take $H_{\rm cutoff}=kN$, $\lfloor k/2\rfloor$ uniforms of width $2N$, ending by $X/2$. The geometric ratio there is at most $1/2$, and the removal cost is $O_\rho(2^{-\lfloor k/2\rfloor} X^{1-\beta})=o(1)$ for each fixed $\beta>3/4$. The same partial summation gives a lower bound $N^{1+2\beta}/k^{O(1)}$. Let $\beta$ approach 1.

The upper bound $X^3$ is immediate. Moreover the local estimate (4) for the steps survives: in length $s$ the extra cost is at most $2(s/d+1)$. The global bounds by every fixed inverse log power survive as well. Thus (5) applies with $V'=(E')^{1/3}$. Above $3X/4$ all singleton signs are still negative, giving the same profile with $E'$. In $(X/2,3X/4]$ the unmerged signed count differs from the ordinary count by $O(X/d)$, so the score is still $\gg X^3/\ell^2$ by (6) and the global bounds. Each fractional change there is $O(\ell/X)$ since a single step changes a sum against balances of size $O(X/\ell)$. This is smaller than the maximum of order $\ell/(3E'\ell^2)^{1/3}$ near the end. Hence the altered peak is at distance $X^{1-o(1)}$. Knowing the short-interval estimates and the entire early history cannot by themselves locate the peak at exponent $2/3$.

## How we checked the merges

Expanding the squares gives each pair of distinct times $i,j$ weight $2(X+1-\max(i,j))\lambda(i)\lambda(j)$ when counted once. It enters at the largest prime where its two labels disagree. If none disagree it belongs to the initial score.

The [integer program](../experiments/xi/merges.cpp) groups pairs by $b$, the common part of their labels **above** that largest disagreement. Divide both indices by $b$; the two signs acquire the same factor $\lambda(b)$. For a fixed squarefree $b$ made of primes above $k^2$, keep cofactors whose remaining largest label prime is below the least prime of $b$ (no upper restriction for $b=1$). Use key zero for the empty label. With distinct keys the larger one is exactly the merging prime. With equal nonzero keys the common part must extend farther; the pair is counted at a different $b$. Two zero keys give the initial score.

For each $b$ two passes with a Fenwick tree sum the smaller keys: earlier indices supply a sign, later indices a sign times their time weight. The initial score includes the diagonal as well. Tree entries have magnitude at most $X^2$, and totals at most $X^3$, so signed 64-bit and 128-bit integers respectively suffice in the implemented range. The [Python check](../experiments/xi/merges.py) assigns every ordered pair directly through 3. Through 9 it independently sieves signs by toggling prime powers, checks every late change backwards by (1), compares both ends and the midpoint with the [earlier calculation](../experiments/xi/out-liouville.txt), and uses exact cross products to choose the maximum. It uses Arb for sums of ratios, logarithms and reported rounding.

```sh
mkdir -p build
c++ -std=c++17 -O3 -Wall -Wextra experiments/xi/merges.cpp -o build/xi-merges
uv run --no-project experiments/xi/merges.py > build/xi-merges.txt
uv run --no-project experiments/xi/merges.py --bits 512 > build/xi-merges-high.txt
cmp build/xi-merges.txt build/xi-merges-high.txt
cmp build/xi-merges.txt experiments/xi/out-merges.txt
```
