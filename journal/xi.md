# How many checks would catch a misplaced zero?

**27 December 2026 · [Experiment](../experiments/xi/check.py) · [Second calculation](../experiments/xi/verify.py) · [Recorded output](../experiments/xi/out.txt) · [A test using finite prime sums](xi_primes.md) · [Reproduce](#reproduce)**

The [alignment circuit](native_redteam.md) lets us discard most of its history and still answer an exact question. Can we discard the individual locations of the zeros of the Riemann zeta function and still detect a single exception to the Riemann hypothesis (RH)?

**Yes, if the summary can grow.** There is a classical test that uses derivatives at one point. Each round adds one row and one column to a table. Pick a weight for each row, multiply each entry by its row and column weights, and add. If any choice makes the sum negative, there is an exception. We show how the table eventually accounts for every distinct group of misplaced zeros.

**A fixed number of passes can be misleading.** The first 64 tables for Riemann's completed function ξ passed. We then made other functions by planting zeros where RH would forbid them. At height 10 one such change failed at round 4. We bounded an entire range where even 13 changes together will pass all 64 rounds. And we can preserve any prescribed finite list of derivatives of ξ exactly while introducing an off-line zero into a different function.

**How fast does the summary have to grow?** We worked out [one sufficient rule](xi_primes.md). At round $k$ it uses only prime powers through $k$, elementary functions and log gamma, with a rigorous allowance for everything omitted. A polynomial argument explains why every exception would eventually register even with this allowance.

These controls test the information in the summary. None is a counterexample to RH. Our work gives no independent proof of RH and uses no switch-grid dynamics.

## What one number counts

Each nontrivial zero off the critical line has three partners by symmetry. Write one group as

$$
s=\tfrac12\pm\delta\pm iT,\qquad 0<\delta<\tfrac12,\quad T>0.
$$

Call this a **quartet**. The average real part is exactly $1/2$, even if the displacement is large. So a mean discards the very information we want.

Use the [completed function and reflection formula](https://dlmf.nist.gov/25.4#E3):

$$
\xi(s)=\tfrac12s(s-1)\pi^{-s/2}\Gamma(s/2)\zeta(s),\qquad
F(x)=\xi(\tfrac12+\sqrt{x}).
$$

Reflection makes the square-root choice immaterial. Each zero $\rho=1/2+\delta+iT$ with $T>0$ gives a number $z_\rho=(T-i\delta)^{-2}$. Count multiplicities. On the line this is a positive real number. Each off-line quartet gives a conjugate pair $z,\bar z$. There are no real zeros of ξ: on $0<s<1$ use the [alternating series](https://dlmf.nist.gov/25.2#E3), and outside use reflection and the Euler product with the endpoint limits.

Since ξ is [entire of order one](https://encyclopediaofmath.org/wiki/Riemann_xi-function), $F$ has order $1/2$. Hadamard factorization gives a genus-zero product, with $\sum_\rho |z_\rho|<\infty$. All sums and products below use just the upper half-plane:

$$
F(x)=F(0)\prod_\rho (1+z_\rho x),\qquad
\frac{F'(x)}{F(x)}=\sum_{k\ge1}(-1)^{k-1}m_k x^{k-1},\qquad
m_k=\sum_\rho z_\rho^k .
$$

The series holds near zero. We can therefore calculate $m_k$ from Taylor coefficients without locating zeros, truncating their list or assuming RH.

Build the real symmetric **Hankel matrix** $H_n=(m_{i+j})_{1\le i,j\le n}$. For example,

$$
H_2=\begin{pmatrix}m_2&m_3\\m_3&m_4\end{pmatrix}.
$$

Let $b_n$ be its number of strictly negative eigenvalues, the largest dimension of a subspace on which every nonzero vector gives a negative sum. Each table sits in the top left of the next one, so $b_n$ never decreases. In fact

$$
\boxed{\displaystyle \lim_{n\to\infty} b_n =
  \text{number of distinct off-line quartets, possibly infinite}.}
$$

The count ignores repetitions of the same quartet. The index $n$ is a polynomial degree. It gives no cutoff in height.

### Why a single exception eventually registers

For a real coefficient vector $c$ put $p(z)=\sum_{j=1}^n c_j z^j$. Then

$$
c^\top H_nc=\sum_\rho p(z_\rho)^2 .
$$

The square here is an ordinary square. Absolute squares would hide every exception. Real nodes contribute nonnegatively. A conjugate pair of multiplicity $d$ contributes

$$
2d\left((\operatorname{Re}p(z))^2-(\operatorname{Im}p(z))^2\right).
$$

Each distinct pair supplies at most one negative direction. For a finite number of pairs, setting each imaginary part to zero imposes at most that many real linear constraints and leaves a nonnegative form. This gives the upper bound.

For the reverse bound choose any $k$ distinct pairs. Let $r$ be the smallest modulus among them. Only finitely many distinct nodes have modulus at least $r$; call that set $S$. For each chosen pair $j$ and integer $L\ge1$ interpolate a polynomial $q_{j,L}$ of degree below $|S|$ on this set:

* At its chosen representative $z_j$ prescribe $i(r/z_j)^L$; at the conjugate prescribe the conjugate value.
* At all other nodes in $S$ prescribe zero.

The coefficients are real by uniqueness. They are uniformly bounded in $L$ because the interpolation nodes are fixed and the data have modulus at most one. Set $p_{j,L}(z)=(z/r)^L q_{j,L}(z)$. It has zero constant term and takes the values $i,-i$ on the target pair. The contribution of $S$ to the form on these $k$ polynomials is the diagonal matrix with entries $-2d_j$.

Every entry contributed by the remaining nodes tends to zero: each product is bounded by $C(|z|/r)^{2L}$, dominated for $L\ge1$ by the summable $C|z|^2/r^2$. Thus the restriction becomes negative definite at a finite degree. This works for any finite selection, including pairs of equal modulus.

If all zeros are on the line, a nonzero polynomial cannot vanish at infinitely many distinct real nodes. Then every $H_n$ is **positive definite**. Conversely, the argument above forces a negative direction at some finite order whenever there is an exception. By Sylvester's criterion, RH is equivalent to $\det H_n>0$ for every $n$. A singular finite table needs care: counting negative determinants alone does not give $b_n$.

This belongs to the real-zero criteria of [Grommer (1914)](https://doi.org/10.1515/crll.1914.144.114). See [Bickel, Pascoe and Sargent, §§1–2](https://arxiv.org/html/2108.04807v1) for the reciprocal-square change of variables and Hankel tests, and [Deng, Yang and Lü, §3](https://arxiv.org/html/2608.11520v1) for a finite contour version of the counting argument. Here the interpolation step controls the infinite tail at a fixed center. We make no priority claim for the criterion.

## A shortcut that fails at every order

Use the polynomial

$$
P(x)=(1+x)^2 Q_{2,1/4}(x),\qquad
Q_{T,\delta}(x)=1+\frac{2(T^2-\delta^2)x+x^2}{(T^2+\delta^2)^2}.
$$

$Q$ adds the quartet above in the $s$ plane. All the individual $m_k$ of $P$ are positive, since the two nodes at 1 outweigh the pair of modulus $16/65$. The first three determinants have signs $+,+,-$. The [exact rational controls](../experiments/xi/out.txt) also check repeated roots, two distinct quartets and the rank loss at finite support.

Now take the alternating derivatives of $P'/P$ without dividing by Taylor factorials. This replaces the matrix entries by $(i+j-1)!\,m_{i+j}$. **Every order passes** for this same bad polynomial. Indeed the new entries are

$$
\int_0^\infty t^{i+j-1}
  \left(2e^{-t}+2e^{-63t/16}\cos t\right)\,dt .
$$

The parenthesis is strictly positive for $t>0$. Each quadratic form integrates a real polynomial square against that weight times $t$. The code checks the first eight orders exactly; the integral proves it for all orders. A proof of positivity for the raw derivatives would miss the target.

## What the first 64 tests can see

We expanded ξ at $1/2$ through degree 256 and formed $H_{64}$ from $m_2,\ldots,m_{128}$. All 64 pivots of an $LDL^\top$ factorization had strictly positive lower bounds. The last pivot was about $3.69\times10^{-533}$, the determinant about $1.84\times10^{-16222}$. Working with intervals matters: a run at 256 **bits** could not decide pivot 10 and stopped.

We then multiplied $F$ by $Q_{T,\delta}$, leaving the original factors in place. Each row below describes a different function. The entry is the first size with a negative determinant.

| Displacement $\delta$ | Height $T$ | First failure |
|---:|---:|---:|
| 0 (on-line control) | 40 | None through 64 |
| 1/4 | 10 | 4 |
| 1/4 | 20 | 8 |
| 1/4 | 40 | 18 |
| 1/4 | 60 | 33 |
| 1/4 | 80 | 46 |
| 1/4 | 100 | 62 |
| 1/4 | 160 | None through 64 |
| 499/1000 | 108 | None through 64 |
| 499/1000 | 110 | 64 |
| 499/1000 | 112 | None through 64 |

The last three rows rule out treating a successful detection at one height as coverage of everything below it.

### Updating the answer with three sums

Fix $H=H_n$ positive definite. Write $(z,z^2,\ldots,z^n)^\top=a+ib$ for $z=(T-i\delta)^{-2}$. One quartet changes $H$ to $H+2aa^\top-2bb^\top$. For $K=H^{-1}$ set $A=a^\top Ka$, $B=b^\top Kb$, $C=a^\top Kb$. The matrix determinant lemma gives

$$
\frac{\det(H+2aa^\top-2bb^\top)}{\det H}
   =(1+2A)(1-2B)+4C^2.
$$

After one factorization, a triangular solve with $a+ib$ accumulates these three sums for **every** prefix. This costs $O(n^2)$ arithmetic per added quartet instead of refactoring a dense matrix in $O(n^3)$. The stored factors still take quadratic space. For each of the 11 cases we separately expanded the modified function, refactored its matrix and checked all 64 ratios for agreement in sign and overlapping enclosures.

### A bound for a continuous range of placements

With $H=H_{64}$ for the actual ξ, the following hold for arbitrary added quartets with $0<\delta<1/2$, counting repetitions:

| Heights of all additions | Bound on $2B$ per quartet | How many can be added while all 64 signs stay positive |
|---|---:|---:|
| $T\ge112$ | $<0.48$ | 2 |
| $T\ge128$ | $<0.074$ | 13 |

These are sufficient bounds. They apply to **multiplication by the specified factors**. They give no zero-free region for ζ.

To see why the bounds suffice, Cauchy–Schwarz gives $(b^\top c)^2\le B\,c^\top Hc$. Discard all positive updates. The new quadratic form remains at least $(1-\sum 2B)c^\top Hc$. Even $13\times0.074<1$.

To cover all placements at once, put $w=1/(T-i\delta)$. For $T\ge h$ it lies in the rectangle

$$
0\le\operatorname{Re}w\le1/h,\qquad
0\le\operatorname{Im}w\le1/(2h^2).
$$

The components $b_j=\operatorname{Im}(w^{2j})$ are harmonic. Since $K$ is positive definite, $2b^\top Kb$ is a sum of squares of real harmonic functions and is subharmonic. Its maximum occurs on the boundary. It vanishes on both axes.

On the top edge take $w=t/h+i/(2h^2)$; on the right take $w=1/h+it/(2h^2)$, $0\le t\le1$. Each $b_j$ has only odd powers of $t$. Thus $2B$ is a polynomial of degree at most 127 in $u=t^2$. Divide $[0,1]$ into four equal intervals. On each, rescale the variable to $v\in[0,1]$ and write the polynomial as $\sum_k d_k v^k$. Its degree-127 Bernstein coefficients are

$$
\beta_i=\sum_{k=0}^i d_k\binom{i}{k}/\binom{127}{k}.
$$

The Bernstein basis is nonnegative and sums to one. An upper bound on all 512 coefficients per edge therefore covers every point. The largest calculated coefficients for the two rectangles were below 0.473 and 0.073 respectively. The [second calculation](../experiments/xi/verify.py) derives the coefficients of $b_j$ by the binomial theorem, solves linear systems in place of taking an inverse, and subdivides the Bernstein polynomial by de Casteljau's algorithm. Both calculations use Arb.

## Matching the actual numbers exactly

The previous test preserved signs. Can a different function even give **the same input numbers**? Yes. Fix a height to leave untouched and any finite number $m$ of Taylor coefficients beyond the constant at $x=0$. We can preserve them, the endpoint values $\xi(0)=\xi(1)=1/2$, reflection symmetry, the order of growth and every zero below the specified height, while planting a quartet higher up. Only finitely many zeros change.

1. By Hardy's theorem there are infinitely many distinct on-line zeros (Titchmarsh, *The Theory of the Riemann Zeta-Function*, §10.2). Choose $m+2$ distinct positive heights above the protected region and put their factors $1+x/T_j^2$ in a polynomial $A$. Take two further on-line heights $U,V$ tending to infinity. Write $R=(1+x/U^2)(1+x/V^2)$.
2. Fix $0<\delta<1/2$. Put $T=\sqrt{UV-\delta^2}$ and $S=Q_{T,\delta}$. The leading coefficients of $R$ and $S$ agree. Both polynomials tend coefficientwise to 1.
3. Make $D$ of degree $m+2$. Copy the coefficients of $AR/S$ through degree $m$, copy the leading coefficient of $A$, then uniquely set the coefficient at $m+1$ so $D(1/4)S(1/4)=A(1/4)R(1/4)$.
4. As $U,V$ increase, $D$ tends coefficientwise to $A$. All roots of $A$ are simple and negative. Disjoint small intervals around them retain opposite signs at their endpoints, so all roots of $D$ stay negative and outside the protected region for sufficiently large $U,V$.
5. Set $\widetilde F=F\,DS/(AR)$. The denominator cancels known factors of $F$, even if a chosen zero has higher multiplicity. The result is entire. The ratio tends to 1 at infinity and is $1+O(x^{m+1})$ at zero. The added quartet comes from $S$.

Taking $m=2n$ preserves the entire $H_n$. The construction also works for any finite set of derivative samples. Combine the required orders in a real polynomial $M$ with those sample points as roots, including conjugates, zero and $1/4$; use multiplicity one greater than the highest derivative requested at each point. Take $\deg M$ anchors away from the sample points and choose $D$ with the same leading coefficient as $A$ and $DS\equiv AR\pmod M$. Multiplication by $S$ modulo $M$ tends to the identity, so this linear system is invertible for large $U,V$ and $D\to A$ as before. Samples in $s$ can be matched by matching at the corresponding $x=(s-1/2)^2$.

**A worked example.** We used the on-line zeros numbered 3, 5, …, 21 as anchors and numbers 22 and 23 for $U,V$, with $\delta=1/4$. [FLINT isolates those zeros](https://flintlib.org/doc/acb_dirichlet/zeta-zeros.html). Ten sign changes bracket the ten replacement roots at heights above 22. The new quartet has $T\approx83.81759657$. This function matches ξ through $(s-1/2)^{16}$, differs at degree 18 and first fails at **matrix size 41**. The equalities follow from the polynomial construction; interval overlap alone would not prove equality.

The altered function loses the arithmetic of ζ. After removing the common completion factors the ratio to ζ is a nonconstant rational function tending to 1. Its difference from 1 decays as a power on the positive real axis. An ordinary absolutely convergent Dirichlet series with first coefficient 1 differs from 1 by $O(2^{-s})$ there. This is one precise way to distinguish the imitation.

## What the primes contribute

Move the expansion point to the right, where the [Euler product](https://dlmf.nist.gov/25.2#E11) converges absolutely. Set $x=a^2+Ru$, $R=a^2/2$, $s=1/2+\sqrt{x}$. Each node becomes $Rz/(1+a^2z)$, a real Möbius transformation preserving nonreality. At each **fixed** $a>1/2$ the same infinite test works.

We tried $a=1024$. The logarithmic derivative in $u$ equals

$$
\frac{d}{du}\log\!\left(s(s-1)\pi^{-s/2}\Gamma(s/2)\right)
-s'(u)\sum_{p,\ell\ge1}(\log p)\,p^{-\ell s(u)}
$$

where $p$ runs over primes and $\ell$ over positive integers. On $|u|\le1$ let $b=\sqrt{a^2-R}$ and $y=b-1/2$. Then $\operatorname{Re}s\ge1+y$ and $|s'|\le R/(2b)$. Retain only the terms for 2 and 3. Bounding all higher prime powers by the sum over integers and integrating the decreasing function $(\log t)t^{-1-y}$ from 3 to infinity gives

$$
\frac{R}{2b}3^{-y}\left(\frac{\log 3}{y}+\frac1{y^2}\right)<4\times10^{-346}.
$$

By Cauchy's estimate this bounds the error of **every** Taylor coefficient. Even with this uncertainty the first 64 matrices at the new center are positive definite. So are all 64 after inserting the quartet at height 10 that failed at size 4 at the old center. Moving the center made the prime calculation cheap and reduced sensitivity to this change.

The follow-up [grows the matrix and moves the center together](xi_primes.md). It proves that the resulting test retains every exception in the limit, gives a finite bound on the prime powers needed at each round, and explains why moving the center alone is insufficient.

## Reproduce

From the repository root, with [uv](https://docs.astral.sh/uv/). Both scripts pin `python-flint==0.9.0`. These are optional experiments, separate from the native build and `make evidence`.

```sh
mkdir -p build
uv run --no-project experiments/xi/check.py > build/xi-run.txt
uv run --no-project experiments/xi/verify.py >> build/xi-run.txt
cmp build/xi-run.txt experiments/xi/out.txt
uv run --no-project experiments/xi/check.py --bits 4096
```

The [transcript](../experiments/xi/out.txt) records the 3,072-bit run followed by the 3,328-bit check and the [prime-sum checks](xi_primes.md#checks) at 1,536 bits. At 4,096 bits all reported signs and printed enclosures agreed with the first run. The second script sums logarithms of individual factors at the center and computes all 64 leading determinants directly. The first uses exact rational arithmetic for the polynomial controls and [Arb ball arithmetic](https://python-flint.readthedocs.io/en/latest/arb.html) for ξ. Both rely on the same numerical library. The interval checks and hand arguments here have no Lean formalization.

**Follow-up, 27 December 2026.** We subsequently [checked the shorter formal proof locally](xi_proof.md), [tried to prove positivity directly](xi_bounds.md) and reduced the question to [three signs](xi_signs.md) or [one integer per round](xi_integers.md). The experiments above use no RH assumption.
