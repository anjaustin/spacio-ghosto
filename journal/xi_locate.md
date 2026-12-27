# Why 23 is the cutoff for four readings

**27 December 2026 · [The integer calculation](xi_integers.md) · [Error bounds](xi_scale.md) · [Code](../experiments/xi/locate.py) · [Results](../experiments/xi/out-locate.txt)**

Each round gives two integers, $E$ and $V$. Consider a contest: multiply $V$ by a whole number and see whether the product beats $E$.

* **22 eventually loses.** We can show this without assuming RH.
* **23 wins at arbitrarily late rounds if and only if RH holds.** In fact, RH would make it win every round starting at 7. We have not proved that it keeps winning.

The reason is that the ratio $E/V$ converges. Our hand argument gives just two possibilities for its limit:

| Case | What the four readings pick out | Limit of $E/V$ |
|---|---|---:|
| RH holds | The first zero, at height $14.134725\ldots$ | $22.44893942582076\ldots$ |
| RH fails | A zero to the right of the line | Above $10^{24}$ using [Platt and Trudgian](https://arxiv.org/abs/2004.09765) |

Just counting the zeros below height 20 suffices to separate the cases. The much larger gap uses the published verification through height three trillion.

At round 13 the [direct calculation](../experiments/xi/out-locate.txt) gave $E/V\approx22.4489394280$ and a fitted height of $14.1347251423$. The calculation starts with the round number alone. It recovered the first zero's height to within a billionth. The model with an added quartet [below](#checks-and-controls) shows how misleading even greater accuracy can be.

The number 23 depends on our choice of scale. It is the smallest whole multiplier that would work under RH. **There is no winning round number.** The goal is to prove that for every stopping point there is a later win. Even the much weaker inequality $E<10^{24}V$ at arbitrarily late rounds would suffice with the published verification.

**Follow-up:** [A product of least common multiples](xi_lcm.md) gives an arithmetic target with an exact bit budget. A one-sided bound on the product [limits growth of all four readings](xi_bridge.md). The last section there supplies the bound using an external theorem; the independent attempt remains open.

## Two integers from the same input

Use the [exact recurrence](xi_integers.md#the-exact-calculation) at $n=2^k$, $h=4k+2$. Its last step computes $I_j$ for $j=n-1,n,n+1$. Include $j=n-2$ using the same coefficients, then remove the alternating term:

$$
(a,b,c,d)=(I_{n-2}-Q,\ I_{n-1}+Q,\ I_n-Q,\ I_{n+1}+Q).
$$

Compute

$$
E=b^2-ac,\qquad V=(b-c)^2-(a-b)(c-d).
$$

The second expression applies the same rule to the three neighboring differences. No division or square root is needed for the test $E<23V$. The error calculation in [the fixed-point version](xi_scale.md#final-sign-and-the-cost-of-cancellation) already covers the extra reading because its binomial sum is shorter.

## Which zero do we see?

Use the [same transformation](xi_signs.md#why-zeros-show-up)

$$
q_s=\frac{3/2}{2-s},\qquad w_s=1-2q_s,\qquad
|w_s|^2=1+\frac{6(\operatorname{Re}s-1/2)}{|2-s|^2}.
$$

Among the nontrivial zeros in the upper half-plane, choose $\rho$ with largest $|w_\rho|$, breaking ties by largest $|q_\rho|$. These two numbers fix the real part and then the positive height. Write $q=q_\rho$, $w=w_\rho$ and let $\nu$ be the multiplicity.

* If RH holds, all the $|w_s|$ equal 1 at the zeros in question. The largest $|q_s|$ picks out the first zero.
* Otherwise reflection gives at least one $|w_s|>1$. Since $|w_s|\to1$ at large heights, the maximum exists and is isolated from all strictly smaller values. The winner need not be the lowest exception.

The four integers divided by

$$
Q\,4\nu |q|^h |w|^{n-2}
$$

are, in order,

$$
\operatorname{Re}(z_k w^i)+o(1),\qquad
i=0,1,2,3,\qquad z_k=\frac{q^h w^{n-2}}{|q|^h |w|^{n-2}} .
$$

Here $|z_k|=1$ but the phase can change at every round. In the second case this is the [dominant pair estimate](xi_signs.md#why-different-zeros-cannot-hide-an-exception): smaller growth rates lose exponentially in $n$, while ties lose by a factor $(|q_s|/|q|)^h$. In the first case the scale shrinks, so we need the [stronger remainder estimate](xi_scale.md#why-the-first-zero-controls-the-rate). The other nontrivial zeros contribute at most $(9/40)(1.5/20)^{h-2}=o(|q|^h)$. In the trivial-zero bound replace $n-1$ by $n-2$; it and the integer approximation error are still $o(|q|^h)$. All bounds apply to each of the four positions.

## Why the changing phase drops out

This is the two-exponential case of Prony's method. Write $w=u+iv$ and temporarily take the four inputs to be the exact real parts of $z,zw,zw^2,zw^3$ for $|z|=1$. They satisfy

$$
c=2ub-|w|^2a,\qquad d=2uc-|w|^2b.
$$

Writing $z=x+iy$ gives $a=x$, $b=ux-vy$. Substitution yields

$$
E=v^2,\qquad F:=c^2-bd=|w|^2E,\qquad
C:=bc-ad=2uE,\qquad V=E+F-C=|1-w|^2E.
$$

For the actual scaled readings each identity holds up to $o(1)$: all inputs stay bounded, and the expressions are polynomials. The fixed number $v$ is nonzero because $\rho$ is nonreal. Undoing the scale multiplies every quadratic expression by the same positive factor. **Both $E$ and $V$ are therefore eventually positive, whichever case holds**, and

$$
\boxed{\displaystyle\lim_{k\to\infty}\frac E V
=\frac1{|1-w|^2}=\frac{|2-\rho|^2}{9}.}
$$

For the first zero this is $1/4+\gamma_1^2/9$, strictly between 22 and 23. The [interval calculation](../experiments/xi/locate.py) checks this and counts exactly one upper-half-plane zero through height 20. Any exception therefore gives a limit greater than $400/9$. With the published height $T=3\cdot10^{12}$ it is greater than $T^2/9=10^{24}$. This proves both claims about the multipliers.

### Getting the real part and height back

The same four integers even give a sequence converging to $\rho$. Put $\Delta=4EF-C^2$. When $E,V,\Delta>0$ use

$$
\widehat\beta_k=\frac12+\frac{3(F-E)}{2V},\qquad
\widehat\gamma_k=\frac{3\sqrt\Delta}{2V}.
$$

Indeed $\Delta/E^2\to4v^2>0$, $F/E\to|w|^2$ and $C/E\to2u$. Since $v<0$ for a zero of positive height, the displayed formulas converge to the real and imaginary parts of $2-3/(1-w)=\rho$. For the fit itself, $(2-\widehat\beta_k)^2+\widehat\gamma_k^2=9E/V$ exactly. The script checks the polynomial identities symbolically over the integers.

At a finite round the fitted point can lie slightly off the line even when the first zero dominates. A fit alone does not certify a zero.

## Why a single loss from round 7 onward would matter

The limit argument allows some early losses. We can put a deadline on those **assuming RH**. The direct calculation covers rounds 7–10. Here is a uniform estimate for $k\ge11$ using only the first zero and the count through height 20.

Under RH we have $|w|=1$, $\nu=1$ and $|q|>r=21/200$. Divide the four readings by $4Q|q|^h$. By the [remainder bounds](xi_scale.md#why-the-first-zero-controls-the-rate), the error in each scaled entry relative to the exact first pair is bounded in absolute value by

$$
\frac{(9/40)(3/40)^{h-2}+(9/8)(1/200)^{h-2}+B_m}{4r^h},
\qquad B_m=4m(9/4)^m\,400000\,(3+2\sqrt2)^{-L}.
$$

Here $(h-2)/(2e(n-2))<1/200$ at 11 and decreases thereafter. Both of the first two terms after division decrease since their bases are below $r$. When $k$ increases by one, $m$ increases by $n+4$, $L$ by $(n+4)/2$, and $m$ less than doubles. So the last term after division shrinks by a factor at most $2(47/50)^{2048}/r^4<1$, using $(9/4)/(1+\sqrt2)<47/50$. At round 11 the displayed bound is already below $\delta=2\cdot10^{-6}$.

For the exact first pair each scaled input has magnitude at most 1. A product of two inputs thus changes by at most $2\delta+\delta^2$. Each of $E,F,C$ changes by at most $4\delta+2\delta^2$ on this scale. Since $V=E+F-C$, the error in either $E-22V$ or $23V-E$ is at most $70(4\delta+2\delta^2)<0.0008$. Both expressions exceed $0.0008$ for the exact pair by the formulas $E=v^2$, $V=|1-w|^2E$. The script checks these constants by intervals.

Thus on RH we have $22V<E<23V$ at **every** round $k\ge7$. A verified violation there, with this derivation checked, would disprove RH. The starting round matters: at round 6 the direct calculation gives $E>0$ and $V<0$.

## Checks and controls

* **Direct.** The four integer readings use no zero data. Rounds 4–6 have $\Delta<0$, so the program declines to fit a pair. From round 7 through 13 the direct enclosures give $22<E/V<23$. Through round 8 we check all four readings against the full integer calculation by cross multiplication. Through 10 we also check each one by a separate Taylor series calculation.
* **With a finite-height theorem.** We enclose each reading using the first zero and the [finite-height error bound](xi_scale.md#what-we-can-certify-without-assuming-rh), allowing arbitrary zeros above $T$ in the critical strip. The ratio stays between 22 and 23 at rounds 11–95. All four direct intervals lie inside these bounds at rounds 11–13. At round 95 the fitted point is within $10^{-50}$ of the first zero. This calculation uses that zero as an input.
* **A hidden exception.** In a model keeping only the first pair and an added quartet at $1/2\pm0.49\pm (T+1)i$, the fit at round 95 is within $10^{-30}$ of the first zero. At round 96 it is within $10^{-30}$ of $0.99+(T+1)i$ and the ratio exceeds $10^{24}$. The jump concerns the model. It does not predict a jump for ζ.
* **A tie.** In a second model add two quartets. Take the right-hand zeros at $0.6+24i$ and $0.9+it$ with the latter twice as far from 2. The distance squared and the excess real part over $1/2$ both quadruple, so the two $|w|$ agree exactly. The second $|q|$ is half as large. At round 24 the fit is within $10^{-20}$ of $0.6+24i$.

The controls show why a long accurate run can leave the central question open. The missing step is a direct upper bound on $E$ relative to $V$ at arbitrarily large rounds.

## Reproduce

From the repository root, `uv run --no-project experiments/xi/locate.py` runs the direct checks through 10 and the finite-height and model checks. The full direct run through 13 can take several minutes:

```sh
mkdir -p build
uv run --no-project experiments/xi/locate.py --through 13 > build/xi-locate.txt
cmp build/xi-locate.txt experiments/xi/out-locate.txt
```

We also ran `uv run --no-project experiments/xi/locate.py --through 12 --guard 320 --bits 1024`. The printed values matched on all common rounds with the default 256 guard bits and 512-bit intervals.
