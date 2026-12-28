# One prime merge near each square

**27 December 2026 · [The walk](xi_liouville.md) · [All the late merges](xi_merges.md) · [Code](../experiments/xi/directions.py) · [Results](../experiments/xi/out-directions.txt)**

We can discard the sizes of the [fractional reductions](xi_merges.md#one-prime-at-a-time). At each square, choose one prime by a fixed rule and ask **did merging its group make the score go up?** Count the increases. We can even afford to count a missing prime as an increase.

Here is the distinction we obtain for the number $F(M)$ of misses through square $M^2$:

* **On RH:** $F(M)$ eventually stops growing.
* **With any exception to RH:** for every fixed $\delta>0$, $F(M)>M^{1-\delta}$ for every sufficiently large $M$.

In particular, proving $F(M)\le\lfloor\sqrt M\rfloor$ at arbitrarily large $M$ would prove RH. **We have no independent proof of this upper bound.** Through $M=3{,}072$ we counted 37 increases and seven missing primes, for **44 misses** against an allowance of 55. This finite comparison says nothing about how late the distinction becomes visible.

**Follow-up.** The [extended calculation](xi_streaks.md) found no further misses through $M=32{,}768$. A bound of $M^{0.99}$ at arbitrarily large $M$ now suffices for the **longest run** of misses alone. We also have a [short-block test](xi_windows.md) that uses the tally directly.

We can prove that **strict decreases** number more than $M^{1-\delta}$ eventually for every fixed $\delta>0$, including in the case of an off-line zero. Simply counting a large number of wins cannot distinguish the two cases.

The implication from the square-root allowance to RH below uses an elementary parity identity, a smoothed divisor sum and the classical facts about zeta in and around the strip. The stronger exponent statement uses a complex analysis estimate proved below. We identify the additional literature inputs separately.

## The integer calculation

Use $\lambda(n)=(-1)^{\Omega(n)}$, counting prime factors with repetitions, and $L_0(t)=\sum_{n\le t}\lambda(n)$. For each $m=2,3,\ldots$ set

$$
x=m^2,\qquad b=\operatorname{bitlength}(m),\qquad
D_m=2^{\lfloor\sqrt[3]{b^2}\rfloor},\qquad H=mD_m.
$$

Reset at $m$, so $L_m(u)=L_0(u)-L_0(m)$. Choose the **smallest** prime $p>x/2$ with

$$
H\le h=x+1-p\le 2H.
$$

If there is no such prime, record a miss. Otherwise calculate one integer

$$
J_m=\sum_{u=p}^{x} L_m(u)+
              \sum_{p\le q\le x,\ q\ {\rm prime}}(x+1-q).
$$

Record a miss exactly when $J_m<0$. Let $F(M)$ count both types of miss for $2\le m\le M$. Every window and tie rule is fixed in advance. The factor $D_m$ grows more slowly than any power of $m$; its size gives room for the conditional estimates below.

**Why this is a merge.** Use the same groups as in the [original comparison](xi_liouville.md#the-comparison), with the reset and endpoint now $m,x$. Immediately before merging $p$, the outstanding primes $q\ge p$ each have one step, at $q$ itself. Their count through $u$ is $P(u)$. The main group has balance $L_m(u)+P(u)$. At each $u\ge p$ the merge subtracts one from that balance and removes one singleton square. The score drops by $2J_m$ in total. The previous score, which can involve a very large sum of squares, cancels out of the sign test.

For a pass, $L_m(u)\le L_m(x)+x-u$ and $P(u)\le u-p+1$ give

$$
0\le J_m\le h(L_m(x)+h),\qquad
L_0(m^2)\ge -m-h. \tag{1}
$$

This argument needs only the distance to the selected prime and the fact that the prime steps are negative. To turn this lower bound into a test of both signs we need more arithmetic.

## A negative balance forced by any one zero

Write $L_-=\max(0,-L_0)$. For every fixed zero $\rho$ with $1/2<\beta=\operatorname{Re}\rho<1$ we claim that, at **every sufficiently large** $Y$,

$$
\int_1^Y L_-(t)\,\frac{dt}{t}\gg_\rho \frac{Y^\beta}{\log Y}. \tag{2}
$$

**Follow-up:** a [positive average with a shorter tail](xi_lmm_mass.md#a-positive-average-with-a-short-tail) removes the log loss for both signs, even with measure $dt/Y$.

### First recover the absolute size

Let $c(j)=(-1)^{j-1}$. The [two cancellations](xi_liouville.md#two-cancellations) are

$$
\sum_{j\ge1}c(j)j^{-\rho}=0,\qquad
(\lambda*c)(n)=\mathbf1_{n=\square}-2\mathbf1_{n=2\square},
$$

where $*$ denotes Dirichlet convolution. Choose a fixed smooth function $w$ equal to 1 through $1/2$, zero from 1 onward, with values in $[0,1]$. Define for $v>0$

$$
f(v)=\sum_{j\ge1}c(j)(jv)^{-\rho}w(jv).
$$

We have $|v f'(v)|\ll_\rho 1$. Indeed by the first cancellation $f(v)=-\sum c(j)g(jv)$ with $g(z)=z^{-\rho}(1-w(z))$. Both $g$ and $z g'(z)$ vanish near zero, decay to zero at infinity and have integrable derivatives. The alternating sums are bounded by total variation, by pairing neighbors. The derivative series converges uniformly on compact subintervals of $v>0$ by the same tail estimate, justifying differentiation.

Regrouping a finite sum using the second cancellation gives

$$
Y^{-\rho}\sum_{d\le Y}\lambda(d) f(d/Y)
=\sum_{r\ge1}r^{-2\rho}
   \big(w(r^2/Y)-2^{1-\rho}w(2r^2/Y)\big)
\longrightarrow (1-2^{1-\rho})\zeta(2\rho)\ne0 .
$$

The limit uses absolute convergence, the Euler product at $2\rho$ and $|2^{1-\rho}|>1$. Partial summation with $f(1)=0$ therefore gives $\int_1^Y |L_0(t)|\,dt/t\gg_\rho Y^\beta$. There is no division by $\zeta'(\rho)$ or choice of a rightmost zero. Repetitions and equal real parts cause no change.

### Then use the last binary digit

Put $B(v)=\sum_{j\le v}c(j)$, the parity of $\lfloor v\rfloor$. Interchange a finite sum and an integral and use the convolution again:

$$
\begin{aligned}
\int_1^y B(y/t)L_0(t)\,\frac{dt}{t}
&=\int_1^y\sum_{j\le u}c(j)L_0(u/j)\,\frac{du}{u}\\
&=\int_1^y\left(\lfloor\sqrt u\rfloor-2\lfloor\sqrt{u/2}\rfloor\right)
       \frac{du}{u}=O(\sqrt y).
\end{aligned}
$$

Since $0\le B\le1$ and $B=1$ on $[1,2)$, use $|L_0|=L_0+2L_-$ to bound the integral of $|L_0|/t$ over $(y/2,y]$ by $O(\sqrt y)+2\int_1^y L_-(t)\,dt/t$ (extend $L_0$ by zero below 1). Sum over $y=Y,Y/2,\ldots$ down to 1. The absolute lower bound proves (2). This use of positivity is essential: a very large positive balance by itself would pass (1).

## What a run of misses costs

Set $Y=M^2$. On $[m^2,(m+1)^2)$ the measure $dt/t$ has mass at most $2/m$. Each step changes the balance by one. If $m$ is a pass, (1) bounds $L_-$ on this interval by $O(m D_M)$. If it is the $j$-th consecutive miss, go back to the preceding pass at $m-j$, using 1 as a starting point if necessary. The extra distance is at most $(m+1)^2-(m-j)^2\le 2(m+1)(j+1)$. Consequently

$$
\int_1^{M^2} L_-(t)\,\frac{dt}{t}
\ll M D_M+\sum_{\rm runs}(\text{run length})^2
\le M D_M+F(M)^2 . \tag{3}
$$

The first term is $M^{1+o(1)}$. If $F(M)\le\sqrt M$ at arbitrarily large $M$, (3) contradicts (2) for any $\beta>1/2$. Reflection excludes zeros on the left too. The same argument allows the **sum of squared run lengths** to be $M^{1+o(1)}$ along the selected sequence.

In particular let $R(M)$ be the longest consecutive run of misses. The sum of squared lengths is at most $M R(M)$. A zero with $\beta>1/2$ forces $R(M)\gg_\rho M^{2\beta-1}/\log M$ for all sufficiently large $M$. Thus a subpower bound on the longest run along any unbounded sequence would suffice even without a separate estimate for the count.

## Why even a small power saving in the count suffices

Let $\Theta=\sup_\rho\operatorname{Re}\rho$ over nontrivial zeros. The classical estimate we need is

$$
L_0(t)=O_\epsilon(t^{\Theta+\epsilon})\qquad(\epsilon>0). \tag{4}
$$

Here are details to cover $\Theta$ strictly between $1/2$ and 1 as well. The case $\Theta=1$ is immediate. Fix $\Theta<\sigma_0<1$. In discs centered at $2+iT$ with large $|T|$ and fixed radii below $2-\Theta$, choose the branch of $\log\zeta$ given at the center by the Euler product. Polynomial growth of zeta there gives $\operatorname{Re}\log\zeta\le C\log |T|$. Borel–Carathéodory on a slightly larger disc thus bounds $|\log\zeta|$ by $O(\log |T|)$ on a circle of radius strictly between $2-\sigma_0$ and $2-\Theta$. On radius $1/2$ it is bounded by the Euler product. Hadamard's three-circles theorem at radius $2-\sigma_0$ gives $O((\log|T|)^a)$ for some $a<1$. Hence $1/\zeta(\sigma+iT)\ll_{\eta,\sigma_0}|T|^\eta$ for every $\eta>0$ and $\sigma_0\le\sigma\le2$.

Apply truncated Perron to $\zeta(2s)/\zeta(s)$ at $z=\lfloor t\rfloor+1/2$, on $1+1/\log z$ up to height $z^2$. The coefficients have modulus one, so the truncation error is $O(z\log z/z^2)$ by summing the reciprocal distances to the half-integer near $z$ and using absolute convergence elsewhere. Shift to $\sigma_0$: the reciprocal zeta vanishes at 1, and $\zeta(2s)$ is bounded throughout. The horizontal sides cost $O(z^{1+2\eta-2})$, the new vertical side $O_{\eta,\sigma_0}(z^{\sigma_0+2\eta})$. Choose $\sigma_0$ and $\eta$ to prove (4). This is the usual Littlewood argument; compare [Simonič, (16)–(19)](https://arxiv.org/abs/2109.11744).

Now each missed interval in (3) costs at most $O_\epsilon(M^{2\Theta-1+2\epsilon})$ by (4). With an exception, choose a zero with $\beta>1/2$ as close to $\Theta$ as desired. Then

$$
\frac{M^{2\beta}}{\log M}\ll_{\rho,\epsilon}
M D_M+ F(M) M^{2\Theta-1+2\epsilon}.
$$

For any $\delta>0$ take $2(\Theta-\beta)+2\epsilon<\delta$. This proves the claimed $F(M)>M^{1-\delta}$ eventually, including the case of no rightmost zero. The statement concerns the exponent of the count; it does not imply that a positive fraction of the tests miss.

## Which part can be settled by existing estimates?

**Empty windows.** One can discard them for the exponent test. Using [Stadlmann, Theorem 1](https://arxiv.org/abs/2212.10867), the sum of squared prime gaps starting through $z$ is $O_\epsilon(z^{1.23+\epsilon})$. In $R\le m<2R$, $R$ a large power of two, the window has length at least $R$, lies above $m^2/2$, and its right endpoint $m^2+1-mD_m$ advances by at least $R$ since $D_m$ is constant there. A gap of length $g\ge R$ contains at most $O(g/R)$ such endpoints. Hence empty windows cost

$$
O\left(R^{-2}\sum_{p_j\le4R^2}(p_{j+1}-p_j)^2\right)
=O_\epsilon(R^{0.46+\epsilon}).
$$

Summing the dyadic ranges gives $o(\sqrt M)$. This particular estimate uses Stadlmann's theorem. Counting all misses in (3) needs no prime gap estimate.

**The direction assuming RH.** [Soundararajan's conditional bound](https://arxiv.org/abs/0705.0723) on $\sum_{n\le t}\mu(n)$ and $\lambda(n)=\sum_{d^2\mid n}\mu(n/d^2)$ give $L_0(t)\ll\sqrt t\log(2t)\exp(O(\sqrt{\log t}(\log\log t)^{14}))$ for large $t$. The extra logarithm pays for $\sum 1/d$. Thus $\max_{p\le u\le x}|L_m(u)|=o(H/\log x)$ since $\log D_m\asymp(\log m)^{2/3}$. The classical RH estimate $\pi(t)=\operatorname{li}(t)+O(\sqrt t\log t)$ supplies a prime in every sufficiently late window and $\gg h/\log x$ primes in the first half of $[p,x]$. Their total contribution is $\gg h^2/\log x$, beating the possible negative term. All sufficiently late tests pass. Neither conditional bound enters the implication from (3) to RH.

**What we can guarantee in both cases.** With an off-line zero, (2) also holds for $L_+=\max(0,L_0)$ by using $|L_0|=-L_0+2L_+$ in the same parity integral. If $J_m\le0$, then $L_m(x)\le h$, since $L_m(u)\ge L_m(x)-(x-u)$ and $P(u)\ge0$. Thus the contribution of any such interval to the positive integral is $O(D_M)$. Repeating the count after (4) shows that strict decreases **plus** empty windows number more than $M^{1-\delta}$ for any fixed $\delta>0$ eventually. Use $\delta/2$ first and subtract the empty windows to retain the claim for strict decreases alone. The same subtraction gives as many strict increases in the off-line case. Under RH every sufficiently late merge strictly decreases the score by the preceding paragraph. Together these prove the unconditional lower bound on the number of strict decreases.

## Checks and reproduction

The [integer script](../experiments/xi/directions.py) keeps two running sums of the step sequence. With $C(t)=\sum_{u\le t}L_0(u)$, the first term of $J_m$ is $C(x)-C(p-1)-hL_0(m)$. Prime counts and sums give the second term. The script independently expands the before and after group squares at 121 endpoints. A second sieve checks the alternating divisor sum at all 3,071 squares and recalculates every available $J_m$ by weighting the individual steps.

At $m=3{,}072$ the chosen prime was $9{,}240{,}601$; the drop was $1{,}588{,}510{,}552$. The longest run of increases through this point was 18, at $m=1{,}451,\ldots,1{,}468$.

As controls, keep every prime at $-1$ and at the other indices step toward either $+\lfloor t^{3/4}\rfloor$ or $-\lfloor t^{3/4}\rfloor$, stepping down at equality. The negative control missed every available test and the positive control passed every one, ending at $170{,}266$. The changed walks violate the divisor identity used in (2). These checks show exactly where a one-sided test needs that identity. They are finite and concern no zeta zeros.

```sh
mkdir -p build
uv run --no-project experiments/xi/directions.py > build/xi-directions.txt
cmp build/xi-directions.txt experiments/xi/out-directions.txt
```
