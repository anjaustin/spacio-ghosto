# Can the prime-factor signs reinforce each other?

**27 December 2026 · [The parity calculation](xi_bridge.md#a-positive-average-from-integer-division) · [The absolute bit errors](xi_budget.md) · [Code](../experiments/xi/liouville.py) · [Results](../experiments/xi/out-liouville.txt)**

Count the prime factors of an integer, including repeats. Take a step up for an even count and down for an odd count. For instance $12=2\cdot2\cdot3$ gives a down step and $14=2\cdot7$ an up step. These signs are the Liouville function $\lambda(n)=(-1)^{\Omega(n)}$.

We can reset this walk to zero at the start of each test. Split the steps into groups using just the large primes, and keep one running balance per group. We can bound the **sum of the squares of the separate balances** at every sufficiently large scale. We need an upper bound on how much larger the square can get when we add the balances first.

This gives a specific question about correlations. **We have no independent proof of the required bound.** The implication from a bound to RH below is a hand argument. It uses no verified height, zero density estimate, volume comparison or proof replay.

## The comparison

At round $k\ge1$ take $N=4^k$, $X=4kN$, $y=k^2$. Use only steps $N<n\le X$. Let

$$
b(n)=\prod_{\substack{p>y\\v_p(n)\ {\rm odd}}}p,\quad
L_b(t)=\sum_{\substack{N<n\le t\\ b(n)=b}}\lambda(n),\quad
L(t)=\sum_b L_b(t).
$$

An empty product is 1. For example, at $k=3$ both $88=8\cdot11$ and $110=10\cdot11$ have label 11, and $11^2$ has label 1. For integers $t=N+1,\ldots,X$ form

$$
A_k=\sum_t |L(t)|,\qquad E_k=\sum_t L(t)^2,\qquad
G_k=\sum_t\sum_b L_b(t)^2 .
$$

Here $A_k^2\le (X-N)E_k$. Going up a long way and then coming back down costs something even if the final balance is zero.

We obtain

$$
\boxed{\begin{gathered}
G_k=X^{2+o(1)},\\
\mathrm{RH}\quad\Longleftrightarrow\quad
\text{for every }\epsilon>0\text{ there are arbitrarily large }k
\text{ with }E_k\le X^\epsilon G_k .
\end{gathered}}
$$

In particular **$E_k\le k^{100}G_k$ at arbitrarily late rounds would suffice**. We do not assert that RH gives this specific rate. The comparison is a separate test with the same infinite answer as the [LCM test](xi_gaps.md#what-we-can-prove); the two finite scores need not coincide.

## What we can bound already

Expand the group squares. Each ordered pair $m,n$ in the block has weight $X+1-\max(m,n)$, at most $X$. It enters $G_k$ if every prime above $y$ occurs an even number of times in $mn$. Write

$$
m=g a u^2,\qquad n=g b v^2
$$

by taking $g$ to be the gcd of the two squarefree parts. Then $g,a,b$ are pairwise coprime and squarefree, and $q=ab$ is a product of distinct primes at most $y$. For fixed $q$ there are $2^{\Omega(q)}$ choices of $a,b$. For each $g\le X$ there are at most $X/(g\sqrt q)$ choices of $u,v$. Discarding all signs and further restrictions gives

$$
G_k\le X^2(1+\log X)\prod_{p\le k^2}(1+2/\sqrt p)=X^{2+o(1)} .
$$

Indeed $\sum_{p\le k^2}p^{-1/2}=O(k/\log k)$ by partial summation of the Chebyshev bound $\pi(z)=O(z/\log z)$. In the other direction, each prime $X/2<p\le3X/4$ eventually has its own group containing only $p$, contributing at least $X/4$. The prime number theorem gives $G_k\gg X^2/\log X$.

There is an exact averaging interpretation. Keep the minus sign at every small prime. Independently choose a fair sign at each prime $y<p\le X$, extending completely multiplicatively. In the expectation of $E_k$ each pair with different labels disappears, and each remaining pair has its original sign. Thus the mean is **exactly $G_k$**. This calculation uses no randomness assumption about the actual primes.

What remains is a **one-sided** estimate for

$$
E_k-G_k=
2\!\!\sum_{\substack{N<m<n\le X\\b(m)\ne b(n)}}(X+1-n)\lambda(m)\lambda(n).
\tag{1}
$$

For example an upper bound of $(k^{100}-1)G_k$ along an unbounded sequence would work. Taking absolute values separately inside (1) would cost order $X^3$: the total unsigned weight is $\sum_t(t-N)^2$, and even the unsigned weight of equal labels is only $X^{2+o(1)}$.

## Merging two groups at a time

Write $G(z)$ for the grouped square sum with the threshold $y$ replaced by $z$. Start at $G(y)=G_k$. Remove one prime at a time from the labels, in increasing order, ending at $G(X)=E_k$. When we remove $p$, the labels $b$ and $pb$ merge. The following formula shows exactly which correlations to estimate.

Let $b_z(m)$ denote the product defining the label with threshold $z$. Put

$$
U_{p,b}(u,v)=\sum_{\substack{u<m\le v\\v_p(m)\ {\rm even}\\ b_p(m)=b}}\lambda(m),
\qquad
A_b(t)=U_{p,b}(N,t),\quad B_b(t)=U_{p,b}(N/p,t/p).
$$

Here $b$ ranges over labels made up of primes strictly above $p$. The balances just before the merge are $A_b(t)$ and **$-B_b(t)$**: strip one $p$ from an odd power and use $\lambda(pm)=-\lambda(m)$. We are comparing the same sum at two different scales. Define

$$
r_p=\frac{2\sum_{b,t} A_b(t)B_b(t)}
{\sum_{b,t}(A_b(t)^2+B_b(t)^2)} .
$$

The denominator is $G(p^-)$; the merged balance is $A_b-B_b$. Every grouped sum is positive since the very first step gives 1. Hence $-1\le r_p<1$ and

$$
\frac{G(p)}{G(p^-)}=1-r_p,\qquad
\frac{E_k}{G_k}=\prod_{y<p\le X}(1-r_p)
\le \exp\left(-\sum_{y<p\le X}r_p\right).
$$

**A sufficient next estimate:** prove $\sum_{y<p\le X}r_p\ge -\sqrt{k}$ at arbitrarily large $k$. Indeed $\sqrt{k}=o(\log X)$. This particular bound is a proposed target only. The exact product retains more information.

**Follow-up.** We [computed every merge through round 9](xi_merges.md) and bounded the total absolute error in a positive approximation for the primes above $X/2$. The remaining unknown is the location of the largest fractional drop. A [second test](xi_directions.md) uses only the direction of one merge near each square.

### Why we must keep the decreases

At threshold $X/2$, the only steps outside group 1 are the primes above $X/2$, each alone with sign $-1$. Write $P(t)$ for their count through $t$, zero up to $X/2$. We have the exact identity and **unconditional** asymptotic

$$
G(X/2)=\sum_t\big((L(t)+P(t))^2+P(t)\big)
\sim \frac{X^3}{24\log^2 X}.
$$

In fact the prime number theorem gives $P(t)=(t-X/2)_+/\log X+o(X/\log X)$ uniformly. Also $L(t)=O(X/\log^2 X)$ uniformly. To see the latter, use the [classical Möbius estimate, (1.3)](https://arxiv.org/html/1203.0596v3) with exponent 2, and $\lambda(n)=\sum_{d^2\mid n}\mu(n/d^2)$ by prime factorization. In the sum through $u$ take $d\le u^{1/4}$ first, where $\log(u/d^2)\ge(\log u)/2$; the rest costs $O(u^{3/4})$ by counting. Apply this at $t$ and $N$. Finally $\sum_{t>X/2}(t-X/2)^2\sim X^3/24$.

Thus $G(X/2)/G_k=X^{1+o(1)}$. Even with the actual signs, counting only increases through this point would cost at least that factor. In particular $\sum_{y<p\le X/2}\max(0,-r_p)\ge(1-o(1))\log X$. The proposed estimate needs the **signed** correlations across primes. The quantity ultimately bounded is still a sum of squares over all positions.

## Why a reset cannot hide a zero

Suppose $\zeta(\rho)=0$, $1/2<\beta=\operatorname{Re}\rho<1$. We will show that for **every sufficiently large** $k$,

$$
A_k\gg_\rho N^{1+\beta}/k^2,\qquad
E_k\gg_\rho N^{1+2\beta}/k^5 . \tag{2}
$$

The idea is to recover a nonzero number at this particular $\rho$ from a weighted sum of the signs. The terms before the reset will have negligible total weight. We never divide by $\zeta'(\rho)$ or select a zero of largest real part.

### Two cancellations

The [last binary digit of a quotient](xi_bridge.md#a-positive-average-from-integer-division) has successive differences $c(j)=(-1)^{j-1}$. Its alternating Dirichlet series is

$$
\eta(s)=\sum_{j\ge1} c(j)j^{-s}=(1-2^{1-s})\zeta(s)\qquad(\operatorname{Re}s>0),
$$

with the removable value at 1. Thus $\eta(\rho)=0$. The other identity is elementary:

$$
\sum_{d\mid n}\lambda(d)c(n/d)=
\mathbf1_{n=\square}-2\mathbf1_{n=2\square}.
$$

Indeed $\sum_{d\mid n}\lambda(d)=\mathbf1_{n=\square}$ by a geometric sum at each prime, and $c(j)=1-2\mathbf1_{2\mid j}$.

Let $H=2kN$. Use a weight $w(t)$ equal to the probability that $H+U_1+\cdots+U_k\ge t$, where the $U_i$ are independent uniforms on $[0,2N]$. This is just a convenient polynomial on each piece. It equals 1 through $H$ and 0 from $X$ on. Put

$$
f(t)=t^{-\rho}\sum_{j\ge1}c(j)j^{-\rho}w(jt).
$$

Group a finite sum by $n=dj$:

$$
\sum_{d\le X}\lambda(d)f(d)
=\sum_{r\ge1}r^{-2\rho}\big(w(r^2)-2^{1-\rho}w(2r^2)\big)
\longrightarrow (1-2^{1-\rho})\zeta(2\rho)\ne0 . \tag{3}
$$

Absolute convergence follows from $2\beta>1$. The Euler product there is nonzero, and $|2^{1-\rho}|>1$.

### Removing every term through $N$

For $0\le r\le k$ we have $\|w^{(r)}\|_\infty\le N^{-r}$, using weak derivatives. Each differentiation replaces one uniform density by the difference of its endpoint masses divided by $2N$, of total variation $1/N$. The undifferentiated step has size at most 1.

For $d\le N$ define $g(v)=v^{-\rho}(1-w(dv))$ for $v>0$, zero otherwise. This vanishes up to $H/d$. Since $\eta(\rho)=0$, the modulus of the inner sum in $f(d)$ equals that of the alternating sum of $g$ at the integers. For $\Delta g(j)=g(j+1)-g(j)$,

$$
\left|\sum_{j\in\mathbb Z}(-1)^j g(j)\right|
\le 2^{-k}\sum_{j\in\mathbb Z}|\Delta^k g(j)|
\le 2^{-k}\int_{\mathbb R}|g^{(k)}(v)|\,dv .
$$

Each shift reverses the alternating sign; the boundary terms vanish because $g(j)\to0$ at both ends. For the last bound express the difference as the integral of $g^{(k)}(j+u_1+\cdots+u_k)$ on the unit cube. One integration variable together with the sum over $j$ covers the line once.

For fixed $\rho$ the rising factorial obeys $|(\rho)_a|\le C_\rho a!$: bound each $|1+(\rho-1)/j|$ by $\exp(|\rho-1|^2/(2j^2))$. On $H/d\le v\le X/d$, Leibniz's rule gives

$$
|g^{(k)}(v)|
\le C_\rho v^{-\beta}(d/N)^k
\sum_{a=0}^k (kN/(dv))^a
\le 2 C_\rho v^{-\beta}(d/N)^k.
$$

Here $\binom ka a!\le k^a$. Above $X/d$ the integral is at most $C_\rho k!(X/d)^{1-\beta-k}/(k+\beta-1)$. Both ranges together cost $O_\rho((X/d)^{1-\beta}(d/N)^k)$. Therefore

$$
\sum_{d\le N}|f(d)|
\ll_\rho 2^{-k}X^{1-\beta}
\sum_{d\le N}\frac1d(d/N)^k
\le 2^{-k}X^{1-\beta} O_\rho(1)=o(1).
$$

The sum is at most 1 and $2^{-k}=N^{-1/2}$. This is where the endpoint $4kN$ and the strict inequality $\beta>1/2$ enter.

### Charging the running balances

On $N\le t\le X$ there are at most $4k$ summands in $f(t)$. The product rule and $\|w'\|_\infty\le1/N$ give $|f'(t)|\ll_\rho k^2 N^{-1-\beta}$ almost everywhere. Since $f(X)=0$,

$$
\left|\sum_{N<d\le X}\lambda(d)f(d)\right|
=\left|\sum_{t=N+1}^{X-1} L(t)(f(t)-f(t+1))\right|
\ll_\rho k^2 N^{-1-\beta} A_k .
$$

The left side stays bounded below by (3) and the removal estimate. This proves the first bound in (2); Cauchy–Schwarz gives the second. Hence $E_k/G_k\ge X^{2\beta-1-o(1)}$. Any single fixed exception on the right suffices, including a repeated zero or one tied with others. Reflection covers exceptions on the left. There is no assumption that the supremum of the real parts is attained.

For the converse we use the classical consequence of RH $\sum_{n\le t}\lambda(n)=O_\delta(t^{1/2+\delta})$ for every $\delta>0$ (Titchmarsh, *The Theory of the Riemann Zeta-Function*, Theorem 14.25(C); see also [Chinis, introduction](https://arxiv.org/abs/2007.06788)). Subtracting the value at $N$ gives $E_k=O_\delta(X^{2+2\delta})$. Use the lower bound on $G_k$ and take $2\delta<\epsilon$. This proves the stated equivalence.

For related local lower bounds on the summatory Möbius function see [Pintz, *Oscillatory properties of M(x)*, I, Theorem (3.1)](https://doi.org/10.4064/aa-42-1-49-55). The broader approximation approach using dilated remainders is classical; see [Báez-Duarte](https://arxiv.org/abs/math/0202141) and [Bagchi](https://arxiv.org/abs/math/0607733). We make no priority claim.

## A control with exactly the same group squares

Keep the signs at primes through $y=k^2$, and set the signs at **all** larger primes to $+1$. Call the resulting completely multiplicative function $a_y$. Within each group this multiplies every step by the fixed sign $\lambda(b)$, so **$G_k$ stays identical**, even before summing over $t$. The altered walk eventually agrees with every fixed initial list of signs as $k$ increases.

Nevertheless its square sum is $X^{3-o(1)}$. Write $a_y=\mathbf1*h$ with Dirichlet convolution, $\mathbf1(n)=1$, $h$ multiplicative, $h(p^r)=2(-1)^r$ for $p\le y$, $r\ge1$, zero for other prime powers. Then

$$
\sum_{n\le t}a_y(n)=c_y t+O(t^{3/4}e^{O(\sqrt k)}),\qquad
c_y=\prod_{p\le y}\frac{p-1}{p+1}=X^{-o(1)} .
$$

Indeed replacing the floors in $\sum_{d\le t} h(d)\lfloor t/d\rfloor$ by $t/d$ and extending to infinity costs at most $t^{3/4}\sum_d |h(d)|d^{-3/4}$. The product for this sum has log $O(\sum_{j=2}^{k^2}j^{-3/4})=O(\sqrt k)$. For $c_y$ use $\sum_{j=2}^{k^2}1/j=O(\log k)$. Throughout $X/2\le t\le X$ the reset balance is at least $c_y X/4$ eventually. This proves the claim, with the trivial $X^3$ upper bound. A proof based on the sign average alone would also permit this example. The actual minus signs at the large primes matter.

## Checks and reproduction

The [script](../experiments/xi/liouville.py) calculates all four scores for $1\le k\le9$ using integer arithmetic. When a step $s$ changes a group balance $v$, the sum of group squares changes by $2vs+1$. We checked the labels by trial division and both square sums by expanding all ordered pairs through $k=3$, and averaged all 64 assignments of prime signs at $k=1$. The prime-by-prime calculation through $k=4$ checks both the product and the $X/2$ identity. At 4 we counted 255 increases and 303 decreases.

At $k=9$, $N=262{,}144$ and $X=9{,}437{,}184$. The [exact results](../experiments/xi/out-liouville.txt) give these rounded ratios:

| Square sum | Divided by $G_k$ |
|---|---:|
| Starting groups, $p>81$ in the labels | 1 |
| Groups after removing primes through $X/2$ | 5,075.63 |
| Final, actual signs | 0.67944 |
| Final, large primes changed to $+1$ | 5,349.48 |

The $X/2$ column at 9 uses the singleton identity directly. This first script skips intermediate thresholds at 9; the [full calculation](xi_merges.md#how-we-checked-the-merges) checks them separately. The ratios are finite examples.

For (3) we used the exact formula

$$
w(t)=1-\frac{\sum_{j=0}^k(-1)^j\binom kj(t-H-2Nj)_+^k}{k!(2N)^k}
$$

from inclusion-exclusion on a cube. At $k=4$ the program checks every convolution coefficient and compares the two smoothed sums using Arb at the first zeta zero. That zero is on the line; the **finite identity** is valid there and the limiting argument above requires $\beta>1/2$.

For a separate control replace $\eta(s)$ by $\eta(s)(1+(7/4)2^{-s})^2$ and divide the Dirichlet series of $\lambda$ by the same polynomial, leaving the convolution unchanged. The inserted factor vanishes to order two along the sequence $(\log(7/4)+(2j+1)\pi i)/\log 2$. The script checks the modified coefficients exactly and checks the finite identity at $j=0$, where the unmodified $\eta$ is nonzero. For this example it reports the part through $N/4$ since the new shifts reach $4d$. These coefficients are deliberately altered. No modification is used in the Liouville scores.

```sh
mkdir -p build
uv run --no-project experiments/xi/liouville.py > build/xi-liouville.txt
uv run --no-project experiments/xi/liouville.py --bits 512 > build/xi-liouville-high.txt
cmp build/xi-liouville.txt build/xi-liouville-high.txt
cmp build/xi-liouville.txt experiments/xi/out-liouville.txt
```
