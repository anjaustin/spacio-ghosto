# One integer per round

**27 December 2026 · [Three signs](xi_signs.md) · [Exact calculation](../experiments/xi/signs.py) · [Independent checks](../experiments/xi/verify_signs.py) · [Output](../experiments/xi/out-signs.txt)**

The [prime test](xi_signs.md) at round 4 asks for primes up to $2^{210}$. Here is a second test built from just 30 weighted terms at that round. It uses integer addition, multiplication, division with remainder and comparisons. The size grows: by round 8 our implementation uses integers hundreds of thousands of bits long.

The target is a single inequality. The calculation below gives three integers $I_-,I_0,I_+$ and a positive denominator $Q$ from the round number alone. Define

$$
J_k=Q^2-I_0^2+I_-I_+ .
$$

**RH is equivalent to $J_k>0$ for infinitely many $k$.** Under RH it is positive at every round. An exception would make it negative at every sufficiently late round. The equivalence is a hand argument. Finding a direct reason why these integers must keep coming out positive remains open in our approach.

**Follow-up:** [How close to one is the integer test?](xi_scale.md) gives a shorter way to certify the sign, a prediction for the rate of convergence, and a sufficient condition for the next round beyond our finite-height bound.

## The exact calculation

Use $k\ge4$, $n=2^k$, $h=4k+2$, $m=n+h+1$, $L=\lceil m/2\rceil+12$ and $B=2^{3L}$. The version with [extra averaging](xi_signs.md#how-much-averaging-changes-the-answer) increases $h$ first. Two lists of integers of length $L$ suffice.

1. **Weights.** Form the polynomial $T_L$ by $T_0=1$, $T_1=x$, $T_{i+1}=2xT_i-T_{i-1}$. Define $c_i$ by exact polynomial division:

$$
\sum_{i=0}^{L-1} c_i x^i=\frac{T_L(3)-T_L(1-2x)}{1+x}.
$$

For $r=1,\ldots,L$ put $W_r=c_{r-1}(M/r)^2$, with $M=\operatorname{lcm}(1,\ldots,L)$.

2. **Exponents.** Write $2^p\le r<2^{p+1}$. Put

$$
H(t)=2\sum_{i=0}^{L-1}\frac{t^{2i+1}}{2i+1},\qquad
b_r=\left\lfloor B\left(pH(1/3)+H\left(\frac{r-2^p}{r+2^p}\right)\right)\right\rfloor .
$$

Only rational arithmetic is needed inside the floor.

3. **Recurrence.** For any list of pairs $(W_r,b_r)$ let $A=\sum W_r$. For $\ell=1,\ldots,m$ compute

$$
P_\ell=A^{\ell-1}\sum_r W_r b_r^\ell,\qquad
K_\ell=P_\ell-\sum_{i=1}^{\ell-1}\binom{\ell-1}{i-1}K_i P_{\ell-i}.
$$

Run it on the two lists together to get $A,K_\ell$. Run it again on the two pairs $(2,0),(-1,b_2)$ to get $A'=1,K'_\ell$.

4. **Three integers.** Set

$$
D=(m-1)!(AB)^m,\quad Q=2^{h-1}D,\qquad
Y_\ell=D-\frac{D}{(\ell-1)!(AB)^\ell}(K_\ell-A^\ell K'_\ell).
$$

The division is exact. For $j=n-1,n,n+1$ respectively take

$$
I_j=(-1)^jQ+3^h\sum_{i=0}^j\binom ji(-3)^i Y_{h+i}.
$$

These are $I_-,I_0,I_+$. No zeros, primes or ζ values are inputs.

## Why this works

### What the recurrence computes

Formal exponentials help explain the calculation. If $F(t)=\sum W_r e^{b_r t}$, then $K_\ell=A^\ell(\log F)^{(\ell)}(0)$: differentiate $F'=F(\log F)'$ another $\ell-1$ times and multiply by $A^{\ell-1}$. Thus with $a=3/2$ and

$$
G_L(z)=\log\frac{\sum_{r=1}^L W_r e^{b_r z/B}}{2-e^{b_2 z/B}},
$$

we have $Y_\ell/D=1-\ell[z^\ell]G_L(z)$. For any analytic $G$ near zero let

$$
U_j(G)=2a^h\sum_{i=0}^j\binom ji(-3)^i
\left(1-(h+i)[z^{h+i}]G(z)\right).
$$

Then $I_j/Q=(-1)^j+U_j(G_L)$. The [prime calculation](xi_signs.md#accounting-for-every-error) shows $U_j(\log\zeta(2-z))$ is exactly $2\sum_\omega q_\omega^h w_\omega^j$ over **all** zeros including the trivial ones. In this version we put in $(-1)^j$ explicitly. We need to control the error in the whole binomial sum, where very large terms cancel.

### A contour on which the approximation is cheap

Set $w=1-3/z$, $R=9/4$, $\lambda=3+2\sqrt2$. The region $|w|\ge R$, including $w=\infty$, maps to a closed disk containing $z=0$. Throughout it $|z|\le12/5$ and $\operatorname{Re}z\le3/(R+1)=12/13$. In particular $s=2-z$ satisfies $\sigma=\operatorname{Re}s\ge14/13$.

Write $\eta(s)=(1-2^{1-s})\zeta(s)$. The weights come from [Cohen, Rodriguez Villegas and Zagier, Algorithm 1](https://doi.org/10.1080/10586458.2000.10504632). Put $d=T_L(3)=(\lambda^L+\lambda^{-L})/2$. On $[0,1]$, the polynomial with coefficients $c_i/d$ approximates $1/(1+x)$ with absolute error $\le 1/d$. Also $|c_i|\le d$: $T_L(1-2x)$ has positive real roots, so its coefficients alternate with absolute sum $d$; division gives signed tails of that sum.

Integrate the polynomial against $(-\log x)^{s-1}\,dx/\Gamma(s)$ on $[0,1]$. The monomials $x^{r-1}$ give $r^{-s}$ and $1/(1+x)$ gives $\eta(s)$. The error in $\sum (c_{r-1}/d)r^{-s}$ is therefore bounded by $\Gamma(\sigma)/(d|\Gamma(s)|)$. The gamma product gives

$$
\frac{\Gamma(\sigma)}{|\Gamma(\sigma+it)|}
=\prod_{v\ge0}\left(1+\frac{t^2}{(\sigma+v)^2}\right)^{1/2}
\le\sqrt{\frac{\sinh(\pi|t|)}{\pi|t|}}<20
$$

using $\sigma\ge1$, $|t|<5/2$ and the continuous value at zero.

The exponents satisfy $0\le\log r-b_r/B<2/B$. Indeed the two series use arguments at most $1/3$; before rounding, their total tail is at most $(p+1)2(1/3)^{2L+1}/((2L+1)(1-1/9))<1/B$. Consequently replacing $e^{z\log r}$ by $e^{zb_r/B}$ costs a relative error at most $6/B$.

After dividing out the constant $M^2d$, the numerator in $G_L$ differs from $\eta(s)$ by at most $(40+84)\lambda^{-L}$: use $|c_i|/d\le1$, $\zeta(\sigma)\le14$, and $B>\lambda^L$. After dividing by 2, the denominator differs from $1-2^{1-s}$ by at most $6\lambda^{-L}$. The true denominator has modulus above $1/20$, and $|\eta(s)|>1/280$ since $|1/\zeta(s)|\le\zeta(\sigma)$. These estimates also give $A>0$ by evaluation at zero.

Both relative errors are below $1/2$. Using $|\log(1+u)|\le2|u|$ there, we can choose an analytic log difference $E(z)=G_L(z)-\log\zeta(2-z)$ with the scaling constant subtracted, satisfying the generous bound

$$
\sup |E|\le400000\,\lambda^{-L}.
$$

### Propagating the error through the cancellations

By Cauchy's formula the change in $U_j$ is, up to sign, the integral of $2(a/z)^h(1-3/z)^j E'(z)\,dz/(2\pi i)$. Integrate by parts around the contour $|w|=R$. This puts the derivative on $2((1-w)/2)^h w^j$, whose derivative on the circle is bounded by its maximum modulus there times $h/(R-1)+j/R$. Hence

$$
|U_j(G_L)-U_j(\log\zeta(2-z))|
\le 4mR^m\,400000\,\lambda^{-L}<0.003 .
$$

For the last inequality check $m=35,36$; increasing $m$ by two multiplies the bound by at most $(37/35)R^2/\lambda<1$. The trivial zeros contribute at most $(9/8)2^{2-h}$. This proves the [three-sign estimate](xi_signs.md#why-zeros-show-up) with total error below $0.004$.

### One inequality

On RH the three readings $I_j/Q$ are within $0.005$ of $-1,+1,-1$, so $J_k/Q^2>0.98$. With an exception, divide the readings by the growing factor $4d_0|q|^h|w|^n$ from the [dominant pair argument](xi_signs.md#why-different-zeros-cannot-hide-an-exception), where $d_0$ is its multiplicity. After dividing $J_k/Q^2$ by the **square** of that factor the result tends to $-\sin^2(\arg w)<0$. The unknown phase cancels. This proves the claim about one integer.

## An obstacle to reusing rounded coefficients

One alternative is to cache the true coefficients $v_r=1-r[z^r]\log\zeta(2-z)$ and reuse them at every round. How accurately must they be stored? Here is an exact threshold for **arbitrary independent errors** of a particular form, using the original $h=4k+2$.

* Errors $|\delta_r|\le C2^{-r^2/16}$ change all three readings by $o(1)$ as $k\to\infty$.
* For every $0<c<1/16$, errors $\delta_r=(-1)^r 2^{-c r^2}$ make the change in all three readings tend to **positive infinity**.

Indeed the first error is bounded in modulus by

$$
2C a^h\sum_{i=0}^j\frac{6^i}{i!}\,2^{ki-(h+i)^2/16}
\le 2C a^h\sum_{i=0}^\infty\frac{6^i}{i!}\,2^{-(i-4k)^2/16}.
$$

Through $i=2k$ use $e^6 2^{-k^2/4}$ for the sum. Beyond that index the factorial tail beats any fixed exponential in $k$. For the second assertion all terms reinforce because $h$ is even. The term $i=4k$ alone has base-two logarithm $(4-64c)k^2+O(k\log k)$ by the binomial formula.

**A change at binary place 34,200.** Add $2^{-34200}$ to $v_{762}$ alone. Through round 94 the change in any reading is below $0.000001$. At round 95 all three readings increase by more than 7,000, destroying the pattern. The [finite-height argument](xi_signs.md#what-a-verified-finite-height-buys) bounds the original readings there. The shifts are computed directly from $2a^h\binom ji(-3)^i2^{-34200}$ with $i=762-h$, zero outside $[0,j]$. This is a temporary false alarm: eventually that coefficient leaves the sum.

The threshold concerns independent errors in a shared cache. The polynomial approximation above changes all the coefficients together. The contour argument bounds their combined effect.

## Reproduce

```sh
mkdir -p build
uv run --no-project experiments/xi/signs.py > build/xi-signs.txt
uv run --no-project experiments/xi/verify_signs.py > build/xi-verify-signs.txt
uv run --no-project experiments/xi/thin.py > build/xi-thin.txt
cat build/xi-signs.txt build/xi-verify-signs.txt build/xi-thin.txt > build/xi-combined.txt
cmp build/xi-combined.txt experiments/xi/out-signs.txt
uv run --no-project experiments/xi/verify_signs.py --bits 1024 > build/xi-verify-signs-high.txt
cmp build/xi-verify-signs.txt build/xi-verify-signs-high.txt
uv run --no-project experiments/xi/thin.py --bits 1024 > build/xi-thin-high.txt
cmp build/xi-thin.txt build/xi-thin-high.txt
```

The exact calculation covers rounds 4–8. The second script checks those rational values by interval Taylor series, compares with log ζ through round 10, checks the prime version through round 7, and verifies the controls and numerical constants. For the small planted quartet it multiplies by the [quartic factor](xi.md#a-shortcut-that-fails-at-every-order) in the series calculation and checks the change separately by summing the four contributions. The printed enclosures matched at $3m+512$ and $3m+1024$ bits for the series. The checks at rounds 95 and 96 evaluate bounds and controls only.

The [third script](../experiments/xi/thin.py) checks the [square-index sampling bound](xi_signs.md#keeping-only-the-square-indexed-primes) and compares all log moments in a finite prime prefix with Taylor series formed from the selected primes at 512 and 1,024 bits.
