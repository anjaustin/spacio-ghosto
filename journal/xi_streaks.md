# How long can the square tests keep missing?

**27 December 2026 · [The test](xi_directions.md) · [Shorter blocks](xi_windows.md) · [Integer engine](../experiments/xi/streaks.cpp) · [Checks](../experiments/xi/streaks.py) · [Results](../experiments/xi/out-streaks.txt)**

Suppose a million checks fail. They could all be isolated. Or they could come in one long stretch. **A single exception to RH would force long stretches**, even if the exception were very close to the line.

Let $R(M)$ be the longest run of consecutive misses in the [one-merge test](xi_directions.md#the-integer-calculation) for $2\le m\le M$. Our hand argument gives the following distinction:

* **On RH**, $R(M)$ eventually stays constant.
* **If RH fails**, for every fixed $0<\delta<1$, $R(M)>M^{1-\delta}$ at **every sufficiently large** $M$.

Thus proving $R(M)\le M^{0.99}$ at arbitrarily large $M$ would suffice. This condition allows almost every test to miss, provided a pass breaks each long run. The [earlier argument](xi_directions.md#what-a-run-of-misses-costs) needed a power saving on the **total** number of misses, or a much stronger bound on the longest run.

**What breaks a streak?** We can guarantee a pass somewhere between $M$ and $CM$ for a fixed $C>1$ once $M$ is sufficiently large, using the [local argument and a published prime gap estimate](xi_windows.md#how-often-must-a-pass-break-the-streak). This bounds $R(M)/M$ by a constant below 1. Our target is $R(M)/M\le M^{-0.01}$ at arbitrarily large cutoffs. **We have no independent proof of that saving.**

Through $M=32{,}768$ the longest streak was **18**, at $1{,}451,\ldots,1{,}468$. The last miss was at $1{,}873$, followed by **30,895 consecutive passes**. There were **44** misses in total: seven empty windows and 37 increases. The calculation reached $1{,}073{,}741{,}824$ individual steps.

## A simpler version without a prime search

Count the prime factors of each integer with repetitions. Take a step up for an even count, down for an odd count. Write

$$
A(t)=\sum_{n\le t}\lambda(n),\qquad \lambda(n)=(-1)^{\Omega(n)},\qquad
D_m=2^{\lfloor\sqrt[3]{b^2}\rfloor},\quad b=\operatorname{bitlength}(m).
$$

Here $A=L_0$ in the earlier notation. At each square we can just ask:

$$
\boxed{\text{Is }|A(m^2)|\le mD_m\text{?}}
$$

The same distinction holds for runs of **no** answers. In fact if RH fails, each of $A(m^2)<-3mD_m$ and $A(m^2)>3mD_m$ has its **own** run longer than $M^{1-\delta}$ by every sufficiently large cutoff $M$. The two runs can occur in different places. The factor 3 gives room for the original test: a pass implies $A(m^2)\ge -m-h\ge-3mD_m$, where $h$ is the number of steps from the chosen prime through the square. See [the integer inequality](xi_directions.md#the-integer-calculation).

The simpler test had **zero** misses through 32,768. The largest $|A(m^2)|/m$ was $4{,}823/3{,}591=689/513$ at $m=3{,}591$. At $m=30{,}103,\ldots,30{,}107$ the tallies were positive: $75,\ 366,\ 707,\ 586,\ 571$. These were also passes in the original test. Neither calculation establishes an infinite bound.

The key to the proof is that each recovery from a deep dip costs a large **squared swing**. We get an upper bound on the total cost, even if we pick the endpoints after seeing the entire walk.

## How much can the tally swing?

For integer $X\ge1$ define the square of the 2-variation by

$$
V(X)=\max_{0=n_0<n_1<\cdots<n_k=X}
       \sum_{i=1}^k |A(n_i)-A(n_{i-1})|^2 ,
$$

where the cuts are integers and $A(0)=0$. This bounds the same sum for **any** collection of disjoint step intervals $(a_i,b_i]\subseteq(0,X]$: fill the gaps to get a partition. A single large swing is included, and taking all the unit steps gives $V(X)\ge X$.

Let $\Theta$ be the supremum of the real parts of the nontrivial zeta zeros. We claim

$$
\boxed{V(X)=X^{2\Theta+o(1)}.} \tag{1}
$$

Knowing just $A(t)=O_\epsilon(t^{\Theta+\epsilon})$ would bound one swing. Applying that estimate separately to every swing could lose a power of $X$.

### A mean square on the logarithmic axis

For the upper bound when $\Theta=1$, use $V(X)\le X^2$ by adding the interval lengths before squaring. Otherwise fix $\Theta<\sigma<1$ and $0<\eta<1/2$. The [Littlewood argument](xi_directions.md#why-even-a-small-power-saving-in-the-count-suffices) gives

$$
F(\sigma+iv)=\frac{\zeta(2\sigma+2iv)}{\zeta(\sigma+iv)}
\ll_{\sigma,\eta}(1+|v|)^\eta,\qquad A(t)\ll_\epsilon t^{\Theta+\epsilon}\quad(t\ge1).
$$

Put $a(u)=A(e^u)$, zero for $u<0$. With Fourier kernel $e^{-ivu}$, the transform of $e^{-\sigma u}a(u)$ is $F(s)/s$, $s=\sigma+iv$. Indeed the integral is absolutely convergent and the weighted function is square integrable by the bound on $A$. For $\operatorname{Re}s>1$ use partial summation and the Euler product; analytic continuation gives the identity throughout $\operatorname{Re}s>\Theta$.

For $0<h\le1$, Plancherel therefore gives

$$
\begin{aligned}
\int_{\mathbb R} e^{-2\sigma u}|a(u+h)-a(u)|^2\,du
&=\frac1{2\pi}\int_{\mathbb R}
      |e^{sh}-1|^2\left|\frac{F(s)}s\right|^2\,dv\\
&\ll_{\sigma,\eta} h^{1-2\eta}. \tag{2}
\end{aligned}
$$

Use $|e^{sh}-1|\ll\min(1,h(1+|v|))$ and split the integral at $|v|=1/h$. The exponential factor in the multiplier includes $\sigma$: the weight on the left stays at $u$ when the tally moves to $u+h$.

### One grid works for all choices of cuts

Use lengths $h=1,1/2,\ldots,2^{-J}$ with $J=\lceil\log_2(4X)\rceil$. At every length take the grid $\tau+h\mathbb Z$ with the **same** shift $\tau$, uniform on $[0,1)$. This makes the grids nested. At one length the expected sum of squared increments over grid starts in $I=[-1,\log(X+1)]$ is

$$
\frac1h\int_I |a(u+h)-a(u)|^2\,du
\ll_{\sigma,\eta} X^{2\sigma}h^{-2\eta}.
$$

The equality follows by integrating over a period; $1/h$ is an integer. The estimate uses (2). Sum these nonnegative quantities over the lengths. There exists a single shift for which the sum at all lengths is $O_{\sigma,\eta}(X^{2\sigma+2\eta}\log(2X))$.

The finest grid hits each $[\log n,\log(n+1))$, $1\le n\le X$, since each such interval has length at least $1/(X+1)$. Pick one such grid point per integer and one in $[-1,0)$ for zero. The sampled values are **exactly** $A(n)$. Each interval between two selected points splits into $O(\log(2X))$ grid cells: take maximal contained cells, at most two of each length below one, plus $O(\log(2X))$ unit cells. For a partition the resulting cells have disjoint interiors. Cauchy–Schwarz on each interval and then the bound for the single shift give

$$
V(X)\ll_{\sigma,\eta} X^{2\sigma+2\eta}\log^2(2X).
$$

Let $\sigma$ decrease to $\Theta$ and $\eta$ to zero. No union bound over the choices of partition is needed.

### The matching lower exponent

Write $A_\pm=\max(0,\pm A)$. The [alternating divisor calculation](xi_directions.md#a-negative-balance-forced-by-any-one-zero) gives, for each fixed zero $\rho$ with $\beta=\operatorname{Re}\rho>1/2$, for both signs and all sufficiently large $X$,

$$
\int_1^X A_\pm(t)\,\frac{dt}{t}\gg_\rho X^\beta/\log X. \tag{3}
$$

For the positive sign use $|A|=-A+2A_+$ in that calculation. Each integral is at most $\sqrt{V(X)}\log X$. Let $\beta$ approach the supremum. When $\Theta=1/2$ the unit steps already supply the lower bound. This proves (1).

**Follow-up:** [removing the logarithmic loss](xi_lmm_mass.md#from-the-estimates-to-integer-costs) gives $R(M)V(M^2)\gg_\rho M^{1+4\beta}(\log M)^{2m-2}$ for any such zero of multiplicity $m$.

## From swings to streaks

We give the argument for the negative sign. Call an index good whenever $A_-(m^2)\le3mD_m$; declare $m=1$ good. Write $R$ for the longest run of bad indices through $M$. For each bad run let $a$ be the preceding good index and put

$$
d_m=|A(m^2)-A(a^2)|\quad\text{on that run},\qquad d_m=0\quad\text{at good indices}.
$$

For $m$ in a dyadic range $B\le m<2B$, truncated at $M$, select the largest $d_m$ from each run meeting the range. The intervals from $a^2$ to the selected squares use disjoint steps, even if the first run began before $B$. Each maximum is used at most $R$ times. Thus

$$
\sum_{B\le m<2B,\ m\le M} d_m^2\le R\,V(4B^2),\qquad
\sum_{B\le m<2B,\ m\le M}\frac{d_m}{m}\ll
\sqrt{R/B}\,\sqrt{V(4B^2)} .
$$

At every square $A_-(m^2)\le3mD_M+d_m$ by comparison with the preceding good value. On $[m^2,(m+1)^2)$ the balance can move by at most $2m+1$ more steps, and the measure $dt/t$ has mass at most $2/m$. Consequently, by (1) and a geometric sum over $B=1,2,4,\ldots$,

$$
\int_1^{M^2} A_-(t)\,\frac{dt}{t}
\ll_\epsilon M D_M+\sqrt R\, M^{2\Theta-1/2+\epsilon}. \tag{4}
$$

Suppose RH fails. If $R\le M^{1-\delta}$, the second term is at most $M^{2\Theta-\delta/2+\epsilon}$. Choose a zero with $\beta>1/2$ and $\epsilon>0$ so that $2(\Theta-\beta)+\epsilon<\delta/2$. The first term is $M^{1+o(1)}$. Both are too small for (3) at $X=M^2$ once $M$ is large. This proves the long negative run, and using $A_+$ proves the other. The argument allows ties in real part, repeated zeros and a supremum that is never attained.

The negative run consists entirely of misses in the original test, including any empty windows. The implication **from short runs to RH** uses neither a theorem on short prime intervals nor a verified zero height. The reverse direction uses the [conditional bounds discussed earlier](xi_directions.md#which-part-can-be-settled-by-existing-estimates): Soundararajan's estimate for the Mertens function gives $A(m^2)=o(mD_m)$ on RH, and the RH prime counting estimate also gives eventual strict decreases in the original test. The [local version](xi_windows.md) lets us discard most of the indices.

## Why the speed of the swings matters

In two controls every prime still gives a down step. In $2^j\le t<2^{j+1}$ put $H_j=2^{\lfloor 3j/4\rfloor}$. The rules for choosing the direction at nonprimes are:

* **Slow:** take one step toward $(-1)^j H_j$, going down in a tie.
* **Fast:** begin going up. After every step, including a prime step, reverse direction if we reached the current target $+H_j$ on the way up or $-H_j$ on the way down. Keep the direction across block boundaries.

These deliberately altered walks need not be multiplicative. Both reach heights of order $X^{3/4}$ and spend substantial time on both sides. Their [finite results](../experiments/xi/out-streaks.txt) through $M=3{,}072$, $X=M^2$, are:

| Walk | Original test misses | Longest streak | $V(X)$ |
|---|---:|---:|---:|
| Actual | 44 | 18 | 68,272,110 |
| Slow | 1,349 | 603 | 55,912,626,422 |
| Fast | 1,255 | 45 | 964,466,129,604 |

The difference persists in the exponents. Beyond 3 at most two of every six consecutive integers are prime. An upward journey therefore gains at least a third of the elapsed steps up to an absolute additive error. A downward journey loses one per step.

* In the slow walk, a transition takes $O(H_j)$ steps, then the walk stays within a bounded distance of the target. Its squared variation in the block is $O(H_j^2+2^j)$: on the transition use the square of the time, and afterwards use the bounded swing times the total number of steps. The square root of the variation over joined blocks is at most the sum of the separate square roots, by splitting each increment and using the triangle inequality in Euclidean space. The last completed transition gives the matching lower order. Hence $V(X)\asymp X^{3/2}$.
* In the fast walk a full crossing takes order $H_j$ steps. Each late complete block contains order $2^j/H_j$ such crossings, each costing $4H_j^2$. Conversely the maximum swing through $X$ is $O(X^{3/4})$, and the total absolute motion is $X$. Hence $V(X)\asymp X^{7/4}$.

The fast walk has too much variation for (1) with a tally exponent of $3/4$. A bound just on the maximum height would miss this difference.

The original test on the slow walk has $R(M)\asymp M$: a completed block of negative target at scale comparable to $M^2$ has a fixed fraction of its squares deep below $-3mD_m$. On the fast walk $R(M)\asymp\sqrt M$. To see this, each full cycle in a block of scale $Y=2^j$ spends at least a constant times $Y^{3/4}$ consecutive steps below $-H_j/2$, and likewise above $H_j/2$. Each stretch contains $\gg Y^{1/4}$ squares. The negative stretches force misses. Each positive stretch contains a pass, using the [published bound on empty windows](xi_directions.md#which-part-can-be-settled-by-existing-estimates), which costs $o(Y^{1/4})$ indices through $\sqrt{2Y}$. Full cycles and the partial ones at block boundaries take $O(Y^{3/4})$ steps, so gaps between these passes are $O(Y^{1/4})$ square indices. Taking the last complete block gives the lower order. These arguments use only the elementary implications of the test for walks with negative prime steps.

## Checks and reproduction

The [C++ program](../experiments/xi/streaks.cpp) uses a linear sieve and the exact recurrence

$$
V(n)=\max_{0\le i<n}\{V(i)+(A(n)-A(i))^2\},\qquad V(0)=0 .
$$

Each possible last cut gives a quadratic in the new tally. Their pairwise differences are linear, so a discrete Li Chao tree can maintain the maximum. The tree is checked against all possible last cuts on all 4,096 walks of length 12. The maximum implemented $X$ is $2^{30}$; even a stored score plus the square of the full tally range is at most $2X^2$, within signed 64 bits. The prime counts, sums, and integrated tallies for the drops fit as well. The full run uses about 1.2 GB of memory.

The actual walk reproduces [Tanaka's published values through one billion](https://doi.org/10.3836/tjm/1270216093): first positive tally after 1 at $906{,}150{,}257$, last positive there at $906{,}488{,}079$, maximum 829 and final tally $-25{,}216$. These are regression checks only.

The [Python script](../experiments/xi/streaks.py) checks every prime choice independently, tries every last cut through $64^2$ for each walk, reproduces the 3,064 earlier drops, and verifies four larger endpoints using a different recurrence. For $S_i(x)=\sum_{n\le x} n^i\lambda(n)$, $i=0,1$, the identity $\sum_{d\mid n}\lambda(d)=\mathbf1_{n=\square}$ gives

$$
S_i(x)=\sum_{r\le\sqrt x}r^{2i}-\sum_{d=2}^x d^i S_i(\lfloor x/d\rfloor).
$$

Group equal quotients, use $(x+1)S_0(x)-S_1(x)$ for the sum of tallies, and sieve the prime contribution separately. The output's `charge` sums the largest squared swing from the preceding pass in each **original** miss run. This is bounded by $V$ on every walk.

```sh
mkdir -p build
c++ -std=c++17 -O3 -Wall -Wextra -Werror experiments/xi/streaks.cpp -o build/xi-streaks
uv run --no-project experiments/xi/streaks.py > build/xi-streaks.txt
cmp build/xi-streaks.txt experiments/xi/out-streaks.txt
```
