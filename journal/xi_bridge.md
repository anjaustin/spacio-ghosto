# From a bound on LCMs to the four readings

**27 December 2026 · [The product](xi_lcm.md) · [The four readings](xi_locate.md) · [Integer recurrence](xi_integers.md)**

Why should $23V$ beat $E$? If it eventually stopped winning, the largest absolute reading would grow exponentially after division by the common denominator. Here is an arithmetic way to cap that growth. It only needs an **upper** bound on one product of least common multiples. Even a fixed allowance of extra bits per $N^2$ is harmless.

**Our deduction by hand:** for $n=2^k$,

$$
\boxed{
\log_2 P_N\le N^3+O(N^2)\ \text{for all sufficiently large }N
\quad\Longrightarrow\quad
\frac{\max(|a|,|b|,|c|,|d|)}{Q}=O(\sqrt n).
} \tag{1}
$$

The bridge uses the prime number theorem, integer division, and an explicit inversion of three neighboring terms. It does not need a prior bound on the real parts of the nontrivial zeros beyond the classical strip. The [last section](#what-an-external-theorem-buys) supplies the hypothesis using a recent arithmetic theorem. **We have not proved that input independently.**

## A positive average from integer division

For clarity write $l=\log 2$ here, reserving $c$ for the third reading. Recall the [tent sum](xi_lcm.md#the-prime-powers-counted-by-a-row) $S(x)$ and $D(t)=e^{-t/2}(S(e^t)-le^t)$. By counting the prime powers in the product, $\log P_N=NS(N^2)+O(N^2)$. Thus (1)'s hypothesis bounds $D(2\log N)$ above. Between these points $S$ is Lipschitz with constant $O(1)$ for $x\ge1$: each slope in $T(x/r)$ costs at most $2/r$, and $\psi(2x)=O(x)$. Consecutive squares differ by $O(N)$. Hence **$D$ is bounded above everywhere**.

To handle large negative values, let

$$
d\nu(v)=\sum_r\frac{\Lambda(r)}{\sqrt r}\delta_{\log r}(dv)-e^{v/2}dv,\qquad
K(t)=e^{-t/2}T(e^t),\qquad D=K*\nu .
$$

The even kernel $K$ vanishes outside $[-l,l]$. Define

$$
B(t)=e^{-t/2}\big(\lfloor e^t\rfloor-2\lfloor e^t/2\rfloor\big).
$$

The expression in parentheses is the last binary digit of $\lfloor e^t\rfloor$. Thus $B$ is nonnegative, integrable and at least $1/\sqrt2$ on $[0,l)$. With $x=e^t$,

$$
(B*\nu)(t)=x^{-1/2}\left(\log\frac{\lfloor x\rfloor!}{\lfloor x/2\rfloor!^2}-lx\right).
$$

Indeed $\sum_r\Lambda(r)\lfloor x/r\rfloor=\log(\lfloor x\rfloor!)$ by $\sum_{r\mid m}\Lambda(r)=\log m$. For the continuous term integrate $(\lfloor y\rfloor-2\lfloor y/2\rfloor)/y^2$ from 1 to infinity to get $\sum_{j\ge1}(1/(2j-1)-1/(2j))=l$. Stirling's estimate bounds $B*\nu$ everywhere and gives $O((1+t)e^{-t/2})$ for $t\ge0$.

It follows that $B*D=K*(B*\nu)$ is bounded and tends to zero at $+\infty$. All integrals are absolutely convergent at fixed $t$ by the support and decay of $B,K$ and the formula for $\nu$. Since $|D|=2\max(D,0)-D$,

$$
\sup_y\int_y^{y+1}|D(t)|\,dt<\infty . \tag{2}
$$

In fact $B*|D|$ is bounded, so we can cover a unit interval by two intervals of length $l$. Without the upper bound, $B*D\to0$ alone still rules out either $D\ge\epsilon$ or $D\le-\epsilon$ on a full tail. The contribution of any fixed initial half-line tends to zero by the exponential decay of $B$ and $D(u)=O(e^{u/2})$ there.

## Undoing the tent

For $j=n-2,\ldots,n+1$, $h=4k+2$, $p=3/2$, put

$$
f(t)=2p^h e^{-pt}\sum_{i=0}^j\binom ji(-3)^i
                         \frac{t^{h+i-1}}{(h+i-1)!}\quad(t\ge0)
$$

and set $f=0$ below 0. At fixed $k$ it is twice continuously differentiable with exponential decay. The [normalized reading before integer approximation](xi_integers.md#what-the-recurrence-computes) equals

$$
U_j(\log\zeta(2-z))=-\int f(v)\,d\nu(v).
$$

The density $e^{v/2}$ integrates each exponential monomial to 1 after the factorial division. The mass at $\log r$ gives precisely $\Lambda(r)r^{-2}(\log r)^{h+i-1}/(h+i-1)!$ inside the sum, from the Euler product at 2.

On $|t|\le l$ we have $K(t)=2e^{-|t|/2}-e^{|t|/2}$. Its second derivative equals $K/4$ away from the three corners. Accounting for the three jumps of its first derivative gives

$$
(\tfrac14-\partial_t^2)K
=3\delta_0-\sqrt2(\delta_l+\delta_{-l}).
$$

Write $g=f/4-f''$, $J_r=\int f(v-rl)\,d\nu(v)$ for integers $r$. Integration by parts on each smooth piece, or the displayed identity, gives

$$
\int g(t-rl)D(t)\,dt=3J_r-\sqrt2(J_{r-1}+J_{r+1}).
$$

Multiply by $2^{-|r|/2}$ and add. Each interior coefficient is zero except at $r=0$, where it is $3-2=1$. Thus

$$
J_0=\sum_{r\in\mathbb Z}2^{-|r|/2}\int g(t-rl)D(t)\,dt. \tag{3}
$$

**Boundary check.** First sum over $|r|\le m$. The remaining boundary terms have coefficients $O(2^{-m/2})$ on $J_{\pm m}$ and $J_{\pm(m+1)}$. At $-\infty$ the $J_r$ tend to zero by decay of $f$ and the density integral. For $r\to+\infty$ put $X=2^r$ and $F(y)=y^{-1/2}f(\log y)$. Then

$$
2^{-r/2}J_r=X^{-1}\sum_{q\ge1}\Lambda(q)F(q/X)-\int_0^\infty F(y)\,dy\longrightarrow0 .
$$

This is the prime number theorem for continuous weights on a compact interval, followed by a uniform tail estimate from $\psi(x)=O(x)$ and $F(y)=O_{j,h}(y^{-2}(1+\log y)^{h+j})$ for $y\ge1$. The limits are at fixed $j,h$. Merely bounding these boundary terms by a constant would not justify (3).

**Finite check.** At round 4 the [program](../experiments/xi/lcm.py) takes just the prime powers through 32. For each of the four orders it integrates $g$ against the two exponential pieces of each translated tent, using polynomial antiderivatives. It sums over $|r|\le6$ and subtracts the exact boundary combination
$2^{-3}\sum_{\pm}(J_{\pm6}-\sqrt2 J_{\pm7})$ for the atomic part. The continuous contribution to the reading is included separately as $2p^h(-2)^j$. The result agrees with a direct Taylor series of the same finite sum to within $10^{-25}$. Omitting the boundary correction fails that tolerance in all four positions. This tests the inversion on a finite measure; (3) for the full measure uses the limiting argument.

## A square-root bound for the readings

For the Fourier transform with kernel $e^{-iut}$,

$$
\widehat g(u)=(\tfrac14+u^2)\,2\left(\frac p{p+iu}\right)^h
                 \left(1-\frac3{p+iu}\right)^j .
$$

The last base has modulus **one**. This is where $p=3/2$ matters. Put $G_d(u)=(iu)^d\widehat g(u)$ for $d=0,1$. The logarithmic derivatives of both bases are bounded on the real axis. Since $1+j+h=O(n)$,

$$
|G_d(u)|+n^{-1}|G'_d(u)|
\le C(1+|u|^3)(1+u^2/p^2)^{-h/2}.
$$

The squared right side has uniformly bounded integral since $h\ge18$. By Plancherel,

$$
\int_{\mathbb R}(1+t^2/n^2)|g^{(d)}(t)|^2dt=O(1).
$$

Cauchy–Schwarz and $\int(1+t^2/n^2)^{-1}dt=\pi n$ give $\|g\|_1+\|g'\|_1=O(\sqrt n)$. On each unit interval the supremum of $|g|$ is bounded by the integral of $|g|+|g'|$ there. Apply (2) on translated unit intervals and sum: the integrals in (3) are $O(\sqrt n)$ uniformly in the shift. Summing the geometric weights proves $|J_0|=O(\sqrt n)$. The [integer approximation](xi_integers.md#propagating-the-error-through-the-cancellations) costs less than $0.003$ for each of the four readings divided by $Q$. This proves (1).

## How much can the missing upper bound grow?

The bounded-above hypothesis in (2) is stronger than the inversion needs. The same argument works if for some fixed $C$ and $K$,

$$
D(t)\le C(1+t)^K\qquad(t\ge0). \tag{7}
$$

Indeed $D(t)=-l e^{t/2}<0$ for $t<0$, since $x=e^t<1$ and no prime power $r\ge2$ contributes to $S(x)$. Convolving (7) with the nonnegative kernel $B$ gives $B*D_+(t)=O((1+t)^K)$ for $t\ge0$. Since $B*D$ is bounded, $B*D_-$ has the same bound, and hence $B*|D|(t)=2B*D_+(t)-B*D(t)=O((1+t)^K)$. Since $B\ge1/\sqrt2$ on $[0,\log2)$, two translates of this interval cover every unit interval. Thus

$$
\int_t^{t+1}|D(u)|\,du=O((1+|t|)^K). \tag{8}
$$

The kernel $g$ also depends on $n$, so (8) needs a weighted estimate. Fix an integer $m\ge K$. In the Fourier formula above, derivatives of every fixed order of the logarithmic derivatives of the two bases are bounded on the real axis. By the product rule $\|\partial_u^a G_d\|_2=O_a(n^a)$ for $d=0,1$ and $0\le a\le m+1$, using the same integrable square majorant as before after dividing by $n^a$. Plancherel gives $\|(1+|t|/n)^{m+1}g^{(d)}\|_2=O_m(1)$. One extra power pays for Cauchy–Schwarz against $(1+|t|/n)^{-1}$, of norm $\sqrt{2n}$. Thus

$$
\int (1+|u|)^m\bigl(|g(u)|+|g'(u)|\bigr)\,du=O_m(n^{m+1/2}). \tag{9}
$$

Split the integral $\int g(u)D(u+r\log2)\,du$ into unit intervals in $u$. By (8) and (9), its magnitude is at most $C(1+|r|)^K n^{C'}$ for every integer $r$. Equation (3) and the weights $2^{-|r|/2}$ therefore give

$$
|J_0|\le C n^{C'}\sum_{r\in\mathbb Z}(1+|r|)^K2^{-|r|/2}=O_{C,K}(n^{C'}).
$$

The boundary terms still tend to zero at fixed $n$ by the prime number theorem argument after (3). Hence the four readings divided by $Q$ are bounded by a fixed power of $n$, not only by $O(\sqrt n)$. In the last step an off-line zero still gives a factor $|w|^{n}$ times a polynomial, which beats every fixed power of $n$. Thus (7) would also prove RH.

Even $D(t)\le C_\epsilon e^{\epsilon t}$ for **each** $\epsilon>0$ would suffice. For each such rate the same positive average gives $\int_t^{t+1}|D|=O_\epsilon(e^{\epsilon t})$ for $t\ge0$. The [Mellin integral](xi_lcm.md#why-much-sparser-checking-would-suffice) then converges locally uniformly throughout $\operatorname{Re}s>1/2$. Any zero there would give a pole. One fixed positive rate would only give this argument to the right of $1/2+\epsilon$. The classical prime number theorem estimate $D(t)=O(\exp(t/2-a\sqrt t))$ does not give the family of bounds. The [prime-factor parity test](xi_liouville.md) takes a different approach to the missing cancellation.

## From the cap to 23

If there is an off-line zero, the [dominant conjugate pair](xi_locate.md#which-zero-do-we-see) has $|w|>1$. Its contribution gives

$$
\frac{E}{Q^2}=(4\nu_0 |q|^h |w|^{n-2})^2
                 \left((\operatorname{Im}w)^2+o(1)\right),
$$

where $\nu_0$ is its multiplicity. The positive leading coefficient survives every phase and every tie. This contradicts $E/Q^2=O(n)$ from (1). Reflection then gives RH and the [existing uniform estimate](xi_locate.md#why-a-single-loss-from-round-7-onward-would-matter) gives $22V<E<23V$ for all $k\ge7$. The growth bound alone would not imply a ratio bound for four arbitrary numbers.

## What an external theorem buys

This section **uses** OpenAI's [volume comparison for filtered jets, Theorem 8.4](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L12103-L12122). The two identical rows with disjoint supports and unequal shares are Alexandre Dumas's [Lemma 2 and equation (6)](https://doi.org/10.5281/zenodo.25415108), following [Liu's contact calculation, §4](https://arxiv.org/html/2612.28560v1#S4). Here we specialize to intervals of ratio 2, repeat the leaves to eliminate a linear error, and retain the constants. This is a deduction from an external arithmetic input, separate from the [Lean replay](xi_proof.md) and from the independent part of the investigation. We checked the substitution by hand, not the proof of the volume theorem.

For $x>2$ take $U=[1,2)$, $W=[x,2x)$. Direct integration gives

$$
\mathcal P=\sum_{r\ge2}\Lambda(r)\int_{W\cap rU}\frac{dt}{t^2}
          =\frac{S(x)}{2x}.
$$

For a band $I$ use the indicator on both automorphism labels over $\mathbb Q(i)$. In the [source notation](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L11913-L11968), $B(I)=2\int_I dt/t$, $R(I)=2\int_I dt/t^2$. Write $C$ for its finite contact form, $\mathcal W$ for the [quadratic energy](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L12076-L12096). We identify the bands with their indicators in these forms.

* The mixed part $C(aU+bW)-a^2C(U)-b^2C(W)$ is $2ab\mathcal P$. For a shift by $p^j$, $j>0$, each lower label has as many compatible upper labels as the ramification index. This cancels the reciprocal index in the [contact](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L6178-L6193), also at 2. The two lower labels give the factor 2. Putting $t=p^s y$ at the upper frequency changes $p^{-s}dy/y^2$ to $dt/t^2$. There are no equal-frequency mixed contacts.
* Within either band, no distinct frequencies have ratio a prime power except at endpoints. The equal-frequency contact at 2 cancels the discriminant term in $\mathcal W$: the two labels differ on the uniformizer $1+i$ by $2i$ of valuation $\log2$, and $D_{\mathbb Q(i)}=\log2$. In reciprocal coordinates $[1/2,1]$, the [archimedean formula](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L3260-L3270) has conjugate integral $\iint (s+t)^{-1}ds\,dt=2l-3\log(3/2)$. Each of the two single pieces contributes $l-(\gamma+\log(2\pi))/2$ to $2A_\Gamma$. Adding $B(U)R(U)/2=l$ gives

$$
\mathcal W(U)=2l-\frac{\gamma+\log(2\pi)+2l-3\log(3/2)}2
 =\frac12\left(\log\frac{27}{4\pi}-\gamma\right)=:w_0,\qquad
\mathcal W(W)=w_0/x .
$$

Take powers of two $M,A\ge1$. In one scalar block use both rows $(1)$, unit metric and flag, zero weights. In **each** packet use $A$ shares of $1/(2A)$ and $AM$ shares of $1/(2AM)$. In row one mark only the first group on $U$; in row two only the second group on $W$. Only one row can be active at a slot. There is no change of basis, so every required determinant is 1. The orders are $AU,AMW$. By [the scalar volume rule](https://github.com/openai/math/blob/b114a055eff859a44125453ac48797b1e16702db/preprints/Absolute-spectral-height-inequalities-on-the-projective-line-December-14-2026/build/main.tex#L7715-L7722) the left side is $C(AU+AMW)$. Cancel the two self terms in Theorem 8.4. The remaining $B R/2$ cross term is $A^2M l(1+1/x)$, the two leaf sums are $2A^2w_0$ and $2A^2M^2w_0/x$, and the metric error is $A(1+M/x)\log\sqrt2$. Divide by $2A^2M$:

$$
\mathcal P\le\frac l2(1+1/x)+w_0(1/M+M/x)
                  +\frac{\log\sqrt2}{2A}(1/M+1/x).
$$

Send $A$ to infinity at fixed $x,M$. Choose the power of two $M$ nearest to $\sqrt x$ on a logarithmic scale, so $x/M+M\le(3/\sqrt2)\sqrt x$. Hence

$$
S(x)\le l(x+1)+3\sqrt2\,w_0\sqrt x
      < l(x+1)+0.398\sqrt x .
$$

The [interval check](../experiments/xi/out-lcm.txt) verifies the numerical constant. This upper bound on $D$ suffices directly for (2) and (3). It also gives (1)'s hypothesis by the coarse counting estimate. **The missing independent step is an upper bound of this order with any fixed constant.** The exact constant 0.398 is too large to beat the [quarter from rounding](xi_lcm.md#the-prime-powers-counted-by-a-row) by direct comparison. The route through the four readings needs only boundedness, and in fact tolerates any fixed polynomial growth as shown above.
