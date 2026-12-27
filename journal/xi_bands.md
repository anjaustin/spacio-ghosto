# Three ranges of primes and a small table of integers

**27 December 2026 · [Adding the bit errors](xi_budget.md) · [The LCM product](xi_lcm.md) · [Code](../experiments/xi/bands.py) · [Results](../experiments/xi/out-bands.txt)**

We started with a product that can take a cube's worth of bits just to write down. Here is a way to ask the infinite question with **$2k+3$ signed counters** at scale $m=2^k$. Pass through three adjacent ranges of ordinary primes. The middle range counts negatively. After the pass we can discard the primes.

At $k=64$ the table fits in **9,776 bytes** with fixed-width packing. The input goes up to $2^{130}$. This is a bound on the size of the retained data. Finding and visiting all those primes would still be an enormous computation.

The loss we can afford is subtle. Averaging signed errors can hide an oscillation completely. We use a few different weights on the same interval. We prove below that if there is a misplaced zero, the weighted sums cannot **all** keep hiding it.

## The test

Let $k\ge2$, $m=2^k$, $X=m^2$, $d=2k$, $L=2^{7k+8}$ and $D=\operatorname{lcm}(1,\ldots,d+2)$. Start $A,B,M_2,\ldots,M_{d+2}$ at zero. For each prime $p$ in $[X/2,4X)$ take $q$ from the table and form

$$
\lambda_p=\lfloor L\log_2 p\rfloor,\quad
v_0=\left\lfloor\frac{X\lambda_p}{p}\right\rfloor,\qquad
v_{i+1}=\left\lfloor\frac{(p-q)v_i}{q}\right\rfloor .
$$

The definition is integer-only if desired: $\lambda_p=\operatorname{bitlength}(p^L)-1$. For the small runs we enclose the logarithm by Arb and require an unambiguous floor. The divisions by $q$ are binary shifts.

| Prime range | $q$ | Add to $A$ | Add to $B$ | Add to each $M_i$, $2\le i\le d+2$ |
|---|---:|---:|---:|---:|
| $[X/2,X)$ | $X/2$ | 0 | 0 | $v_i$ |
| $[X,2X)$ | $X$ | $v_0+2v_1$ | $-v_0$ | $-3v_i$ |
| $[2X,4X)$ | $2X$ | $-2v_1$ | $2v_0$ | $2v_i$ |

For $0\le j\le d$ put

$$
\begin{aligned}
a&=\frac D{d+1},\qquad b_j=\frac{D(j+1)}{(d+1)(d+2)},\\
F_{k,j}&=a A+b_j B-LX(a+b_j)\\
&\quad+\binom dj\sum_{i=j}^d(-1)^{i-j}\binom{d-j}{i-j}
                    \frac{D\,M_{i+2}}{(i+1)(i+2)} .
\end{aligned} \tag{1}
$$

Every coefficient is integral: consecutive integers are coprime. Keep just the middle columns

$$
\mathcal J_k=\{j:|j-k|\le\lfloor k/\operatorname{bitlength}(k)\rfloor\},
\qquad Z_k=\frac{\max_{j\in\mathcal J_k}|F_{k,j}|}{mLD}.
$$

For example at $k=64$ we need **19 comparisons**. Our hand deduction is

$$
\boxed{\displaystyle \mathrm{RH}\quad\Longleftrightarrow\quad
 |F_{k,j}|<mLD\ \text{for all }j\in\mathcal J_k
 \text{ at arbitrarily large }k.} \tag{2}
$$

In fact for $\alpha=\sup_\rho(\operatorname{Re}\rho-1/2)$ over nontrivial zeta zeros,

$$
\lim_{k\to\infty}\frac{\log_2(1+Z_k)}{k}=2\alpha .
$$

So even a polynomial bound in $k$ at arbitrarily late rounds would do. We do **not** know how to prove that bound independently. The reduction uses classical zero density and the explicit formula; the [finite check through 64](#finite-range-and-controls) also uses a verified height. The [absolute bit score](xi_gaps.md#what-we-can-prove) and (2) have the same infinite answer. This is not a reconstruction of individual products or an equality of the two finite tests.

**Storage.** Each $v_i$ lies between zero and $2(d+2)L$. Each counter has magnitude at most $4X\cdot6(d+2)L$. This takes $O(k)$ bits per counter and $O(k^2)$ bits in total. At 64 the bound is 597 bits per signed counter. This excludes the prime generator and working space for evaluating logarithms. The code uses Python integers and does not implement packed storage.

## What the counters measure

Let $p_j(t)=\binom dj t^j(1-t)^{d-j}$ on $[0,1]$, the Bernstein basis of degree $d$. Each lies between zero and one, and $\sum_jp_j=1$. Write

$$
I_0=\int_0^1 p_j=\frac1{d+1},\qquad
I_1=\int_0^1 t p_j(t)\,dt=\frac{j+1}{(d+1)(d+2)}.
$$

With $c=\log2$, $T(v)=\max(0,\min(2v-1,2-v))$ and $S(x)=\sum_r\Lambda(r)T(x/r)$ as in the [LCM count](xi_lcm.md#the-prime-powers-counted-by-a-row), the continuous reading is

$$
Y_{k,j}=\int_0^1 p_j(t) f_m(t)\,dt,\qquad
f_m(t)=\frac{S(X(1+t))/c-X(1+t)}{m}. \tag{3}
$$

We first show $F_{k,j}/(mLD)=Y_{k,j}+O(1/k)$ uniformly. There are two costs.

**1. Keep only ordinary primes.** The total log weight of the omitted powers $p^r\le4X$, $r\ge2$, is at most

$$
\psi(2m)+2k\psi((4X)^{1/3})
\le 2m\left(2+2k(4/m)^{1/3}\right).
$$

There are at most $2k$ exponents from 3 through $2k+2$. Here $\psi(y)=\sum_{r\le y}\Lambda(r)\le2y$ by the [elementary binomial bound](xi_budget.md#a-mean-square-bound-from-integer-division). Since $0\le T\le1$, divide this cost by $cm(d+1)$.

**2. Replace the prime integral by integers.** Write $s=p/X$, $u=(p-q)/q$. For $v\in[0,1]$ the integrated ramp is

$$
Q_j(v)=\int_0^1 p_j(t)(v-t)_+dt
=\binom dj\sum_{i=j}^d(-1)^{i-j}\binom{d-j}{i-j}
               \frac{v^{i+2}}{(i+1)(i+2)}.
$$

It is zero at $v\le0$ and $vI_0-I_1$ at $v\ge1$. Put $w=1+t$. The key three-term identity is

$$
sT(w/s)=(2s-w)_+-3(s-w)_++2(s/2-w)_+ .
$$

Integrate against $p_j$ and use $s=(q/X)(1+u)$. In the three ranges the result is, respectively,

$$
Q_j(u),\qquad (1+2u)I_0-I_1-3Q_j(u),\qquad
2I_1-2u I_0+2Q_j(u). \tag{4}
$$

Thus all three polynomials use the same high powers with multipliers **$1,-3,2$**. The contribution to $mY_{k,j}$ is (4) times $(\log_2 p)/s$. The subtracted main term is $X(I_0+I_1)$. Replacing $L(\log_2 p)u^i/s$ by $v_i$ gives exactly (1).

The initial loss is below 3 since $1/s\le2$. Multiplication by $0\le u<1$ followed by a floor loses at most one more per step, so the loss is below $d+5$ throughout. The sum of absolute coefficients of each polynomial in (4) is at most $4+\tfrac32 3^d<2^{4k+2}$: use $\binom dj2^{d-j}\le3^d$ and the ramp denominator at least 2. With at most $4X$ primes the error in the **normalized** reading is bounded by

$$
\frac{4X(d+5)2^{4k+2}}{mL}=(2k+5)2^{-2k-4}<\frac1{2m}. \tag{5}
$$

### A direct connection to the bit counts

Define $C_n$ by the [centered count](xi_budget.md#what-the-second-product-removes) and $t_n=n^2/X-1$. For $1\le j<d$ we also have

$$
\frac{1}{m^3}\sum_{m\le n\le\sqrt2m}p_j(t_n)
       \left(\operatorname{bitlength}(P_nP'_n)-2n^3\right)
=Y_{k,j}+O\!\left(\frac{\log^2 m}{\sqrt m}\right). \tag{6}
$$

Indeed use $\log_2(P_nP'_n)=2n S(n^2)/c+2n^2 C_n/c$. The bit length costs at most 1 per index. The contribution from the $C_n$ is bounded by Cauchy–Schwarz and [the unnormalized mean square bound](xi_budget.md#a-mean-square-bound-from-integer-division) with endpoint $\sqrt2m$. Substitution $t=y^2/X-1$ in (3) leaves the integral of

$$
g(y)=2y\,p_j(y^2/X-1)(S(y^2)/c-y^2)
$$

divided by $m^3$. Extend by zero off $[m,\sqrt2m]$. Since the endpoint values vanish, summing at integers is the composite trapezoid rule. Its error is at most the total variation of $g'$: on each unit cell the discrepancy from the chord is bounded by the oscillation of the derivative.

Here $\|S\|_\infty=O(m^2)$ on $[X,2X]$. Its slope and the total variation of the slope are $O(1)$, since the three jumps per tent cost $O(\Lambda(r)/r)$ and $X/2\le r\le4X$. Thus $S(y^2)$ has slopes of size and total variation $O(m)$. The two derivatives of $p_j$ in $t$ are $O(d)$ and $O(d^2)$ by differentiating the Bernstein basis. The product rule gives total variation $O(d^2m^2)$ for $g'$, including the two end jumps. After division the cost $O(d^2/m)$ suffices. Equations (5) and (6) show in arithmetic terms what information survives: weighted **signed** counts for the two products together, with vanishing error.

## Why the signs cannot all cancel

The [explicit formula](xi_lcm.md#why-the-quarter-is-enough-on-rh) gives uniformly on $[0,1]$

$$
f_m(t)=-\frac1c\sum_\rho h(\rho)m^{2\rho-1}(1+t)^\rho+O(m^{-5}),
\qquad h(s)=\frac{3-2^s-2^{1-s}}{s(1-s)} .
$$

Include multiplicities. The weights are absolutely summable, and none vanish inside the strip. This gives $Z_k=O((1+m^{2\alpha})/k)$. On RH every column tends to zero. Suppose now that $\alpha>0$.

**Choose any target.** Fix $\rho_*$ with $a_*=\operatorname{Re}\rho_*-1/2>0$ and choose $0<\eta<a_*$. Put aside the terms with $\operatorname{Re}\rho<1/2+\eta$; their sum is uniformly $O(m^{2\eta})$. Among the remaining terms keep the target and list every **distinct** other zero with $|\operatorname{Im}\rho|\le256k$. By the [classical Ingham estimate](xi_gaps.md#isolating-one-zero-on-a-short-interval) the length of this list satisfies

$$
r=O_\eta(k^\theta\log^5 k),\qquad
\theta=\frac{3(1/2-\eta)}{3/2-\eta}<1.
$$

In particular $r=o(k/\log k)$. We use no separation estimate between two unwanted zeros.

**Combine the middle columns.** The operator $\mathcal L=(1+t)\partial_t$ has eigenvalue $\rho$ on $(1+t)^\rho$. Its integration-by-parts adjoint is $\mathcal L^*P=-P-(1+t)P'$. Form the polynomial

$$
P=\prod_{\rho\ {\rm listed}}
     \frac{\mathcal L^*-\rho}{\rho_*-\rho}\,p_k .
$$

The integral against each listed power is zero. The integral against the target is the same as for $p_k$. Here is the cost, including the boundary condition.

* Each application spreads the support in the degree-$d$ Bernstein basis by at most one index in each direction. On coefficient vectors the sum of absolute values grows by a factor at most $4d+3$ for $\mathcal L^*$. Indeed $p'_j=d(p_{d-1,j-1}-p_{d-1,j})$, where the first subscript is degree. Multiplication of $p_{d-1,i}$ by $1+t$ gives coefficients $(d-i)/d,2(i+1)/d$ at $i,i+1$. Missing basis functions are zero.
* Thus only columns $|j-k|\le r$ enter $P$, inside $\mathcal J_k$ eventually. Before every integration by parts the polynomial vanishes at both endpoints. Distinct zeros are isolated, so $|\rho_*-\rho|$ is bounded below by a fixed positive number for this target. Each normalized step costs $O_{\rho_*}(k)$. The coefficient sum of $P$ is therefore $\exp(O_{\rho_*}(r\log k))=m^{o(1)}$.
* For an unlisted high power, integrate by parts a further $s=\lfloor k/2\rfloor$ times, now using $\mathcal L^*$ alone. We still have $r+s<k$ eventually. As $4d+3\le10k$,

$$
\left|\int_0^1 P(t)(1+t)^\rho\,dt\right|
\le 2m^{o(1)}(10k/|\rho|)^s
\le 2m^{o(1)}16^{-s}\quad(|\operatorname{Im}\rho|>256k).
$$

Even allowing $m^{2\operatorname{Re}\rho-1}\le m$, the high tail contributes only $m^{-1+o(1)}$. The bounds apply termwise; no differentiation of an infinite zero sum is needed.

**The target survives.** The density $(2k+1)p_k$ has mean $1/2$ and variance $1/[4(2k+3)]$ by beta integration. Thus

$$
(2k+1)\int_0^1 p_k(t)(1+t)^{\rho_*}\,dt\longrightarrow(3/2)^{\rho_*}\ne0 .
$$

The surviving contribution has magnitude at least a fixed multiple of $m^{2a_*}/k$. The set put aside costs $O(m^{2\eta+o(1)})$; the omitted prime powers and integer approximations cost $O(m^{o(1)}/k)$ in the combination. Hence $m^{o(1)}Z_k\gg_{\rho_*}m^{2a_*}/k$ for all sufficiently large $k$. Taking the supremum over **fixed** targets proves the stated growth limit, including equal real parts and a supremum that is never attained. This proves (2).

## Finite range and controls

The [script](../experiments/xi/bands.py) constructs the integer tables for **$2\le k\le9$**, testing all $2k+1$ columns. At 9 there are 69,774 input primes and 21 counters; the largest normalized column has magnitude about 0.03835. Doubling that whole table makes its middle column fail. Through 4 the program also integrates the two tent slopes separately at rational endpoints for every prime, with interval logarithms, and checks (5).

At 9 we also certified the bit lengths of $P_nP'_n$ for $512\le n\le724$. All five middle columns of the signed sum in (6) differ from the prime table by more than 0.01. After restoring the integrals of the omitted prime powers each difference is below 0.001. The finite correction matters even though it tends to zero.

For **$9\le k\le64$** we can bound every column analytically. Use $L_0,Z(M)$ from the [finite-height argument](xi_budget.md#what-the-unverified-zeros-can-cost), with $M=2^{64}$. Increase $L_0$ by $4/512^5$ for the trivial zeros at the smaller starting point. In (3), $v=\log(1+t)$ runs from 0 to $c$ and $f_m(t)$ has the extra factor $\sqrt{1+t}/c$ compared with the normalized tent there. For the high terms the change of variable in the squared integral costs $(1+t)^2\le4$ and the Gaussian majorant needs $e^{c^2}$ in place of $e^{1/4}$. Since $4e^{c^2-1/4}<5.25$, the same bound $Z(M)/c$ works for their unweighted RMS on $[0,1]$. Use $\int p_j^2\le1/(2k+1)$. Adding the low terms, prime powers and rounding gives

$$
\frac{|F_{k,j}|}{mLD}
\le\frac{\sqrt2 L_0+2(2+2k(4/m)^{1/3})}{c(2k+1)}
+\frac{Z(M)}{c\sqrt{2k+1}}+\frac1{2m}<0.921 .
$$

The right side decreases for $k\ge9$. The program checks it at 9. This calculation uses the published estimates, independently of the small sieve. It does not construct the table at 64.

**Avoiding a false pass.** At $k=256$ the program combines 11 central columns and checks the adjoint integral on a target $0.6+24i$ and five other exponents, including one at exactly the target height, another only $1/128$ away in height, and the conjugate. At $k=1024$ it rotates a model conjugate pair to make its center column exactly zero; the next column has magnitude above $10^{40}$. These are controls on functions inserted in the integral, not claims of zeta zeros. The integrals use the binomial series of $2^\rho(1-(1-t)/2)^\rho$ and beta integration. The ratio of successive term magnitudes is below 0.6 from term 256 on for these $|\rho|<50$, so twice the last term magnitude bounds the tail.

## Reproduce

```sh
mkdir -p build
uv run --no-project experiments/xi/bands.py > build/xi-bands.txt
uv run --no-project experiments/xi/bands.py --bits 768 > build/xi-bands-high.txt
cmp build/xi-bands.txt build/xi-bands-high.txt
cmp build/xi-bands.txt experiments/xi/out-bands.txt
```
