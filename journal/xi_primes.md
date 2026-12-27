# Looking for an off-line zero with a finite sum over prime powers

**27 December 2026 · [The fixed-center test](xi.md) · [Code](../experiments/xi/primes.py) · [Results](../experiments/xi/out-primes.txt)**

The problem with a shortcut is knowing what it discards. In the first experiment a planted exception escaped all 64 tests when we moved the calculation far enough to the right. That made the sum over primes cheap. It also made the test insensitive.

Here is a way to couple the two costs. At round $k$ use prime powers only through $k$ and a table of size $k\lceil\log_2 k\rceil$. The table includes a positive allowance for all the omitted terms. **If there were even one off-line zero, every sufficiently late round would have a negative direction despite that allowance.** Each round is finite. The result gives no last round at which a pass establishes RH.

The argument below is a reformulation. We have no independent proof of the required positivity for all $k$, and make no claim of priority. The switch-grid connection is the question we asked about discarded information.

## The rule

For integer $k\ge3$ set

$$
n=k\lceil\log_2 k\rceil,\qquad R=k^2/2,\qquad
s(u)=\tfrac12+\sqrt{k^2+Ru}.
$$

Use the positive square root at $u=0$. Compute

$$
g_k(u)=\frac{d}{du}\log\!\left(s(s-1)\pi^{-s/2}\Gamma(s/2)\right)
-s'(u)\sum_{p^\ell\le k}(\log p)\,p^{-\ell s(u)}
$$

with primes $p$ and integers $\ell\ge1$. Set

$$
(\widehat H_k)_{ij}=(-1)^{i+j-1}[u^{i+j-1}]g_k(u),\qquad 1\le i,j\le n .
$$

Brackets denote Taylor coefficients, including division by the factorial. Write $b=k/\sqrt{2}$, $y=b-1/2$ and

$$
E_k=\frac{R}{2b}\,k^{-y}
\left(\frac{\log k}{y}+\frac1{y^2}\right),\qquad
M_k=\widehat H_k+2nE_k I .
$$

**Claim.** The number of strictly negative eigenvalues of $M_k$ tends to the number of distinct off-line quartets of ξ, with infinity allowed. In particular, each of these conditions is equivalent to RH:

* $M_k$ is positive definite for every $k\ge3$.
* $M_k$ is positive semidefinite for all sufficiently large $k$.

The matrices at successive $k$ have different centers. The argument does not require monotone counts. Repeated occurrences of the same quartet count once.

## The error cannot manufacture a negative direction

Let $H$ denote the same table made with the full logarithmic derivative of $\xi(s(u))$. On $|u|\le1$ we have $\operatorname{Re}s\ge1+y$ and $|s'|\le R/(2b)$. The [Euler product](https://dlmf.nist.gov/25.2#E11) converges absolutely there. Bound the omitted sum by $\sum_{m>k}(\log m)m^{-1-y}$. Its terms are decreasing, so the integral from $k$ to infinity bounds the sum. Multiplying by $R/(2b)$ gives $E_k$. Cauchy's estimate on the unit circle gives that same bound on **each** omitted coefficient.

Hence for every real vector $c$,

$$
|c^\top(\widehat H_k-H)c|\le E_k\|c\|_1^2
\le nE_k\|c\|_2^2,\qquad
nE_k I\preceq M_k-H\preceq 3nE_k I .
$$

For each upper-half-plane zero $1/2+\delta+iT$, put $t=T-i\delta$. The [product for ξ](xi.md#what-one-number-counts) shows that the transformed nodes and the quadratic form are

$$
w_t=\frac{k^2}{k^2+t^2},\quad z_t=w_t/2,\qquad
c^\top Hc=\sum_t P(z_t)^2,\quad P(z)=\sum_{j=1}^n c_jz^j .
$$

The sum counts multiplicities. An on-line zero contributes a real square. A distinct off-line quartet contributes at most one negative direction. Thus the true count bounds the count in $M_k$ from above, and under RH the extra diagonal makes $M_k$ strictly positive definite.

## Why the allowance cannot hide a quartet forever

The difficult direction is uniformity as $k$ increases. For a fixed zero, $w_t$ tends to 1. Plain powers of $w_t$ separate nearby values poorly. A polynomial of degree $k$ can instead respond to displacements of order $1/k^2$ near 1.

### A polynomial with two useful bounds

Let $U_j$ be the Chebyshev polynomials of the second kind, with $U_0=1$, $U_1(x)=2x$ and $U_{j+1}(x)=2xU_j(x)-U_{j-1}(x)$. Put

$$
G_k(w)=\frac{w}{k}U_{k-1}(2w-1),\qquad
r=\frac{k+it}{k-it}.
$$

Since $2w_t-1=(r+r^{-1})/2$, the recurrence gives

$$
G_k(w_t)=\frac{r^k-r^{-k}}{4it}.
$$

This gives a uniform upper bound for the tail and a positive lower bound at any fixed off-line zero:

$$
\frac{|\delta|}{|t|(1+|t|^2)}
\ \le\ |G_k(w_t)|\ \le\ \frac{e^2}{|t|}.
$$

Indeed, $\max(|r|,|r|^{-1})\le(k+1/2)/(k-1/2)$, whose $k$th power is at most $e^2$. For the lower bound,

$$
\bigl|\log |r|\bigr|=\operatorname{arctanh}\!\left(\frac{2k|\delta|}{k^2+|t|^2}\right)
\ge\frac{2k|\delta|}{k^2+|t|^2}.
$$

The reverse triangle inequality gives $|r^k-r^{-k}|\ge2\sinh(k\bigl|\log |r|\bigr|)\ge2k\bigl|\log |r|\bigr|$. Substitute and use $k\ge1$.

### Isolate an arbitrary finite set of exceptions

Choose any $J$ distinct off-line quartets. Let $\eta>0$ be the smallest lower bound above at their representatives. Take a fixed cutoff $A$ large enough to include all targets and larger than $2e^2/\eta$. Form the finite set $S$ of distinct $t^2$ with $|t|\le A$; write $d=|S|-1$. This set is used only in the proof.

For each target $j$, interpolate a polynomial $q_j$ of degree at most $d$ on $S$. Prescribe $i(\eta/G_k(w_{t_j}))^L$ at its representative, the conjugate value at the partner, and zero everywhere else. The coefficients are real and bounded independently of $k,L$: the nodes are fixed and the prescribed data have modulus at most one.

For an integer $L>2d$ use

$$
P_j(z)=\left(\frac{G_k(2z)}{\eta}\right)^L
q_j\!\left(k^2\left(\frac{1}{2z}-1\right)\right).
$$

This is a real polynomial of degree at most $kL$ with zero constant term: $G_k(2z)^L$ supplies a factor $z^L$ that cancels all negative powers. At $z=z_t$ the argument of $q_j$ becomes $t^2$. Thus $P_j$ takes $i,-i$ at its own pair and vanishes on the rest of $S$. The contribution from $S$ on these $J$ polynomials is diagonal, with entries $-2$ times the respective multiplicities.

Outside $S$ we have

$$
|P_j(z_t)|\le C(1+|t|^{2d})
\left(\frac{e^2}{\eta|t|}\right)^L .
$$

The ratio is below $1/2$. Already at $L=2d+1$ the squared bound is summable since $\sum_t |t|^{-2}<\infty$. Therefore every entry of the remaining $J$ by $J$ form tends uniformly to zero as $L$ increases. Choose **one fixed** $L$ so the full form is at most $-I$ in these coordinates for every $k$. Eventually $kL\le n$.

### Check the size of the coefficients

Small errors in moments can overwhelm a polynomial with large coefficients. The preceding degree bound alone would be insufficient. In the coefficient 1-norm,

* The Chebyshev recurrence, with multiplier $2(4z-1)$ of norm 10, gives $\|G_k(2z)\|_1\le 11^k$.
* The substituted $q_j$ has Laurent coefficient norm at most $C'(1+k^{2d})$ by its fixed degree and bounded coefficients.

Multiplication is submultiplicative in this norm. With $J,L,d,\eta$ fixed, each $P_j$ has coefficient norm at most $\exp(O(k))$. For any unit combination in the $J$ target coordinates the same bound holds. But

$$
\log(3nE_k)=-\frac{k}{\sqrt2}\log k+O(\log k).
$$

The error of the quadratic form on these combinations tends uniformly to zero, even after multiplying by the **square** of the coefficient norm. Thus $M_k$ eventually has at least $J$ negative directions. Arbitrary finite $J$ up to the actual count gives the claim.

The constants depend on the locations one is trying to expose. The proof gives no useful universal deadline. It works just as well with other sizes satisfying $n/k\to\infty$ and $\log n=o(k\log k)$.

## Why the order of limits matters

Fix the matrix size instead and move the center $k$ arbitrarily far right. The full logarithmic derivative divided by $k\log k/8$ tends uniformly on $|u|\le1$ to $(1+u/2)^{-1/2}$. This follows from $s'=k/(4\sqrt{1+u/2})$, the [digamma asymptotic](https://dlmf.nist.gov/5.11#E2) and absolute convergence of the prime sum. Multiplying ξ by any fixed finite collection of the quartet factors in the [first experiment](xi.md#a-shortcut-that-fails-at-every-order) changes the unscaled derivative by only $O(1)$ there.

The alternating Taylor coefficients of the limit are $\binom{2j}{j}/8^j$, the moments of the arcsine distribution on $[0,1/2]$. Its Hankel form here integrates a polynomial square against that distribution times the variable, and is strictly positive at every finite size. Consequently **any fixed size eventually passes even after planting exceptions**. This explains why simply moving the calculation into a region of rapid convergence is insufficient.

## Checks

The [script](../experiments/xi/primes.py) forms the prime sums directly. It uses log gamma and elementary functions and calls no zeta or zero evaluator. For controls it adds the known moment contribution of a quartet with $\delta=1/4$ to the same table. Each addition is tested separately.

| Cutoff $k$ | Matrix size | Prime powers used | Unmodified $M_k$ | First negative pivot, $T=10$ | First negative pivot, $T=20$ |
|---:|---:|---:|---|---:|---:|
| 8 | 24 | 6 | Positive definite | — | — |
| 16 | 64 | 10 | Positive definite | 7 | — |
| 26 | 130 | 14 | Positive definite | 8 | 15 |
| 32 | 160 | 18 | Positive definite | 10 | 13 |

All 30 unmodified matrices for $3\le k\le32$ passed at both 1,024 and 2,048 bits. The two additions first failed at cutoffs 16 and 26 respectively. A dash means a pass through the stated size. These are signs of the matrices **including** the error allowance. Positivity of $M_k$ alone does not establish positivity of the unadjusted $H$ at that round.

**Seven integers that expose the first planted exception.** At $k=16$, take

$$
c=(1,84,-3892,39247,-133985,111710,100000,0,\ldots,0).
$$

The value of $c^\top M_{16}c$ is about $+1.66380$. Add the quartet with $T=10$ and $\delta=1/4$; the same calculation gives $-0.20997$. We obtained the integers by scaling and rounding a direction from elimination on the altered matrix. The [verification script](../experiments/xi/verify.py) checks both signs directly by substitution. It also compares all 4,874 computed coefficients with full ξ evaluations at 1,536 bits, separately from the prime-only calculation. [Output](../experiments/xi/out.txt)

```sh
mkdir -p build
uv run --no-project experiments/xi/primes.py > build/xi-primes.txt
cmp build/xi-primes.txt experiments/xi/out-primes.txt
uv run --no-project experiments/xi/primes.py --bits 2048
```

The follow-up [proves positivity on two spaces of weights](xi_bounds.md) using just the entries and exhibits a shortcut that gives false alarms. A [separate argument and local proof check](xi_proof.md) explain how the existing arithmetic results imply positivity on all weights. A fully independent proof from the entries remains out of reach.
