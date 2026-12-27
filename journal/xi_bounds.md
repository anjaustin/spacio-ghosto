# How much positivity can we prove directly?

**27 December 2026 · [The prime tables](xi_primes.md) · [Interval checks](../experiments/xi/bounds.py) · [Output](../experiments/xi/out-bounds.txt) · [The proof check](xi_proof.md)**

Our test gives each row a weight, multiplies each entry by the weights of its row and column, then adds. To prove RH we need the result to stay nonnegative for **every** choice of weights at all sufficiently late rounds.

Here is where we got using elementary estimates on the entries, without using RH, a list of zeros, or the arithmetic theorems from the Lean proof.

* The first $\lfloor k/23\rfloor$ rows and columns work at **every** round $k$. This holds even before adding the error allowance.
* At every sufficiently large round there is an explicit space of weights of dimension at least $\lfloor 7n/8\rfloor$ on which the table with its allowance is positive. Here $n=k\lceil\log_2 k\rceil$ is the full size. The allowance does most of the work on this space.
* A tempting shortcut fails. If we stop summing prime powers at $\sqrt{k}$ but keep the small allowance calculated for $k$, the resulting table has a negative direction at **every sufficiently large round**.

The first two guarantees hold even for the broken shortcut. They cannot establish the sign on all weights. In particular, the dimension fraction is no measure of how close we are to a proof. One negative direction would suffice to defeat it.

## Express the entries as a real integral

Keep the notation and diagonal allowance $2nE_k$ of the [prime test](xi_primes.md#the-rule). Let $H_{k,A}$ be its Hankel part before the allowance, including only prime powers $r\le A$. Here $1\le A\le k$ and $\Lambda(p^j)=\log p$, with $\Lambda$ zero elsewhere. For any real weights $c$ set

$$
P(z)=\sum_{j=1}^n c_jz^j,\quad z(t)=\frac{k^2}{2(k^2+t^2)},\quad
q(t)=P(z(t)),\quad f(t)=q(t)^2,\quad
\widehat f(u)=\int_{\mathbb R} f(t)e^{iut}\,dt .
$$

Let $g(t)=\operatorname{Re}\psi(1/4+it/2)-\log\pi$, with $\psi=\Gamma'/\Gamma$. Then

$$
4\pi c^\top H_{k,A}c
=4\pi f(i/2)+\int_{\mathbb R} g(t)f(t)\,dt
-2\sum_{2\le r\le A}\frac{\Lambda(r)}{\sqrt r}\widehat f(\log r). \tag{1}
$$

Here is a derivation that works for each finite cutoff. Put $R=k^2/2$, $u=((s-1/2)^2-k^2)/R$, and

$$
D(s)=\frac1s+\frac1{s-1}-\frac{\log\pi}{2}
+\frac{\psi(s/2)}2-\sum_{2\le r\le A}\Lambda(r)r^{-s}.
$$

The Taylor series used for the matrix is $D(s)\,ds/du$. Thus $c^\top H_{k,A}c$ is minus the residue of $D(s)P(-1/u)^2$ at $s=1/2+k$: a term $c_i c_j$ picks out $(-1)^{i+j-1}[u^{i+j-1}]$. Integrate up $\operatorname{Re}s=1/2$ and close to the right, clockwise. The only other pole inside is at 1 with residue $f(i/2)$, possibly zero. The arc vanishes since the square decays as $O(|s|^{-4})$ and $D$ is $O_{A}(\log |s|)$ there by [the digamma asymptotic](https://dlmf.nist.gov/5.11#E2). On the vertical line $-1/u=z(t)$; taking real parts gives (1). The pole term is nonnegative because $z(i/2)$ is real.

## The initial block

Suppose $P$ has degree $h$ with $1\le h\le k/23$. Normalize $\int f=1$. Substitute $t=k\tan\theta$. Then $q(k\tan\theta)/\cos\theta$ is a combination of the $h$ orthogonal functions $\cos((2j-1)\theta)$ on $(-\pi/2,\pi/2)$, each of squared norm $\pi/2$. The squared norm of the combination is $1/k$. Cauchy–Schwarz gives

$$
0\le f(t)\le\frac{2h}{\pi k}\le\frac1{2B},\qquad B=23\pi/4.
$$

The [partial fraction series for the digamma function](https://dlmf.nist.gov/5.7#E6) shows $g$ increases with $|t|$. Its smallest integral against a density bounded by $1/(2B)$ comes from filling $[-B,B]$ uniformly: subtract $g(B)$ and compare on each side of the endpoints. Hence

$$
\int g f\ \ge\ \frac{2}{B}\operatorname{Im}\log\Gamma(1/4+iB/2)-\log\pi
>0.01270 ,
$$

using the continuous log gamma real on the positive axis.

To bound the prime cost shift $t$ up by $ik/2$. The rational function $q(t)((t-ik)/(t+ik))^h$ has no pole in the upper half-plane. Its squared integral in modulus on a horizontal line there is at most its value 1 on the real axis: its real and imaginary parts are the Poisson integrals of their boundary values, so this follows from Jensen's inequality and integration. On the shifted line the reciprocal factor has modulus at most $3^h$. Thus

$$
|\widehat f(\log r)|\le 9^h r^{-k/2}
\le 9r^{-23/2}\quad(r\ge2),
$$

since $9r^{-23/2}<1$. The entire cost in (1) is at most

$$
18\sum_{r\ge2}\frac{\log r}{r^{12}}
\le18\left(\frac{\log2}{2^{12}}+
\frac{\log2/11+1/121}{2^{11}}\right)<0.00368 .
$$

The [interval calculation](../experiments/xi/out-bounds.txt) gives a margin greater than $0.009$ in (1). Restoring the normalization, $4\pi c^\top H_{k,A}c\ge0.009\int q^2$ on this block. The estimate is uniform in $A$, including the limit of the full prime sum since the Taylor center lies in the region of absolute convergence.

## A large space of weights

The real integral samples $P$ only on $[0,1/2]$. The squared coefficient norm $\|c\|_2^2$ equals the mean of $|P|^2$ on the unit circle. We can make the values on the segment tiny compared with the coefficient norm.

Set $d=\lceil n/8\rceil$, $r_0=2-\sqrt3$, and $b(z)=(z-r_0)/(1-r_0z)$. This map sends $[0,1/2]$ to $[-r_0,r_0]$ and the unit circle to itself. With $T_d$ the Chebyshev polynomial of the first kind, restrict to

$$
P(z)=z(1-r_0z)^d T_d\bigl(b(z)/r_0\bigr)S(z),
\qquad \deg S\le n-d-1 .
$$

The denominator cancels, so these form an $(n-d)$-dimensional space. On the segment the Chebyshev factor has modulus at most 1. On the circle it has modulus at least $T_d(1/r_0)$: pair the real roots $\pm a$ and use $|w^2-a^2|\ge |w|^2-a^2$ at $|w|=1/r_0$. With $\rho=1/r_0+\sqrt{1/r_0^2-1}$, this lower bound is at least $\rho^d/2$.

Consequently the coefficient 2-norm of $(1-r_0z)^d S(z)$ is at most $2\rho^{-d}\|c\|_2$. Evaluating by Cauchy–Schwarz at $0\le z\le1/2$ gives $|P(z)|\le (4/\sqrt3)z\rho^{-d}\|c\|_2$. Since $|g(t)|=O(\log(2+|t|))$ and the sum of absolute prime weights is $O(\sqrt{k}\log k)$, the integral and prime terms in (1) together have absolute value

$$
O\bigl(k^{3/2}\log k\,\rho^{-2d}\bigr)\|c\|_2^2 .
$$

Here $\int z(t)^2\,dt=O(k)$ and inserting the logarithm costs $O(\log k)$ by $t=kv$. The exponent comparison is strict:

$$
2d\log\rho\ \ge\ \frac{\log\rho}{4\log2}k\log k,
\qquad \frac{\log\rho}{4\log2}-\frac1{\sqrt2}>0.011 .
$$

The negative contribution is therefore $o(nE_k)\|c\|_2^2$, since $\log(nE_k)=-(k/\sqrt2)\log k+O(\log k)$. This proves positivity on the indicated space after adding $2nE_k I$. It bounds the number of nonpositive eigenvalues by $\lceil n/8\rceil$. The initial block and this space are separate statements; we have no bound on all cross terms that would give full positivity.

## What goes wrong at the shorter cutoff

At $k=16$, use the seven weights below and zeros for all remaining rows:

$$
(-14,1030,-18209,114852,-256636,93970,100000).
$$

With all powers through 16 the sum is $+3.34220$. With powers through 4 and the **same** diagonal it is $-1.28758$. We found the weights by scaling and rounding a direction from elimination on the shortened table. The [script](../experiments/xi/bounds.py) also checks each of the ten prime-power contributions separately by Taylor expansion and by the Fourier transform in (1).

There is a general obstruction. For large $k$ take $m=\lfloor k\log k/30\rfloor$, $L=2m/k$ and, using the [Chebyshev polynomial of the second kind](xi_primes.md#a-polynomial-with-two-useful-bounds), put

$$
G_m(w)=\frac{w}{m}U_{m-1}(2w-1),\qquad
P(z)=\left(\frac{k^2}{2z}-k^2+\frac14\right)G_m(2z)^4.
$$

This polynomial has degree at most $4m\le n$ and zero constant term. On the line,

$$
q(t)=(t^2+1/4)\left(\frac{\sin(2m\arctan(t/k))}{Lt}\right)^4 .
$$

The pole term in (1) is zero by the polynomial formula. For real $v$, $f(v/L)$ converges in $L^1$ to $(\sin v/v)^8/16$ with the removable value at 0. Indeed the sine quotient is bounded by $\min(1,1/|v|)$, so for $L\ge1$ a dominating function is $(v^2+1/4)^2\min(1,|v|^{-8})$. This is still integrable after multiplication by $\log(2+|v|)$. Thus $L\int gf$ tends to $g(0)\int(\sin v/v)^8\,dv/16<0$.

Also $L\widehat f(Lu)$ converges uniformly to the Fourier transform of that limit. The latter is strictly positive for $|u|<8$: $\sin v/v$ is the characteristic function of the uniform distribution on $[-1,1]$, and the sum of eight independent copies has a positive density throughout $(-8,8)$. For $r\le\sqrt{k}$ we have $(\log r)/L\le7.5+o(1)$. Hence every retained prime term in (1) is subtracted with a nonnegative sign for all sufficiently large $k$.

Finally the [coefficient bound](xi_primes.md#check-the-size-of-the-coefficients) gives $\|c\|_2\le 2k^2\,11^{4m}$. Since $8\log(11)/30<1/\sqrt2$, the diagonal costs only $2nE_k\|c\|_2^2=o(1/L)$. The resulting sum is strictly negative. This proves failure at every sufficiently large round, without specifying how soon this particular polynomial works.

The correct error allowance for a cutoff of $\sqrt{k}$ would be much larger. The argument rules out retaining the **old** allowance. It puts no lower bound on the number of primes needed by a different test.

## Reproduce the numerical checks

```sh
mkdir -p build
uv run --no-project experiments/xi/bounds.py > build/xi-bounds.txt
cmp build/xi-bounds.txt experiments/xi/out-bounds.txt
uv run --no-project experiments/xi/bounds.py --bits 1024
```

The printed enclosures agree at 512 and 1,024 bits. These checks cover the numerical inequalities and the finite example. The arguments for growing $k$ are by hand.
