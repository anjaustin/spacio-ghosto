# Three signs that would settle the Riemann hypothesis

**27 December 2026 · [Integer calculation](xi_integers.md) · [Code](../experiments/xi/signs.py) · [Checks](../experiments/xi/verify_signs.py) · [Results](../experiments/xi/out-signs.txt)**

At each round we calculate three numbers. Here is the question:

> Do the signs **−, +, −** occur at infinitely many rounds?

For either of the two calculations below, **yes is equivalent to RH**. If there is a single exception to RH, from some round onward the three signs can never occur together again. The location of that round is unknown.

We got rid of the [large matrices](xi_primes.md) and the [auxiliary characters](xi_proof.md). One version uses ordinary primes. The [second version](xi_integers.md) uses only integer arithmetic after rounding some explicit fractions. If we keep the sizes of the readings, we can even [sample just the 1st, 4th, 9th, 16th, … primes](#keeping-only-the-square-indexed-primes). All versions have growing costs. These are hand derivations of criteria. **We have no independent proof of the infinite recurrence.**

We can prove the pattern through round 95 using a published result about zeros up to a finite height. We can also prove it forever if we allow a little extra averaging. A control shows why that last step loses information. [Changing the weight of each prime](#how-accurate-must-the-prime-weights-be) reveals a second obstacle: even positive weights tending to 1 can force the wrong signs.

## The prime calculation

For an integer $k\ge4$ set

$$
n=2^k,\qquad h=4k+2,\qquad m=n+h+1,\qquad a=3/2 .
$$

For $\ell=h,\ldots,m$ calculate

$$
u_\ell=2a^\ell\left(1-\sum_{p\le64^m}
\frac{(\log p)^\ell}{p^2(\ell-1)!}\right)
$$

with each prime counted once. The three numbers are

$$
S_{j,h}=\sum_{i=0}^j\binom ji(-2)^i u_{h+i},\qquad j=n-1,n,n+1. \tag{1}
$$

At round 4 they are approximately $-1.00355,\ +1.00284,\ -1.00227$. Even here the cutoff is $2^{210}$. We enclosed these sums by bounding tails of convergent series, without enumerating primes to that cutoff. The integer version at this round uses 30 terms and a common denominator of 8,796 bits.

### Why zeros show up

For a complex number $s$ write

$$
q_s=\frac a{2-s},\qquad w_s=1-\frac3{2-s}=1-2q_s .
$$

The key estimate, proved [below](#accounting-for-every-error), is

$$
S_{j,h}=(-1)^j+2\sum_{\rho}q_\rho^h w_\rho^j+e_{j,h},
\qquad |e_{j,h}|<0.44 . \tag{2}
$$

Sum over **all nontrivial zeros**, including both signs of the imaginary part and counting multiplicities. The integer version, divided by its positive denominator, satisfies (2) with error below $0.004$. The two calculations need not agree at every round for a general collection of zeros. Each has the same infinite test. The error bounds hold also for integer $h\ge4k+2$, recomputing $m$ and the cutoff.

The map $w$ is the one in [generalized Li criteria](https://arxiv.org/abs/1304.7895) at parameter 2; see also [Sekatskii's arithmetic formula](https://arxiv.org/abs/1305.1421). The identity $q=(1-w)/2$ makes the factor $q^h$ a normalized finite difference in the power index. Our argument uses a growing difference order to distinguish equal growth rates, then checks three consecutive powers at exponentially spaced rounds. We make no priority claim.

We will use two elementary bounds. The paired [product for ξ](xi.md#what-one-number-counts) at zero and the expansion of ξ at 1 give

$$
\sum_\rho\operatorname{Re}(1/\rho)=-\xi'(0)/\xi(0)
=1+\gamma/2-\tfrac12\log(4\pi)<1/40
$$

where $\gamma$ is Euler's constant. Indeed the paired factors in $s$ are proportional to $(s-\rho)(s-(1-\rho))$; absolute convergence of the real parts follows from the strip and order one. At 1 use $(s-1)\zeta(s)=1+\gamma(s-1)+\cdots$ and $\psi(1/2)=-\gamma-2\log2$. A zero at height $t$ and its reflected partner contribute at least $1/(1+t^2)$, hence $|t|>6$. Also, for $\rho=\beta+it$,

$$
\sum_\rho |2-\rho|^{-2}\le
\sum_\rho\left(\frac{\beta}{|\rho|^2}+
\frac{1-\beta}{|1-\rho|^2}\right)<1/20 . \tag{3}
$$

Thus $|q_\rho|<1/4$, $\operatorname{Re}w_\rho>0$ and

$$
|w_\rho|^2=1+\frac{6(\beta-1/2)}{|2-\rho|^2}.
$$

On RH all $|w_\rho|=1$, and the entire sum including its factor 2 in (2) has modulus below $(9/40)4^{2-h}$. This proves the signs at every round under RH.

### Why different zeros cannot hide an exception

If RH fails, reflection supplies a zero with $|w_\rho|>1$. Take the largest $|w_\rho|$ and, among ties, the largest $|q_\rho|$. The maximum above 1 exists and is isolated because $|w_\rho|\to1$ at large heights. These two moduli fix $\beta$ and $|t|$, leaving just **one conjugate pair**, possibly repeated.

Write $w,q$ for this pair's representative and $d$ for its multiplicity. Divide the three readings by $4d|q|^h|w|^n$, which tends to infinity. All zeros of strictly smaller $|w_\rho|$ contribute $o(1)$ after division: there is a strict exponential gap, $\sum|q_\rho|^2$ is finite and $h=O(\log n)$. Each remaining tie with smaller $|q_\rho|$ loses by a ratio raised to $h\to\infty$. This second step is why the difference order grows.

For some angle $x=h\arg q+n\arg w$ depending on the round, the three normalized readings are therefore

$$
\left(\operatorname{Re}(e^{ix}/w),\quad
\operatorname{Re}(e^{ix}),\quad
\operatorname{Re}(w e^{ix})\right)+o(1).
$$

Call the three main terms $A,B,C$. They satisfy

$$
|w|^2 A+C=2\operatorname{Re}(w)B,\qquad B^2-AC=\sin^2(\arg w)>0 .
$$

If the desired signs kept recurring, take a convergent subsequence of the phases on the unit circle. At its limit $A,C\le0$ and $B\ge0$. The first identity forces all three to vanish; the second forbids it. This proves eventual failure, including the case of multiple zeros with exactly equal growth rates.

**Two readings suffice if we keep their sizes.** Under RH both of the first two readings have absolute value below 2. With an exception their maximum absolute value tends to infinity: $A,B$ cannot vanish together. With signs alone the third reading matters. At round 8 a quartet inserted at $1/2\pm1/4\pm2.37i$ in the integer calculation changed the readings to approximately $-227.95,+154.16,+419.68$. The first two signs survived.

## Keeping only the square-indexed primes

There is another way to discard data. List the primes in order up to the cutoff. Keep the first, then keep one out of the next three, one out of the next five, and so on. Let each kept prime stand for its entire block. Discard any incomplete final block.

For example, taking the last of each block keeps $2,7,23,53,\ldots$ with weights $1,3,5,7,\ldots$. With $N$ primes in range this uses just $\lfloor\sqrt N\rfloor$ of their values. Even the choice **inside** each block is arbitrary. It may change from round to round.

Let $\widetilde S$ be (1) with these weights and the original $h=4k+2$. The modified question is whether the following holds infinitely often:

$$
\boxed{\max(|\widetilde S_{n-1,h}|,|\widetilde S_{n,h}|)<64n^2.}
$$

On RH this passes every round. An exception forces failure at every sufficiently late round. Here we test the **sizes**; we do not assert the original three signs for this sample. The cutoff $64^m$ is still enormous. Finding the selected primes or their ranks can itself cost a great deal.

**Proof.** For $x\ge1$ let $D(x)$ be the total weight of selected primes up to $x$ minus the original count up to $x$, freezing both totals at the cutoff. If that count is $r^2+u$ with $0\le u\le2r$, the weight is either $r^2$ or, for $u>0$, possibly $(r+1)^2$. Hence $|D(x)|\le2\sqrt x$. No estimate for prime gaps enters here.

Let $G(s)$ be the difference between the two finite sums of $(\log p)p^{-s}$. Partial summation on $\sigma=\operatorname{Re}s=1/2+1/n$ gives

$$
G(s)=\int_1^\infty D(x)(s\log x-1)x^{-s-1}\,dx,\qquad
|G(s)|\le2(n^2|s|+n).
$$

Apply the [vertical integral bound](#accounting-for-every-error) to $G$. Put $b=2-\sigma\ge23/16$, $s=\sigma+it$. Since $h/n\le18/16$,

$$
|w_s|^j\le e^{3(n+1)/(nb^2)}<5,\qquad
|q_s|^h\le e^{h/(nb)}(1+t^2/b^2)^{-2}<3(1+t^2/b^2)^{-2}.
$$

Using $|s|\le1+|t|$ and integrating gives

$$
|\widetilde S_{j,h}-S_{j,h}|
\le30 n^2\left(\frac{17b}{32}+\frac{b^2}{\pi}\right)<50 n^2 .
$$

Under RH the original absolute values are below 2. If RH fails, the first two original readings have maximum magnitude at least a fixed positive constant times $|q|^h |w|^n$ eventually, by compactness of the phases above. This outruns every polynomial in $n$. That proves both directions with room for the sampling error.

**Finite check.** Among the 78,498 primes through one million, we kept 280. Substituting those representatives for that prefix at round 4 changed all three readings by less than $0.001$ with either the first or last prime of each complete block. The [script](../experiments/xi/thin.py) enumerates the full prefix to measure the change. The bound above applies at the actual cutoff; this small observed error is specific to the prefix.

## How much averaging changes the answer

For a fixed input sequence, put $V_{j,h}=(-1)^j S_{j,h}$. Pascal's identity gives

$$
V_{j,h+1}=(V_{j,h}+V_{j+1,h})/2 .
$$

This is a literal average of neighbors. The identity holds with the prime cutoff or integer approximation held fixed, and for the infinite prime sums. When we change $h$ in the actual test we also update the cutoff; (2) bounds its effect.

Consider adding $\lceil c(n+1)\rceil$ averages to $h=4k+2$, with a fixed $c\ge0$. There is an exact boundary:

$$
c_*=\sup_\rho \frac{\max(0,\log|w_\rho|)}{\log(1/|q_\rho|)} .
$$

* For $c\ge c_*$ the pattern holds **at every round**. Indeed $|w_\rho||q_\rho|^c\le1$, so the extra factor cancels every possible growth contribution even at $j=n+1$. The bound after (3) applies with the original $h$.
* For $c<c_*$ the pattern fails **at every sufficiently large round**. In the preceding proof maximize $|w_\rho||q_\rho|^c$ first. Its maximum exceeds 1, is isolated, and the tie breaker $|q_\rho|$ still fixes a unique conjugate pair. In $q_\rho^h w_\rho^n$ the remaining exponent of $|q_\rho|$ after extracting this growth rate to the $n$th power is $4k+2+c+O(1)$. The same tail and phase arguments apply.

The independent target is $c_*=0$. Any fixed positive rate of averaging can conceal an exception high enough.

### What a verified finite height buys

[Platt and Trudgian](https://arxiv.org/abs/2004.09765) proved that the zeros through height $T=3\cdot10^{12}$ are on the line. We use their result here; we did not repeat their computation. For every possible exception above that height,

$$
\log|w_\rho|\le\frac3{2T^2},\quad |q_\rho|\le a/T,\qquad
c_*\le\frac{3}{2T^2\log(T/a)}<6\cdot10^{-27}.
$$

Thus that last positive rate works for every $k$. Even with **no extra averaging**, for $4\le k\le95$,

$$
4k\log(T/6)-\frac{3(2^k+1)}{2T^2}>0 .
$$

It suffices to check 95 since $(2^k+1)/k$ increases. This bounds $|q_\rho|^{h-2}|w_\rho|^j$ by $4^{2-h}$ for the high zeros too. Equation (3) now gives the same signs through round 95. The inequality reverses at 96. This is a limit of the estimate, with no inference of a failure for ζ.

### A control just above that height

Take a toy sequence consisting of $(-1)^j$ and just one quartet at $1/2\pm0.49\pm (T+1)i$ in (2), with zero error. Its middle contribution from the quartet is:

| Round | Original rule | With extra averages at rate $6\cdot10^{-27}$ |
|---:|---:|---:|
| 95 | $+2.96\cdot10^{-1889}$ | $-6.71\cdot10^{-4817}$ |
| 96 | $+2.28\cdot10^{870}$ | $+1.17\cdot10^{-4985}$ |

At round 96 all three contributions exceed $10^{870}$ under the original rule. The 476 extra averages hide the change. The same bounds on this quartet alone show the averaged version passes forever. This control concerns a model sequence. It makes no assertion about actual zeros at that height. A tiny numerical upper bound on $c_*$ leaves the central mathematical question intact.

## Accounting for every error

For a function $G$ analytic near 2 write

$$
\mathcal T(G)=2a^h\sum_{i=0}^j\binom ji(-3)^i
[z^{h+i-1}]G(2-z).
$$

In particular $\mathcal T(1/(s-b))=2q_b^h w_b^j$. Let $Z(s)=-\zeta'(s)/\zeta(s)$. For $\operatorname{Re}s>1$,

$$
\frac1{s-1}-\sum_p\frac{\log p}{p^s}
=\frac1{s-1}-Z(s)+Z(2s)+
\underbrace{\sum_p\sum_{r=3,5,\ldots}(\log p)p^{-rs}}_{H(s)} .
$$

Applying $\mathcal T$ on the left gives (1) without the cutoff. On the right the first two terms give $2\sum_\omega q_\omega^h w_\omega^j$ over **all** zeros, including $-2,-4,\ldots$. This follows by logarithmically differentiating the genus-one product of $(s-1)\zeta(s)$, entire of order one. The constant terms disappear because $h\ge2$, and the series of inverse squares converges. Equivalently use the product for ξ and the partial fractions of the digamma function.

The term $Z(2s)$ gives

$$
(-1)^j-\sum_\omega q_{\omega/2}^h w_{\omega/2}^j .
$$

The alternating term comes from the pole with residue $1/2$ at $s=1/2$. This is the effect of counting each prime only once.

**Trivial and halved zeros.** All have $|w|\le1$ and $|q|\le1/2$. The combined contribution is below $3\cdot2^{2-h}$: the squared $q$ sums for the trivial and halved trivial zeros, including their factors 2 and 1, are at most $9/8$ each by comparison with integrals. The halved nontrivial zeros cost at most $9/20$ by $|4-\rho|\ge|2-\rho|$ and (3).

**Odd powers and omitted primes.** For $G$ a bounded absolutely convergent Dirichlet series on and to the right of $\operatorname{Re}s=\sigma<2$, the residue at 2 gives

$$
|\mathcal T(G)|\le\frac1\pi\int_{\mathbb R}
|q_s|^h |w_s|^j |G(s)|\,dt,\qquad s=\sigma+it .
$$

Indeed integrate $2q_s^h w_s^j G(s)$ up that line and close to the right. The arc vanishes and the residue is $-\mathcal T(G)$. For $H$ use $\sigma=2/5$, $b=2-\sigma=8/5$. Then

$$
|H(s)|\le\frac{Z(6/5)}{1-2^{-4/5}}
\le\frac{26}{5(1-2^{-4/5})}<13 .
$$

Here $\zeta(6/5)\ge5$ by integration, and $-\zeta'(6/5)\le26$ by bounding the unimodal sum by its integral 25 plus its maximum. Both $|q|$ and $|w|$ are below 1. Extract $|q|^4$ for integration. The remaining product is at most $(15/16)^{14}(7/8)^{15}$: use $h-4\ge14$, $j\ge15$, and maximize $a^{14}x^7(1-3x/5)^{15/2}$ for $x=(b^2+t^2)^{-1}\le25/64$, where it increases. Thus

$$
|\mathcal T(H)|\le \frac{13a^4}{2b^3}(15/16)^{14}(7/8)^{15}<0.43918 .
$$

For the primes beyond $64^m$, use $\sigma=3/2$. Their sum in absolute value is bounded by $(2m\log64+4)8^{-m}$ by integration. Use $|q|\le3$, $|w|\le5$ and integrate two powers of $|q|$. The resulting error is at most

$$
3^h5^j(m\log64+2)8^{-m}
\le (5/8)^m(m\log64+2)<0.000011
$$

for $m\ge35$. Together these bounds give (2).

## How accurate must the prime weights be?

An attempt to prove (1) by replacing primes with an average distribution has to account for the following effect. Give prime $p$ a weight $1+\epsilon_p$ in place of 1. We can keep the weights positive, leave **any finite prefix** exactly as it was and make the remaining changes uniformly as small as desired.

1. If $|\epsilon_p|\le C p^{-1/2-\delta}$ for any fixed $\delta>0$, the change in all three readings tends to zero. This preserves the infinite test.
2. At the boundary, put $\epsilon_p=p^{-1/2}$ beyond the prefix. This reverses the alternating term in (2). On RH the new signs eventually read **+, −, +**.
3. For **any** $0<\alpha<1/2$ put $\epsilon_p=b p^{-\alpha}\cos(2\log p)$ beyond the prefix, with $0<b<1$. This forces the original pattern to fail at every sufficiently late round, regardless of RH. Even the maximum magnitude of the first two readings tends to infinity.

These changes preserve the prime number theorem for the weighted sum of $\log p$: summing the absolute changes through $x$ costs only $O(x^{1-\alpha}\log x)$ in the third case. Such an estimate alone cannot settle the signs.

**Proof.** The omitted primes beyond $64^m$ still cost $o(1)$ by the cutoff estimate. On $\operatorname{Re}s=1/2$ the kernel has $|w_s|=1$ and $|q_s|^h=(1+t^2/a^2)^{-h/2}$. Its integral tends to zero by dominated convergence. Thus any perturbation with $\sum_p|\epsilon_p|(\log p)/\sqrt p<\infty$ contributes $o(1)$ by the vertical integral. This proves the first case and lets us ignore any fixed finite prefix.

For the other cases put $D(s)=\sum_p(\log p)p^{-s}$. For $\operatorname{Re}u>0$ we may replace $D(s+u)$ by $Z(s+u)$ inside $\mathcal T$ at cost $o(1)$: the difference consists of powers of order at least two, absolutely convergent even on $\operatorname{Re}s=1/2$. The product argument used for (2) gives

$$
\mathcal T(Z(s+u))=2q_{1-u}^h w_{1-u}^j-
2\sum_\omega q_{\omega-u}^h w_{\omega-u}^j .
$$

At $u=1/2$ every shifted zero has real part below $1/2$, so its $w$ has modulus below 1. Their sum is $o(1)$ by the summable squared $q$ bound. The pole supplies $2(-1)^j$, which is **subtracted** from (2), proving the second case.

For the cosine choose $u=\alpha+2i$ and take real parts. The new pole at $z=1-\alpha-2i$ contributes $-2b\operatorname{Re}(q_z^h w_z^j)$. Here $|w_z|>1$ and $\operatorname{Re}w_z>0$. Every shifted nontrivial zero has smaller real part than $z$ and absolute height above 4, so its $|w|$ is strictly smaller by the modulus formula. Shifted trivial zeros have $|w|<1$. Among the genuine zeros and the new pair, the largest $|w|$, then largest $|q|$, again picks one conjugate pair. The new pair cannot coincide with a true zero because its height is 2. The [phase argument](#why-different-zeros-cannot-hide-an-exception) works unchanged: a negative coefficient simply adds $\pi$ to the phase.

With no prefix excluded, the second case gives **+, −, +** at all four checked rounds 4–7. With $b=1/2$ and $\alpha=1/4$ the third case passes 4–6, then gives approximately $-5.859,-1.000,+3.866$ at 7. These are deliberately altered sums over the actual primes.

## Checking the finite prime sums

Let $P(s)=\sum_p p^{-s}$. The [verification script](../experiments/xi/verify_signs.py) computes the Taylor series of $P(2-z)$ twice. It uses Möbius inversion of the Euler product, with $\mu$ the Möbius function:

$$
P(s)=\sum_{p\le B}p^{-s}+
\sum_{d\ge1}\frac{\mu(d)}d
\left(\log\zeta(ds)+\sum_{p\le B}\log(1-p^{-ds})\right).
$$

Use $B=1$ and then $B=256$, directly summing the 54 small primes in the second calculation. With $D$ terms retained in $d$, bound the omitted derivative on $\sigma=3/2$. For $B=1$ use $\sum_{d>D} Z(3d/2)\le 2\cdot 2^{-3(D-1)/2}$ by comparison with $Z(3)<1$ and geometric summation. For $B=256$ bound both geometric tails by a combined factor 4 and integrate $4(\log x)x^{-3(D+1)/2}$ from $B$ to infinity. The preceding vertical integral multiplies either bound by at most $5^m/2$. Include the finite cutoff error separately. The enclosures agree at rounds 4–7. For the altered weights we use shifted series with $B=1$; the same absolute bounds apply to each shift because its real part is positive.

The [companion calculation](xi_integers.md) gives an exact sign test without any prime or ζ calls, and the commands for reproducing both experiments.
