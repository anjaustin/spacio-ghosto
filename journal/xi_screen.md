# How many short sums can be small?

**27 December 2026 · [Cancellation estimate](xi_frequencies.md) · [Interval checks](../experiments/xi/frequencies.py)**

We use a finite sum to decide which frequencies to keep in the Möbius calculation. We need two guarantees. It must catch every relevant zero, and **false alarms have to count against the same allowance**. We give the estimates here. The second proof uses the classical mollifier and fourth-moment method behind Ingham's density exponent. We include the argument for small values, since counting zeros alone does not count all the marked intervals.

## The finite test

For a power of two $T\ge32$, set

$$
Z_T(s)=\sum_{n\le T}n^{-s}.
$$

Fix $1/2<b<1$. For each integer $T\le h<2T$ check the closed rectangle $b\le\operatorname{Re}s\le1$, $h\le\operatorname{Im}s\le h+1$.

* Mark it if it contains a point with $|Z_T(s)|<4T^{-b}$.
* It may instead be cleared if $|Z_T(s)|>3T^{-b}$ throughout.

Either decision is allowed in the overlap. The gap permits a terminating test with interval arithmetic: subdivide and increase precision until one small subrectangle is certified or every subrectangle is cleared. Uniform continuity on the compact rectangle and the strict gap suffice. We claim:

1. A clear rectangle contains no zeta zero.
2. Even marking **every** eligible rectangle, the count is

   $$
   \ll_{b,\epsilon} T^{d(b)+\epsilon},\qquad
   d(b)=\frac{3(1-b)}{2-b},\qquad \epsilon>0. \tag{1}
   $$

These are estimates for all heights. The script uses fixed precision and degree over a finite range and stops with an error if the certification fails.

### Why the first guarantee holds

For $s=\sigma+it$ in the test range, Euler summation gives

$$
\zeta(s)-Z_T(s)=\frac{T^{1-s}}{s-1}-\tfrac12 T^{-s}
 -s\int_T^\infty(\{x\}-1/2)x^{-s-1}\,dx .
$$

Expand the sawtooth with coefficients of magnitude $1/(2\pi n)$ at each of $\pm n$, $n\ge1$. One can first insert Abel factors $r^n$ and let $r\uparrow1$ by bounded convergence against $x^{-\sigma-1}dx$. In each integral the phase has derivative $\pm2\pi n-t/x$. Its magnitude is at least $2\pi n-2$. The amplitude divided by this magnitude is $x^{-\sigma}/(2\pi n x\mp t)$, decreasing to zero. Integration by parts therefore bounds the integral by $2T^{-\sigma-1}/(2\pi n-2)$. Using $|s|\le3T$ and $\sum n^{-2}=\pi^2/6$ gives

$$
|\zeta(s)-Z_T(s)|\le
\left(\tfrac32+\frac{\pi}{2\pi-2}\right)T^{-\sigma}<3T^{-b}.
$$

In particular every marked interval has a witness with $|\zeta(s)|<7T^{-b}$. We need no converse about where a zero lies.

## Counting the witnesses

We use the elementary mean square bound

$$
\int_I\left|\sum_{n\le N} a_n n^{-it}\right|^2 dt
\ll (|I|+N\log(2N))\sum_{n\le N}|a_n|^2. \tag{2}
$$

Expand the square. For $m<n$ use $2/\log(n/m)\le2N/(n-m)$ and $2|a_m a_n|\le |a_m|^2+|a_n|^2$. We also use the [fourth moment proved below](#the-fourth-moment-used-here).

Take one witness per marked interval. Set

$$
L=T^{3/(4-2b)},\qquad K=L^{2/3}\le T,\qquad
M(s)=\sum_{n\le K}\mu(n)n^{-s}.
$$

At each witness $|\zeta(s)M(s)|\ll_b T^{-b}K^{1-b}=o(1)$. But the coefficients $c_n$ of $\zeta M$ are 1 at $n=1$ and zero for $2\le n\le K$. All are bounded by the divisor function $\tau(n)\ll_\delta n^\delta$ for each $\delta>0$ (bound $j+1$ by $p^{j\delta}$ at all sufficiently large primes, with fixed extra constants at the others).

Use the smooth cutoff

$$
W(x)=\frac1{2\pi i}\int_{(2)}x^{-w} e^{w^2}\,\frac{dw}{w}.
$$

Moving the line to $\pm A$ gives $W(x)\ll_A x^{-A}$ at infinity and $W(x)=1+O_A(x^A)$ at zero for every $A>0$. In the integral for $\sum c_n n^{-s}W(n/L)$ shift the line to $\operatorname{Re}w=1/2-\sigma$. The residue at zero is $\zeta(s)M(s)$; the one at $1-s$ is exponentially small since $t\ge T$. The new line has absolute value at most

$$
C_b L^{1/2-b}\int_{\mathbb R} e^{-(u-t)^2}
    |\zeta(1/2+iu)M(1/2+iu)|\,du .
$$

The first term of the original sum tends to 1. For fixed small $\delta>0$ the tail above $LT^\delta$ is $O(T^{-10})$ by taking $A$ large. Thus for all sufficiently large $T$ each witness meets at least one of two conditions:

* **A large polynomial.** On some dyadic piece $N<n\le2N$ of $(K,LT^\delta]$ (cut the end pieces as needed),

  $$
  \left|\sum c_n W(n/L)n^{-s}\right|\gg_b1/\log T .
  $$

* **A large integral.** The displayed absolute bound for the new line is $\gg1$.

**Polynomials.** For a fixed piece, apply the area mean inequality for the squared modulus of the polynomial on discs of radius $1/\log T$ around the witnesses. The overlap is bounded by an absolute constant since there is only one witness per unit interval. Integrate (2) for real parts between $b-1/\log T$ and $1+1/\log T$. The number of witnesses for this piece is at most

$$
\ll_{b,\delta} T^{O(\delta)}(T N^{1-2b}+N^{2-2b})
\ll_{b,\delta} T^{O(\delta)}(T K^{1-2b}+L^{2-2b}).
$$

Here the small exponent absorbs the divisor bound, the logarithms and the end pieces. There are only $O(\log T)$ pieces.

**Integrals.** If $R$ witnesses meet the second condition put $\Omega(u)=\sum_t e^{-(u-t)^2}$ over these witnesses. Then $\sup\Omega\ll1$ and $\int\Omega\ll R$. Outside $[T/2,3T]$ the tails are negligible by polynomial growth. On that interval use Hölder with exponents $4,2,4$ on $\zeta,M,\Omega$. The fourth moment, (2) and $\int\Omega^4\ll R$ give

$$
R\ll_{b,\delta} L^{1/2-b} T^{1/4+\delta} T^{1/2+\delta} R^{1/4},
\qquad R\ll_{b,\delta} T^{1+O(\delta)}L^{(2-4b)/3}.
$$

All three expressions $T K^{1-2b}$, $L^{2-2b}$ and $T L^{(2-4b)/3}$ equal $T^{d(b)}$. Taking $\delta$ small proves (1) without any assumption on zero locations, spacing or multiplicities.

## The fourth moment used here

For fixed $1/2\le\sigma<1$ and every $\epsilon>0$ we use

$$
\int_{T/2}^{3T}|\zeta(\sigma+it)|^4\,dt\ll_{\sigma,\epsilon}T^{1+\epsilon}. \tag{3}
$$

Here are details to specify the classical input. In addition to (2), use the zeta functional equation $\zeta(z)=\chi(z)\zeta(1-z)$, with $\chi(z)=2^z\pi^{z-1}\sin(\pi z/2)\Gamma(1-z)$. On fixed vertical lines to the left of 1, Stirling gives $|\chi(a+iv)|\ll_a(1+|v|)^{1/2-a}$. Polynomial growth on the fixed strips used in the shifts follows by Euler summation and reflection. All shifts have Gaussian decay at the horizontal ends.

Let $0<\delta<1/10$, $D=T^{1+\delta}$ and $s=\sigma+it$. Apply the same cutoff to the square:

$$
\sum_n \tau(n)n^{-s} W(n/T)
=\frac1{2\pi i}\int_{(2)}\zeta(s+w)^2 T^w e^{w^2}\frac{dw}{w}.
$$

The left sum beyond $D$ is $O(T^{-10})$ and the rest has integrated square $O_\delta(T^{1+O(\delta)})$ by (2) and $\tau(n)\ll_\delta n^\delta$. Shift the right side to $-B$ for a sufficiently large fixed $B=B(\delta)$. This crosses $\zeta(s)^2$ as residue at zero and an exponentially small contribution at the double pole $1-s$.

On the new line replace the square by

$$
\chi(s+w)^2\sum_n\tau(n)n^{s+w-1}.
$$

Truncating at $D$ costs $\ll_{B,\delta} T^{1-2\sigma+B}D^{\sigma-B+\delta}$, which is $O(T^{-10})$ by choice of $B$. Shift this **finite** expression to $\operatorname{Re}w=-\delta$. No pole is crossed. For $|\operatorname{Im}w|\le T/4$ the factor $\chi(s+w)^2 T^w$ has modulus $\ll T^{1-2\sigma+\delta}$; the rest of the Gaussian integral at larger imaginary parts is negligible. Cauchy–Schwarz against the integrable Gaussian weight, then (2) for each shift of $t$, bounds the integrated square by

$$
\ll_{\sigma,\delta} T^{2-4\sigma+2\delta}
  (T+D\log(2D))D^{2\sigma-1+O(\delta)}
\ll_{\sigma,\delta} T^{2-2\sigma+O(\delta)}.
$$

This proves (3) on taking $\delta$ small. No fourth-moment asymptotic or density theorem is required.
