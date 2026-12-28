# How much do the exact prime weights matter?

**27 December 2026 · [Frequency bounds](xi_frequencies.md) · [Positive averaging](xi_lmm_mass.md) · [Code](../experiments/xi/perturb.py) · [Output](../experiments/xi/out-perturb.txt)**

Suppose we keep every sign in the Möbius function, keep its zeros at the nonsquarefree integers, and slightly change the sizes of the nonzero terms. Even if the mean squared change is below $5\cdot10^{-11}$ at **every** cutoff, the signed variation can be forced above the square-root allowance. The change can start beyond any prescribed integer. This is a control with different arithmetic; it makes no assertion that ordinary zeta has an off-line zero.

We use two versions of the control. They have identical weights on primes and different rules for repeated prime factors.

| Version | What is preserved | What changes |
|---|---|---|
| First | Positive weights on every prime power, with arbitrarily small relative errors decaying as a power of that prime power | The inverse may be nonzero on squares |
| Second | Every Möbius sign and zero, multiplicativity, and arbitrarily small mean absolute and mean squared errors | The repeated prime weights need not have uniformly small relative errors |

Both keep a positive averaging kernel with a signed average below square-root size and a nonnegative charge at **every** cell of the factorial calculation. Neither gives the original integer divisibility. The distinction is important: the argument tests upper bounds based on those inequalities and on approximate weights.

## A range in which changes are harmless

For nonnegative prime-power weights $\Lambda_*$ put

$$
W(s)=\exp\left(\sum_{n\ge2}\frac{\Lambda_*(n)}{\log n}\,n^{-s}\right)
=\sum_n w(n)n^{-s},\qquad
\frac1{W(s)}=\sum_n m(n)n^{-s}.
$$

Use the series first in a half-plane of absolute convergence. The original choices are $W=\zeta$, $w(n)=1$, $m(n)=\mu(n)$. Write $g_m(v)=\sum_n m(n)T(v/n)$ with $T(v)=\max(0,\min(2v-1,2-v))$. Use [the same weighted variation](xi_frequencies.md#the-upper-bounds) $V_X$ for real $X\ge1/2$ and set it to zero below $1/2$.

If for every $\epsilon>0$ we have

$$
\sum_{n\ge2}\frac{|\Lambda_*(n)-\Lambda(n)|}{(\log n)n^{1/2+\epsilon}}<\infty, \tag{1}
$$

then $V_X(g_m)\ll_\epsilon X^{1/2+\epsilon}$ for every $\epsilon>0$ holds exactly when the corresponding bound holds for $g_\mu$. Indeed both $\zeta/W$ and $W/\zeta$ have absolutely summable Dirichlet coefficients with this weight. Expand the exponential: the absolute sum is bounded by the exponential of (1). If $a(n)$ are the coefficients of $\zeta/W$, then

$$
g_m(v)=\sum_n a(n)g_\mu(v/n),\qquad
V_X(g_m)\le\sum_{n\le2X}|a(n)|V_{X/n}(g_\mu).
$$

The logarithmic weight scales **exactly** under $v=nu$. Use the reciprocal to go back. Thus errors $O(n^{-1/2}\Lambda(n))$ are harmless for this bound. So is deleting all higher powers of primes from the logarithm of the Euler product, since $\sum_p\sum_{k\ge2}p^{-k(1/2+\epsilon)}<\infty$. This comparison gives no bound for the ordinary primes themselves.

## Changing the tail

Choose $1/3\le d<1/2$, $\beta=1-d$, and a set $\Gamma$ of distinct positive odd multiples of $\pi/\log2$. Use multiplicity $q=1$ or $2$ at each, with $1\le q|\Gamma|\le2$. The heights can be arbitrarily large. Choose a cutoff $P$ as large as desired, with $4P^{-d}\le1/2$. For $n=p^k$ put

$$
\frac{\Lambda_*(n)}{\Lambda(n)}
=
\begin{cases}
1 & p\le P,\\
1-2q n^{-d}\displaystyle\sum_{\gamma\in\Gamma}\cos(\gamma\log n)&p>P .
\end{cases} \tag{2}
$$

All other weights are zero. Every ratio is positive. The relative error is at most $4n^{-d}$ and at most $4P^{-d}$. Taking $d$ arbitrarily close to $1/2$ covers every proposed power of decay strictly weaker than $1/2$. We will show that these weights **force** large variation, independently of where the zeros of ordinary zeta lie.

Let $Z_P(z)=\zeta(z)\prod_{p\le P}(1-p^{-z})$. The Euler product gives

$$
W(s)=\frac{\zeta(s)}{G(s)},\qquad
G(s)=\prod_{\gamma\in\Gamma}
  \big[Z_P(s+d-i\gamma) Z_P(s+d+i\gamma)\big]^q .
$$

At each $\rho=\beta+i\gamma$ the factor $G$ has a pole of order $q$. The other shifted values are nonzero on the line of real part 1. For completeness, for $\sigma>1$ the Euler product gives $\zeta(\sigma)^3|\zeta(\sigma+it)|^4|\zeta(\sigma+2it)|\ge1$ from $3+4\cos x+\cos(2x)\ge0$. A zero at $1+it$, $t\ne0$, would send this product to zero. The deleted factors are nonzero there as well. If ordinary zeta already has a zero of order $r$ at $\rho$, it **adds** to the order of vanishing of $W$; use $r=0$ at a nonzero point.

For the prime tent $S_*(X)=\sum_n\Lambda_*(n)T(X/n)$ itself the change from the ordinary sum $S(X)$ has a simple leading term:

$$
S_*(X)-S(X)=-2q\sum_{\gamma\in\Gamma}
  \operatorname{Re}\{X^{\beta+i\gamma}H(\beta+i\gamma)\}+o(X^\beta),
\quad H(s)=\frac{3-2^s-2^{1-s}}{s(1-s)} .
$$

Here we **use the prime number theorem**: apply it on $[X/2,2X]$ with the continuous weights $(n/X)^{-d+i\gamma}T(X/n)$ and substitute $v=X/n$ in the integral. Each fixed deleted prime has only boundedly many powers in the band. This asymptotic for the difference is separate from the following lower bounds, which do not require a prime number theorem error estimate.

## The signed average can even tend to zero

Write $a=2^\beta$, $e_l=(-1)^{l-1}$. For either the ordinary or altered inverse $f=g_m$, apply the same operator

$$
D_f(v)=\sum_{j=0}^q\binom qj a^j\sum_l e_l f(v/(2^j l)).
$$

The associated positive weight is

$$
P_q(y)=\sum_{j=0}^q\binom qj a^j P_0(y/2^j),\qquad
P_0(y)=\sum_l e_l\phi(l/y),\quad \phi(t)=t(1-t)_+.
$$

By the [two explicit quadratic pieces](xi_lmm_mass.md#a-positive-average-with-a-short-tail), $0\le P_q(y)\ll1/y$ and $P_q(y)\ge3/16$ on $4/3\le y\le2$. The signed average $\int_0^Z f(u)P_q(Z/u)\,du/u$ still equals $\int_0^Z D_f(v)\phi(v/Z)\,dv/v$. For the ordinary inverse $D_f$ has compact support. The new finite combination of dilations is important: we do not claim that the unmodified alternating sum with coefficients $e_l$ alone is small after the perturbation. For (2) we get

$$
D_f(v)=O(v^{-1/24})\qquad(v\to\infty). \tag{3}
$$

Indeed the Mellin transform with measure $v^{-s}dv/v$ is initially, for $\operatorname{Re}s>1$,

$$
J(s)=(1+a2^{-s})^q(1-2^{1-s}) H(s)G(s).
$$

All the poles of $G$ cancel because $1+a2^{-\rho}=0$ with a simple zero at each chosen height and its negative. The two apparent singularities of $H$ are removable. At $\rho$ the value of $J$ is **nonzero**: the derivative of $1+a2^{-s}$ is $\log2$ there, the residue of $Z_P$ at 1 is $\prod_{p\le P}(1-1/p)$, and the other factors are nonzero. The tent numerator could vanish only if $2^s$ were 1 or 2.

To justify (3), move Mellin inversion from 2 to $-1/24$. On the new line each shifted zeta has real part $\sigma=d-1/24\ge7/24$ and $<1/2$. On $T\le |t|\le2T$ for large $T$, reflection and Stirling cost at most $O(T^{5/24})$ per factor. The [fourth moment](xi_screen.md#the-fourth-moment-used-here) at $1-\sigma$ and Hölder cost $O_\epsilon(T^{1+\epsilon})$ for the integral of the product of at most four reflected factors. The finite Euler factors are bounded. Including $H$, the absolute integral on the band is

$$
\ll_\epsilon T^{-2+4(5/24)+1+\epsilon}=T^{-1/6+\epsilon}.
$$

This is summable on dyadic bands. For the shift one may insert $e^{\delta s^2}$ first, with $\delta>0$, so polynomial growth suffices on the horizontal sides. Let $\delta\downarrow0$ by absolute convergence on both lines. The original inversion is valid since the tent is continuous and the series converge absolutely there. This proves (3) and hence the signed average is $O(Z^{-1/24})$ for $Z\ge1$.

## What the absolute sums must pay

For each target $\rho$, with $r$ as above, and for **both** signs, we obtain

$$
\int_0^X (g_m)_\pm(v)\,dv
\gg X^{1+\beta}(\log X)^{q+r-1}. \tag{4}
$$

Here and below constants may depend on the fixed alteration. To see exactly why [the mass proof](xi_lmm_mass.md#first-detect-size-without-a-sign) applies, the alternating multiplier is now

$$
(1+a2^{-s})^q(1-2^{1-s})\zeta(s),
$$

of order $q+r$ at $\rho$. In that proof take the log power $q+r-1$. Replacing the smooth cutoff by 1 in the transform of $D_f$ gives a leading term of size $X^\beta(\log X)^{q+r-1}$ since $J(\rho)\ne0$. The absolute error is $O(1)$ by (3). On expanding the sum against $f$, the uncut alternating series and its derivatives through that log power vanish **after the finite combination**. The bound for the remaining tail by three differences applies to each step $2^j u/X$ separately. Their combined cost is $O((u/X)^2)$ with fixed $q,a$. Finally $P_q$ has the same upper bound and central lower bound as needed in the [positive part of that proof](xi_lmm_mass.md#a-positive-average-with-a-short-tail). This gives (4) even for equal growth at distinct heights or a repeated pole.

The coefficients $m(n)$ are bounded by the number of ordered factorizations into $1+2q|\Gamma|$ factors, hence by $O_\epsilon(n^\epsilon)$. This follows by expanding $G/\zeta$; each shifted coefficient has magnitude at most 1. Thus $|g_m(v)|\ll_\epsilon v^{1+\epsilon}$ for $v\ge1$. The part through $\sqrt X$ cannot supply (4), and $|g_m(\sqrt X)|$ is smaller than the required peak by a power. Consequently

$$
\boxed{\int_{\sqrt X}^{X}|g_m'(v)|(1+\log(X/v))\,dv
        \gg X^\beta(\log X)^{q+r-1}.} \tag{5}
$$

**Nonnegative charges survive.** For $X=N^2$ take $I_j=[X/j,X/(j-1)]$ and $b_j=\lceil N\max_{I_j} g_m\rceil$ as in the integer calculation, $2\le j\le 2X$. Logarithmic differentiation and inversion give $w(n)\log n=(w*\Lambda_*)(n)$ and $m*w=\mathbf1_{n=1}$, where $*$ denotes Dirichlet convolution. Thus

$$
\mathcal C_N=\sum_j b_j w(j)\log j -N S_*(X)
=\sum_j \big(b_j-Ng_m(X/j)\big)w(j)\log j . \tag{6}
$$

Every summand on the right is nonnegative. Choose any $0<\delta<\beta-1/2$ and take $P$ so large that $p^{-\delta}\le1/2$ for $p>P$. Then $w(j)\ge j^{-\delta}$: in the exponential defining $W$, each coefficient of the logarithm at $n=p^k$ is at least $n^{-\delta}/k$ by (2). Compare coefficientwise with $\zeta(s+\delta)$. Write $r_j=\max_{I_j}g_m-g_m(X/j)$. Starting at $g_m(1/2)=0$ and adding the rises up to a maximum gives $\sum_j r_j\ge M(X)=\max_{v\le X}g_m(v)$. Consequently (4) gives at **every** sufficiently large square

$$
\mathcal C_N\ge N(\log2)(2X)^{-\delta} M(X)
  \gg N X^{\beta-\delta}(\log X)^{q+r-1}.
$$

Along infinitely many $N=2^k$ we can drop the loss $\delta$ using only cells $2,3,4$, whose weights are unchanged. Together they cover $[X/4,X]$, so their rises total at least $M(X)-M(X/4)$. If these differences were $o(X^\beta(\log X)^{q+r-1})$ at $X=4^k$, summing the geometric tail would give the same little-oh bound for $M(4^k)$, contradicting (4).

## Keeping all the original signs

For the second version take $u(p)=\Lambda_*(p)/\log p$ from (2) and extend $u$ completely multiplicatively. Put

$$
\widehat w(n)=u(n),\quad \widehat m(n)=\mu(n)u(n),
\quad \widehat\Lambda(n)=u(n)\Lambda(n).
$$

These identities follow from the Euler factors $(1-u(p)p^{-s})^{-1}$. In particular $\widehat m$ vanishes at exactly the original nonsquarefree integers and has the same sign everywhere else. We check the alteration to the estimates, since prime powers in this version can have large relative errors.

Write $\widehat W$ for this Euler product. In $E=W/\widehat W$ the log coefficients at primes vanish. At $p^k$ with $p>P$, $k\ge2$, their moduli are at most

$$
4p^{-kd}/k+4p^{-d}(1+4p^{-d})^{k-1}.
$$

This uses $|u(p)^k-1|\le k|u(p)-1|\max(1,u(p))^{k-1}$. At real part $3/8$, summing over $k\ge2$ costs $O(p^{-d-3/4})$ per prime, summable since $d\ge1/3$. Thus $E$ has absolutely summable coefficients with weight $n^{-3/8}$ and is nonzero on that closed half-plane. The inverse transform changes by this factor: $1/\widehat W=E/W$. The new $D_f$ is the sum of dilates of the first one with the coefficients of $E$, so $D_f(v)\ll v^{3/8}$ by (3) and vanishing below $1/2$. Its transform is $E(s)J(s)$, still nonzero at the targets. This gives (4) again because $3/8<\beta$, and (5) since $|\mu(n)u(n)|\ll_\epsilon n^\epsilon$ on squarefree integers. The identity (6) and its two lower bounds also hold with hatted weights: $u(p)\ge p^{-\delta}$ at every prime by the same choice of $P$, hence $u(j)\ge j^{-\delta}$.

**The precise exponent.** Both versions satisfy $V_X=X^{\max(\Theta,\beta)+o(1)}$, with $\Theta$ the supremum of the ordinary zero real parts. Indeed for any $\sigma>\beta$, $G$, $1/G$, $E$ and $1/E$ all have absolutely summable coefficients with weight $n^{-\sigma}$. The comparison from (1) and the [ordinary upper bound](xi_lmm_signed.md#the-arithmetic-estimate-that-remains) give the upper estimate by taking $\sigma>\max(\Theta,\beta)$. For the lower estimate, (5) covers $\beta$. At any ordinary zero of order $r$ with real part greater than $\beta$, the multiplier in the mass proof vanishes to order $r$ and $J$ and $EJ$ are nonzero: all shifted zeta arguments now have real part greater than 1. Repeat the proof of (4) and (5) at that zero with log power $r-1$. Take fixed zeros approaching $\Theta$ if necessary. This uses no assumption that a rightmost zero exists.

**How small is the change?** Fix $r_0\ge1$ and take $P$ sufficiently large. Define $u_+$ completely multiplicatively by $u_+(p)=1+4p^{-d}$ above $P$, and 1 elsewhere. Expanding products gives $|u(n)-1|\le u_+(n)-1$. Thus

$$
\sup_{Y\ge1}\frac1Y\sum_{n\le Y}|\widehat m(n)-\mu(n)|^{r_0}
\le \sup_{Y\ge1}\frac1Y\sum_{n\le Y}(u_+(n)^{r_0}-1)
\le \prod_{p>P}\frac{1-1/p}{1-(1+4p^{-d})^{r_0}/p}-1
\ \longrightarrow 0 .
$$

For the last inequality write $u_+^{r_0}=\mathbf1*c$ with $c(p^k)=u_+(p)^{(k-1)r_0}(u_+(p)^{r_0}-1)\ge0$ and $\mathbf1(n)=1$. Count multiples by $\lfloor Y/n\rfloor\le Y/n$. The log of the product is $O_{r_0}(\sum_{p>P}p^{-1-d})$. For $r_0=2$, $d=1/3$, $P=2^{120}$, each log factor is at most $18p^{-4/3}$, since $(1+4p^{-1/3})^2-1\le9p^{-1/3}$ and the denominator is at least $1/2$. Summing even over all integers gives $54/2^{40}$; exponentiating and subtracting 1 gives less than $5\cdot10^{-11}$.

## Checks

The [program](../experiments/xi/perturb.py) uses $P=512$, $d=1/3$ and heights $13\pi/\log2$, $15\pi/\log2$. It checks one insertion, a double insertion, and two tied insertions. Through $2N^2=2048$ it constructs $w$ by log differentiation and $m$ independently by convolution, bounds the sum of absolute inversion errors, evaluates cell maxima, and checks the price and alternating identities. The two models agree through 2048; separate calculations at powers of 521 check the correction through the fifth power. The final mean-square constant uses the analytic bound for the much larger cutoff, without sieving to that cutoff.

```sh
mkdir -p build
uv run --no-project experiments/xi/perturb.py > build/xi-perturb.txt
uv run --no-project experiments/xi/perturb.py --bits 512 > build/xi-perturb-high.txt
cmp build/xi-perturb.txt build/xi-perturb-high.txt
cmp build/xi-perturb.txt experiments/xi/out-perturb.txt
```
