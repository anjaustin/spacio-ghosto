# What the quotient actually spends

**27 December 2026 · [Signed factorials](xi_lmm_signed.md) · [Square tests](xi_streaks.md) · [LMM results](xi_lmm_synth.md) · [Code](../experiments/xi/mass.py) · [Output](../experiments/xi/out-mass.txt)**

The [continuous error bound](xi_lmm_signed.md#why-even-a-signed-sum-must-pay) leaves a question. Could the extra factors in our multiple be much cheaper than the bound suggests? For the specific integer quotient $B_N$ we built, we can now determine the exponent of the **actual extra bits**:

$$
\boxed{\log_2(B_N/P_N)=N^{1+2\Theta+o(1)}.} \tag{1}
$$

Here $\Theta$ is the supremum of the real parts of the nontrivial zeta zeros. The log differs from the difference of the two integer bit lengths by less than one. This estimate concerns our construction alone. The same proof improves our earlier estimate for the Liouville walk and gives a two-sided estimate for the original LCM products.

## A common estimate for three sums

For a real function $f$, write $f_\pm=\max(0,\pm f)$. Use $T(v)=\max(0,\min(2v-1,2-v))$, $c=\log2$, and

$$
g(v)=\sum_k\mu(k)T(v/k),\qquad
A(v)=\sum_{n\le v}(-1)^{\Omega(n)},\qquad
L(v)=\mathbf1_{v\ge1}\left(\sum_r\Lambda(r)T(v/r)-cv\right).
$$

Let $\rho$ be any one nontrivial zero of multiplicity $m$ and real part $\beta$. For **each sign**, and at **every sufficiently large** $X$, we get

| Function | Lower bound for $\displaystyle\int_0^X f_\pm(u)\,du$ | Range |
|---|---:|---|
| $g$ | $\gg_\rho X^{1+\beta}(\log X)^{m-1}$ | All nontrivial zeros |
| $A$ | $\gg_\rho X^{1+\beta}(\log X)^{m-1}$ | $\beta>1/2$ |
| $L$ | $\gg_\rho X^{1+\beta}$ | All nontrivial zeros |

The [earlier Liouville proof](xi_directions.md#a-negative-balance-forced-by-any-one-zero) gave $X^\beta/\log X$ with measure $du/u$. Even after switching to the smaller measure $du/X$, the table removes the log loss. The change that makes this possible is to give the distant past a decreasing weight in **both** the oscillating and the positive averages.

## First detect size without a sign

Put $e_l=(-1)^{l-1}$, $D_f(v)=\sum_l e_l f(v/l)$. Each function vanishes near zero. Suppose $D_f(v)=O(v^\alpha)$ at infinity for some $0\le\alpha<\beta$. Write

$$
J(s)=\int_0^\infty D_f(v)v^{-s}\frac{dv}{v}.
$$

Suppose $J$ has order of vanishing $q\le m-1$ at $\rho$, with $q=0$ meaning a nonzero value. Set $r=m-1$. Take $w=1$ through $1/2$, zero from $3/4$ on, and $1-10z^3+15z^4-6z^5$ between, with $z=4t-2$ at argument $t$. Its first two derivatives join continuously. Consider

$$
I=\int_0^\infty D_f(v)(v/X)^{-\rho}\log^r(v/X)\,w(v/X)\frac{dv}{v}.
$$

Replacing $w$ by 1 costs $O_\rho(X^\alpha)$: start the error integral at $X/2$ and use $\alpha<\beta$. The result after replacement is

$$
X^\rho\sum_{j=0}^r\binom rj(-\log X)^{r-j}(-1)^j J^{(j)}(\rho).
$$

The first nonzero term is $j=q$. Consequently $|I|\gg_\rho X^\beta(\log X)^{r-q}$.

Now expand $D_f$ and set $v=lu$. The weight multiplying $f(u)$ in $du/u$ is

$$
K(u/X),\qquad K(h)=\sum_l e_l(lh)^{-\rho}\log^r(lh)\,w(lh).
$$

It vanishes for $h\ge3/4$. We claim $|K(h)|\ll_\rho h^2$. The alternating Dirichlet series $\eta(s)=(1-2^{1-s})\zeta(s)$ vanishes to order $m$ at $\rho$, so replacing $w$ by 1 gives zero, including all the log terms. The differentiated series converge locally uniformly for $\operatorname{Re}s>0$ by partial summation. It remains to bound the alternating sum of $b(lh)$, where

$$
b(t)=t^{-\rho}\log^r t\,(1-w(t))\quad(t>0),\qquad b(t)=0\quad(t\le0).
$$

The third weak derivative is integrable. Extend the sum to all integers and difference three times. Each difference multiplies an alternating sum by $-2$ and there are no boundary terms since $b$ tends to zero at both ends. Writing each difference as an integral over $[0,h]$ gives

$$
|K(h)|\le\tfrac18\sum_{l\in\mathbb Z}|\Delta_h^3 b(lh)|
\le\tfrac18 h^2\|b'''\|_1.
$$

One integration variable and the sum cover the real line; the other two contribute $h^2$. We have proved

$$
X^\beta(\log X)^{r-q}\ll_\rho
\int_0^{3X/4}|f(u)|(u/X)^2\,\frac{du}{u}. \tag{2}
$$

## A positive average with a short tail

Use $\phi(t)=t(1-t)_+$ for $t\ge0$. The point of the factor $1-t$ is that the alternating sum stays nonnegative. Put $P(y)=\sum_l e_l\phi(l/y)$. For $y\ge1$, direct sums of $l$ and $l^2$ give

$$
y^2P(y)=
\begin{cases}
d(2d+1-y)&2d\le y<2d+1,\\
(d+1)(y-2d-1)&2d+1\le y<2d+2 .
\end{cases}
$$

In particular $0\le P(y)\le1/y$ and $P(Z/u)\ge3/16$ on $Z/2\le u\le3Z/4$. Below $y=1$ the sum is zero. Without the taper, the sum of $e_l l/y$ through $l\le y$ is $-1/2$ at 2.

For $Z\le X$, another change of variables gives

$$
\int_0^Z f(u)P(Z/u)\,\frac{du}{u}
=\int_0^Z D_f(v)\phi(v/Z)\,\frac{dv}{v}=O(Z^\alpha).
$$

Thus for either choice of sign,

$$
\int_{Z/2}^{3Z/4}|f(u)|\,\frac{du}{u}
\ll Z^\alpha+\frac1Z\int_0^X f_\pm(u)\,du.
$$

Indeed $|f|=2f_\pm\mp f$ and $P(Z/u)\le u/Z$. The intervals with $Z=(2/3)^j X$, $j\ge0$, cover $(0,3X/4]$. Multiply by $(Z/X)^2$ and sum. The right side totals $O(X^\alpha+X^{-1}\int_0^X f_\pm)$, with **no logarithmic factor**. Equation (2) now gives the asserted lower bounds once we check the three transforms.

## Arithmetic inputs

* **Möbius sum.** Since $\sum_l g(v/l)=T(v)$, $D_g(v)=T(v)-2T(v/2)$. We can take $\alpha=0$. The transform is $(1-2^{1-s})H(s)$, with $H(s)=(3-2^s-2^{1-s})/(s(1-s))$. Neither factor vanishes in the strip, so $q=0$.
* **Liouville walk.** The [square divisor identity](xi_liouville.md#two-cancellations) gives $D_A(v)=\lfloor\sqrt v\rfloor-2\lfloor\sqrt{v/2}\rfloor$. Here $\alpha=1/2$, and $J(s)=(1-2^{1-s})\zeta(2s)/s$ is nonzero at $\rho$ when $\beta>1/2$ by the Euler product. Again $q=0$.
* **Prime sum.** Let $S(v)=\sum_r\Lambda(r)T(v/r)$ and $Q(v)=\sum_n(\log n)T(v/n)$. Using $\sum_{d\mid n}\Lambda(d)=\log n$ gives

  $$
  D_L(v)=Q(v)-2Q(v/2)-cv\sum_{l\le v} e_l/l .
  $$

  Comparing with the integral of $(\log t)T(v/t)$ costs $O(\log(2v))$ for $v\ge2$ by total variation. Thus $Q(v)=v(c\log v+C)+O(\log(2v))$ with $C=\int(\log t)T(1/t)dt$. The leading difference is $c^2v$, canceled by the last term up to $O(1)$. Take $\alpha=\beta/2$. For $\operatorname{Re}s>1$ the Euler product gives

  $$
  J(s)=-(1-2^{1-s})\left(H(s)\zeta'(s)+c\,\frac{\zeta(s)}{s-1}\right).
  $$

  The integral continues this identity to $\operatorname{Re}s>0$. At $\rho$ the derivative term has order $m-1$ and the second term has order $m$, so $q=m-1$. This accounts for the missing log power in the last line of the table.

All three applications take one fixed zero. No separation of competing frequencies or assumption of a rightmost zero is needed.

## From the estimates to integer costs

**The actual quotient.** Use $X=N^2$ and the [coefficients $b_j$](xi_lmm_signed.md#how-to-build-the-multiple). Grouping by $j=rl$ in $\sum_r\Lambda(r)\sum_l g(X/(rl))$ gives the exact identity

$$
\log B_N-N S(X)=\sum_{j=2}^{2X}\big(b_j-Ng(X/j)\big)\log j. \tag{3}
$$

Every term is nonnegative. On $[X/j,X/(j-1)]$ the parenthesis is at least $N$ times the rise from the left endpoint to the maximum. These intervals join from $1/2$ to $X$. Since $g(1/2)=0$, adding the rises up to a point of overall maximum bounds that maximum from above. Thus (3) is at least $cN\max_{0<v\le X}g(v)$ because $\log j\ge c$. By the first line of the table this is $\gg_\rho NX^\beta(\log X)^{m-1}$.

There is also a rounding cost $\gg X\log X$. For $X<j\le2X$ we have $Ng(X/j)=N(2X/j-1)$. On $[X,2X]$ this function decreases from $N$ to 0 with slope of magnitude at most $2/N$. For each $0\le k<N$ the values in $(k,k+1/2)$ therefore occupy an interval of length at least $N/4$. At each integer inside, rounding upward costs at least $1/2$. These disjoint intervals account for $\gg X$ integers.

Conversely (3) is $O(X\log(2X)+NV_X)$ by the same [cell variation estimate](xi_lmm_signed.md#accounting-for-all-the-errors): the value at the right endpoint of each unit cell costs at most 1 plus $N$ times its variation. Finally $\log P_N=NS(X)+O(X)$ by the [row count](xi_lcm.md#the-prime-powers-counted-by-a-row). The rounding lower bound absorbs this $O(X)$. Taking $\beta$ arbitrarily close to $\Theta$ and using the upper estimate for $V_X$ proves (1). This is an estimate of the extra factors in **this particular multiple**, separate from the deviation of $P_N$ from its bit budget.

**The original product.** The prime sum $S$ is Lipschitz on $[1,\infty)$ by the [slope bound](xi_bridge.md#a-positive-average-from-integer-division). Integrating $L_\pm$ over $[n^2,(n+1)^2]$ therefore gives $2(\log P_n-cn^3)_\pm+O(n^2)$ by the same row count and $L(v)=O(v)$. At $X=N^2$ the total error is $O(N^3)$. Thus every zero with $\beta>1/2$ forces

$$
\sum_{n<N}(\log P_n-cn^3)_\pm\gg_\rho N^{2+2\beta}
$$

for both signs at every sufficiently large cutoff. The shifted balance from integer rounding cannot hide this mass.

**Miss streaks.** Let $V$ denote [maximum squared variation](xi_streaks.md#how-much-can-the-tally-swing) of $A$ and $R(M)$ the longest miss streak in the [one-merge test](xi_directions.md#the-integer-calculation). For every zero with $\beta>1/2$ we obtain

$$
\boxed{ R(M)V(M^2)\gg_\rho M^{1+4\beta}(\log M)^{2m-2}. } \tag{4}
$$

Use the [distances $d_j$ from the preceding good square](xi_streaks.md#from-swings-to-streaks) for the negative sign. A bad square is a miss. Selecting the largest distance on each bad run gives $\sum_{j<M} d_j^2\le R(M)V(M^2)$ because the selected changes are disjoint. On $[j^2,(j+1)^2)$ we have $A_-\le3jD_M+d_j+2j+1$, where the threshold multiplier $D_M=M^{o(1)}$. These intervals have length at most $2M$. Cauchy–Schwarz gives

$$
\int_0^{M^2}A_-(u)\,du
\ll M^3 D_M+M^{3/2}\sqrt{R(M)V(M^2)}.
$$

The second line of the table dominates the first term, giving (4). Also $V(X)\gg_\rho X^{2\beta}(\log X)^{2m-2}$ by the maximum height alone. These are lower bounds if an exception exists. The missing independent upper bound on the length of the runs remains open here.

## Checks

The [script](../experiments/xi/mass.py) checks the two quadratic pieces, the three divisor identities and (3) with rationals and Arb. It integrates the positive average of the walk in two ways using exact rationals. Doubling the weight of 2 breaks the prime identity. It also tests the smoothed transform at the first zeta zero and a nonzero point. Multiplying the alternating series by $1+(7/4)2^{-s}$ once or twice inserts a simple or double zero at $(\log(7/4)+i\pi)/\log2$. Only the double insertion cancels the log-weighted term there. This last test changes the oscillating transform alone; the sign proof uses the original alternating coefficients.
