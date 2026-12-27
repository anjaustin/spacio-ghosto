# Adding the bit errors without letting them cancel

**27 December 2026 · [The product](xi_lcm.md) · [Why short blocks matter](xi_gaps.md) · [Three ranges of primes](xi_bands.md) · [Code](../experiments/xi/budget.py) · [Output](../experiments/xi/out-budget.txt)**

For each $n$ we have an integer $P_n$ and a budget of $n^3$ bits. Suppose one product leaves a million bits unused and the next one goes a million bits over. We charge **two million bits**. Here is how far we can bound that bill without assuming RH.

Let $L(y)$ be the least common multiple up to $y$, with empty value 1. Use the last $n$ entries of the row below for $P_n$, the first $n$ for $P'_n$:

$$
A_j=L(2n^3/j)/L(n^3/j),\quad n\le j\le2n,\qquad
B_n=n^3-\operatorname{bitlength}(P_n).
$$

Write $b=b(m)$ for the number of binary digits in the number of binary digits of $m$, $I=I_m=\{m,\ldots,m+\lfloor m/b\rfloor\}$ and $W=\sum_{n\in I}n^2$. Our result by hand, with interval checks of the constants, is

$$
\boxed{\displaystyle \sum_{n\in I_m}|B_n|<\sum_{n\in I_m}n^2
          \qquad(2\le m\le 2^{64}).} \tag{1}
$$

This covers every ordinary block starting through **18,446,744,073,709,551,616**, including the whole block at that endpoint. The bound is on the **sum**. We separately checked $0\le B_n<n^2$ for each $2\le n\le10,240$ by a sieve. For $10^{14}\le m\le10^{17}$ we can also show that **over 99.9%** of the indices in each block satisfy $P_n<2^{n^3}<P'_n$.

There are two different results here:

* **All scales.** We can bound the rounding from counting whole entries in the row, even in mean square. This uses elementary prime bounds and a first derivative estimate. The key is to follow the same prime power through many rows.
* **Finite range.** To bound the remaining prime sum we use three published inputs: Büthe's computation for $\psi$, Platt and Trudgian's verification through height three trillion, and Chourasiya and Simonič's explicit zero density estimate. We did not repeat those computations. The [previous growth argument](xi_gaps.md#the-size-of-the-worst-possible-displacement) needs (1) for arbitrarily large starts. **We have no independent proof of that step.**

## What the second product removes

Write $c=\log 2$, $x=n^2$, $\psi(y)=\log L(y)=\sum_{r\le y}\Lambda(r)$, where $\Lambda(p^a)=\log p$ for prime powers and the other weights vanish. Use

$$
T(v)=\max(0,\min(2v-1,2-v)),\quad S(x)=\sum_r\Lambda(r)T(x/r),
\qquad D_n=\frac{S(n^2)-cn^2}{n}.
$$

Moving the row over by one place adds $\psi(2x)-2\psi(x)+\psi(x/2)$ to its log. The [exact count](xi_lcm.md#the-prime-powers-counted-by-a-row) therefore gives

$$
\begin{aligned}
J_n&=\frac{\psi(2x)-2\psi(x)+\psi(x/2)}{2x},\\
C_n&=\frac{\tfrac12\log(P_nP'_n)-nS(x)}{x}\\
&=\frac1x\sum_{a=1,2}(-1)^{a-1}
       \sum_{ax/2<r\le ax}\Lambda(r)\left(\{an^3/r\}-\tfrac12\right),\\
\frac{\log P_n-cn^3}{n^2}&=D_n+C_n-J_n,\qquad
\frac{\log P'_n-cn^3}{n^2}=D_n+C_n+J_n .
\end{aligned} \tag{2}
$$

The rounding of the **bit length** costs another number in $(0,c/n^2]$ when going from the third line to $-cB_n/n^2$. Use the weighted norms

$$
\|f\|_{p,m}=\left(\sum_{n\in I} n^2|f_n|^p/W\right)^{1/p},\quad p=1,2 .
$$

On the block 800–1000 we measured $\|C\|_{2,m}=0.001084$ and $\|D\|_{2,m}=0.05006$ to the digits shown. With [altered weights](../experiments/xi/lcm.py) these became **0.001076 and 5.115**. The change that broke the test was in the prime sum.

## A mean square bound from integer division

In fact for $m$ large we have

$$
\boxed{\displaystyle \sum_{m\le n\le 5m/4}|C_n|^2=O(\log^4 m),
\qquad \|C\|_{2,m}<0.00042\quad(m\ge10^{14}).} \tag{3}
$$

The sum on the left has **no division by its length**. Thus for any fixed tolerance only $O(\log^4 m)$ indices in this interval can exceed it. We give the constants since the estimate will be used below.

Put $A=5/4$. Only two weight bounds enter: $0\le\Lambda(r)\le\log r$ and $\psi(y)\le\kappa y$ at $y=aA^2m^2$ for $a=1,2$. We can take $\kappa=2$ elementarily. Indeed $\psi(q)-\psi(\lceil q/2\rceil)\le q\log 2$ for integral $q\ge2$ by the middle binomial coefficient. Iterate; the sum of the arguments is at most $2q+\lceil\log_2 q\rceil$, which suffices (check $q=2,3$ directly). The argument also works for other nonnegative weights satisfying the same two bounds.

Write $e(t)=\exp(2\pi it)$. We use the [Kuzmin–Landau bound, Lemma 2](https://arxiv.org/abs/2002.05982): on an interval where the derivative is monotone and lies in $[j+\theta,j+1-\theta]$ for one integer $j$, the exponential sum over integers has modulus at most $\cot(\pi\theta/2)\le2/(\pi\theta)$. This follows from the same bounds on first differences after subtracting $j$ times the argument. Singleton sums also satisfy the bound.

**Two rows at a time.** For $1\le h\le K$ with $12A^2K/m<1/2$, form the matrix

$$
U_{nr}=\mathbf1_{an^2/2<r\le an^2}\,e(ha n^3/r),
\qquad m\le n\le Am .
$$

The diagonal of $UU^*$ costs at most $aA^2m^2$. For two different rows at distance $d$, the common $r$ form an interval. The derivative in $r$ of the phase difference has monotone magnitude between $3hd/(aA^4m^2)$ and $12hA^2d/(am^2)<1/2$. The off-diagonal entry thus costs at most $am^2/d$, using $2A^4<3\pi$. The maximum absolute row sum bounds the squared operator norm of $U$, by $am^2[A^2+2(1+\log m)]$. Also $\sum_{r\le aA^2m^2}\Lambda(r)^2\le\kappa aA^2m^2\log(2A^2m^2)$.

Since $W\ge m^3/b$, the sum over $a$ of the weighted RMS norms of $(U\Lambda)_n/n^2$ is at most

$$
G=3A\sqrt{\kappa\log(2A^2m^2)[A^2+2(1+\log m)]\,b/m}.
$$

For the ordinary **unnormalized** Euclidean norm over all $m\le n\le Am$, replace $b/m$ by 1, using $n^{-2}\le m^{-2}$.

**The jump at an integer.** On $[\delta,1]$ keep $t-1/2$. On $[0,\delta]$ join $1/2$ at zero to $\delta-1/2$ by a line. The periodic result majorizes $\{t\}-1/2$, and its value at $-t$ majorizes $1/2-\{t\}$, including integers. Its mean is $\delta/2$. Integrating the derivative $1-\delta^{-1}\mathbf1_{(0,\delta)}$ gives Fourier coefficients of modulus at most

$$
\min\{1/(2\pi h),1/(2\pi^2\delta h^2)\}\qquad(h\ge1).
$$

For either sign of each centered inner sum in (2) we can therefore use the same bound by the constant term and the **moduli** of the exponential sums. The omitted frequencies cost at most $1/(\pi^2\delta K)$ times the mass. Take $\delta=1/Q$, $K=Q^2$. Summing both signs of the frequency, splitting at $Q$, then using the triangle inequality in the Euclidean norm gives

$$
\|C\|_{2,m}\le G\left(\frac{1+\log Q}{\pi}+\frac1{\pi^2}\right)
       +3\kappa\left(\frac\delta2+\frac1{\pi^2\delta K}\right). \tag{4}
$$

For the unnormalized version multiply the last term by at most $\sqrt m$. Taking $Q=\lfloor\sqrt{m/40}\rfloor$ proves the first part of (3). The same proof works with $A=\sqrt2$, since $2A^4<3\pi$; use 50 in place of 40. This will be useful for the [integer compression](xi_bands.md).

For the numerical part take $Q=10^5$. At $m=10^{14}$ bound $b$ by 7. This substitution at the lower endpoint bounds $G$ on the whole tail: replace $b$ by $1+\log_2(1+\log_2 m)$, less than 7 there. The resulting expression decreases, since the logarithmic derivative of the product of the three numerator factors with respect to $\log m$ is at most $3/\log m<1$ there and beyond. The [program](../experiments/xi/budget.py) checks (4) with $\kappa=2$ and, later, with $\kappa=1+1/40000$.

## The prime estimates used for the finite range

We will need a bound $|\psi(y)-y|\le\epsilon y$. We use $\epsilon=1/5000$ for $y\ge8192^2/2$, and $1/40000$ for $y\ge10^{19}$. Through $10^{19}$ the first follows from [Büthe, Theorem 2, (1.5)](https://arxiv.org/abs/1511.02032), $|\psi(y)-y|\le0.94\sqrt y$ for $11<y\le10^{19}$. Here are details for the longer range and for the zero estimates below.

Write $H=3\cdot10^{12}$, $\ell=\log H$, $\rho=\beta+i\gamma$ for a nontrivial zero, counting multiplicities. [Platt and Trudgian](https://arxiv.org/abs/2004.09765) give $\beta=1/2$ for $|\gamma|\le H$. We use the [ramp and tent formulas](xi_lcm.md#why-the-quarter-is-enough-on-rh), denoting the tent transform by $h(s)=(3-2^s-2^{1-s})/[s(1-s)]$ here.

### Counting zeros with a Gaussian

For $1\le u\le2$ we have $e^{-v^2/4}\le 2u/(u^2+v^2)$. Maximize $(u^2+v^2)e^{-v^2/4}/u$ in $v$; the maximum $4e^{u^2/4-1}/u$ is largest at an endpoint in $u$. Hence

$$
\sum_\rho e^{-(t-\gamma)^2/4}\le 2\operatorname{Re}\frac{\xi'}{\xi}(2+it)
           \le\log|t|+5.02\quad(|t|\ge H). \tag{5}
$$

The first inequality uses $u=2-\beta$ and the Hadamard product paired about $1/2$. For the second, the two rational terms cost at most $4/|t|$, and $2|\zeta'/\zeta|\le2\sum_{n\ge2}\log n/n^2<2.4$ by integral comparison. The gamma term, apart from $-\log\pi$, is

$$
\operatorname{Re}\frac{\Gamma'}{\Gamma}(1+iv)
=-\gamma_{\rm E}+\sum_{j\ge1}\frac{v^2}{j(j^2+v^2)}
\le 1.5+\log(1+|v|),\qquad v=t/2,
$$

by splitting at $\max(1,\lceil|v|\rceil)$. For $-1\le t\le T+1$, $T\ge H$, use 3 for the rational terms to get $\log T+7$ overall. Integrating over this interval counts every $0<\gamma\le T$ with weight at least $2e^{-1/4}$. Thus the count $N(T)\le T\log T$. Partial summation gives the convenient loose allowance

$$
\sum_{|\gamma|>H}\gamma^{-2}\le 8(\ell+1)/H=:\tau .
$$

### From the ramp to prime mass

The convex function $R(y)=\sum_r (y/r-1)_+\Lambda(r)$ satisfies $\psi(y)=yR'_+(y)-R(y)$. By the ramp formula, with $F(y)=y(\log y-1-\gamma_{\rm E})$,

$$
|R(y)-F(y)|\le 0.047\sqrt y+\tau y+3\qquad(y\ge2).
$$

Indeed every $1/[\rho(1-\rho)]$ has positive real part and their sum is $2+\gamma_{\rm E}-\log(4\pi)<0.047$. This bounds the low mass since these terms are real there. Use $\gamma^{-2}$ for the high terms. The constant covers $\log(2\pi)$ and the trivial zeros.

Between the two secants with endpoints $y(1\pm\delta)$ and $y$ lies $R'_+(y)$. Use $F''(y)=1/y$, $yF'(y)-F(y)=y$. With $\delta=1/50000$ and $E=0.047/\sqrt{10^{19}}+\tau+3/10^{19}$, the relative error for $y\ge10^{19}$ is at most

$$
\delta/[2(1-\delta)]+(2+2/\delta)E<1/40000 .
$$

This also proves $|J_n-1/4|\le9\epsilon/4$ whenever the prime bound applies throughout $[n^2/2,2n^2]$.

### Moving from integer samples to unit intervals

For real $y$ write $D_y=(S(y^2)-cy^2)/y$. Integration by parts on the two tent pieces gives $|S(x)-cx|\le3c\epsilon x$; the integral of $r|\partial_r T(x/r)|$ is $3cx$. On a smooth piece

$$
S'(x)=2\sum_{x<r\le2x}\Lambda(r)/r-\sum_{x/2<r\le x}\Lambda(r)/r .
$$

Each sum differs from $c$ by at most $(2+c)\epsilon$ by partial summation. Consequently $|dD_y/dy|\le[6(2+c)+3c]\epsilon<20\epsilon$ off the corners. By continuity, replacing $D_n$ by $\int_n^{n+1}D_y\,dy$ costs at most **$10\epsilon$**. We will apply the zero estimates to these whole cells. This avoids sampling a high-frequency sum only at integer points.

## What the unverified zeros can cost

The exact formula for $D_y$ has terms $-h(\rho)y^{2\rho-1}$ and trivial zeros of total size $\le4/y^5$ for $y\ge8192$ by a geometric series. The [sum of the coefficients](xi_lcm.md#why-the-quarter-is-enough-on-rh) before the minus sign is

$$
\sum_\rho h(\rho)=\log(27/(4\pi))-\gamma_{\rm E}.
$$

Through $H$ each weight is positive; above $H$ we have $|h(\rho)|\le6/\gamma^2$. The low zeros and trivial terms together therefore cost at most

$$
L_0=\log(27/(4\pi))-\gamma_{\rm E}+6\tau+4/8192^5<0.1876 .
$$

**Saving on the first range.** When $b=4$ we average the first twenty conjugate pairs in absolute value. Their combined weight exceeds 0.139 and $14<\gamma<80$ by Arb. Put $a=2/\pi$, $\theta=\arccos a$ and $s=2(\sin\theta-a\theta)$. A primitive of $|\cos v|-a$ has oscillation $s$, the positive area on one period. The average of $|\cos(2\gamma\log y)|$ over the cells with weights $n^2/W$ is at most

$$
a(1+1/m)^2+\frac{s\,4(5/4+1/m)^3}{28}<0.78.
$$

Indeed replace $n^2$ by $y^2$, then change variables to $v=2\gamma\log y$. The increasing weight $y^3/(2\gamma)$ costs at most its final value times $s$ on the mean-zero part, by integration by parts. Use $W\ge m^3/4$. The script subtracts the resulting saving from $L_0$.

### A bound in mean square above the verified height

Write $z=\rho-1/2$, $v=2\log(y/m)$ and

$$
F_m(v)=\sum_{|\gamma|>H}h(\rho)m^{2z}e^{zv}.
$$

First take finite sums. The cells lie in $0\le v\le1/2$. For $4\le b\le7$, $A_b=1+1/b$,

$$
\frac1W\sum_{n\in I} n^2\int_n^{n+1}|F_m(2\log(y/m))|^2dy
\le5.25\int_0^{1/2}|F_m(v)|^2dv ,
$$

since $dy=y\,dv/2$ and $bA_b^2(A_b+1/8192)/2<5.25$. The square of the cell average is bounded by the cell average of the square.

Majorize the last integral without the 5.25 by $e^{1/4}\int_{\mathbb R} e^{-v^2}|F_m(v)|^2dv$. Expanding the Gaussian integral bounds the kernel in each cross term by $\sqrt\pi e^{1/2}e^{-(\gamma-\gamma')^2/4}$ including the majorant factor. Apply $2|ab|\le|a|^2+|b|^2$ and (5). Since $\sqrt\pi e^{1/2}(1+5.02/\ell)<3.5$, we get

$$
\int_0^{1/2}|F_m(v)|^2dv
\le 3.5\cdot72\sum_{\gamma>H}
          \frac{(\log\gamma)m^{4(\beta-1/2)}}{\gamma^4}. \tag{6}
$$

The 72 includes both signs and $6^2$. Absolute convergence on the finite interval permits the limit.

**Counting by real part.** For $T\ge H$, $1/2\le\sigma\le1$, [Chourasiya and Simonič, Corollary 1 and Table 1](https://arxiv.org/html/2507.15184v2) give, for positive ordinates,

$$
N(\sigma,T)\le64(\log T)^2(T\log T)^{q},\qquad
q=\frac{3(1-\sigma)}{2-\sigma}.
$$

The three table coefficients are below 47, 10 and 170; use $47+10+170/\ell<64$. We use **both** $q\le1$ and $q\le3(1-\sigma)$.

Take $m\le M$, $r=4\log M>3\log(H\ell)$, and $p=1+4/\ell$. For $T\ge H$ the sum of $(\log\gamma)m^{4(\beta-1/2)}$ over $H<\gamma\le T$ is at most

$$
U(M)(T/H)^p,\qquad
U(M)=64\ell^3M^2\left(\frac{H}{64\ell M^2}
                 +\frac r{r-3\log(H\ell)}\right). \tag{7}
$$

To see this, allow 1 for every weight before multiplication by $\log\gamma$, using $N(T)\le T\log T$. For $\beta>1/2$ add the integral of $rM^{4(\sigma-1/2)}$ from $1/2$ to $\beta$. Exchange sum and integral. With $u=T/H$, use $\log T\le\ell u^{1/\ell}$ and
$(T\log T)^q\le (H\ell)^{3(1-\sigma)}u^{1+1/\ell}$. The remaining integral in $1-\sigma$ is bounded by extending it to infinity. This proves (7) uniformly even for $m$ far below $M$.

Partial summation against $T^{-4}$ now gives the RMS allowance on the cells

$$
\boxed{\displaystyle Z(M)=
\left(5.25\cdot3.5\cdot72\,\frac{U(M)}{H^4}\frac4{4-p}\right)^{1/2}.} \tag{8}
$$

It is below $0.00000117$ for $M=10^{14}$ and below $0.161$ for $M=2^{64}$. The same estimate at $2^{65}$ spends more than the available margin. That is a limit of the estimate. A **fixed** verified height leaves a term of order $M/H^2$ in (8).

## The middle range of row sizes

For $8192\le m<10^{14}$ we need a better finite rounding estimate than (4) at its smaller endpoint. In the [original counting formula](xi_lcm.md#the-prime-powers-counted-by-a-row), before centering, subtract $2/3$ from the fractional parts in the first band and $1/3$ in the second. The constants leave $\psi(x)-2\psi(x/2)/3-\psi(2x)/3$, of modulus at most $2\epsilon x$. The two absolute values are now bounded by the same function $|t-1/3|$ after reflecting one argument.

Use a trigonometric polynomial $P$ with constant $0.2982$ and degree 8 majorizing $|t-1/3|$ on $[0,1]$. Its integer coefficients in millionths are `COS` and `SIN` in the [script](../experiments/xi/budget.py), found by a linear program. Only the verification matters. Writing $c_h$ for the amplitude at frequency $h$, the program checks the excess at every endpoint of 2048 equal cells exceeds $(2\pi)^2\sum h^2c_h/(8\cdot2048^2)$. This bounds the error of linear interpolation of $P$; the target is convex. Both limits at the jump are covered. The constant term costs at most $0.2982(3+5\epsilon)/2$ after division by $x$.

To sum a nonconstant term **hold $r$ fixed**. The admissible $n$ form an interval, and the derivative of $ha n^3/r$ lies between $j=3h$ and $2j$. Choose $0<\theta<1/2$. At each $n$, the total prime mass where this derivative is within $\theta$ of an integer, divided by $n^2$ and summed over $a=1,2$, is at most

$$
U_h=3j\sum_{i=j}^{2j}\left(
\frac{1+\epsilon}{\max(j,i-\theta)}
-\frac{1-\epsilon}{\min(2j,i+\theta)}\right).
$$

This is the prime bound on the corresponding intervals of $r$, using the left limit at a closed lower endpoint. Away from these sets each remaining stretch costs $2/(\pi\theta)$ by Kuzmin–Landau. For fixed $a,r$ there is at most one stretch plus one for each interior integer crossed by the derivative. For any stretch to occur one needs $am^2/2\le r\le aA_b^2m^2$. For crossing $i$ one needs $jam^2/i\le r\le jaA_b^2m^2/i$. Thus the total mass of stretches divided by $W$ is bounded by

$$
V_h=\frac{3}{w}\left(L-l/2+(L-l)\sum_{i=j+1}^{2j-1}j/i\right),\quad
L=A_b^2(1+\epsilon),\quad l=1-\epsilon,\quad
w=\frac mb\left(1+\frac1b+\frac1{3b^2}\right)(1-1/m)^2 .
$$

Here $W/m^2\ge w$ by integrating $(1-1/m)^2y^2$ from $m$ to $A_bm$ over the cells. We use $c_h[U_h+2V_h/(\pi\theta)]$, with $\theta=\sqrt{2V_h/(3\pi)}$ chosen **at the first $m$** of each constant-$b$ range. Hold that choice fixed; $w$ only increases. This argument majorizes the absolute error before using cancellation in each trigonometric polynomial.

## Putting the bounds together

For $m\ge10^{14}$ the refined prime bound and (4) give $\|C\|_{2,m}<0.00029$. For (1) we add the bounds on $|J_n|$, the cell replacement, the bit-length rounding, and the low and high terms, then divide by $c$. The middle ranges use the preceding polynomial calculation instead of $C,J$. The following are rounded **up**. The last column uses the unrounded entries.

| Starts | Row rounding, bit and cell | Low and trivial zeros | High zeros | Upper bound for $\sum\lvert B_n\rvert/W$ |
|---|---:|---:|---:|---:|
| $8192\le m<2^{15}$ | 0.529120 | 0.153284 | 0.00000117 | 0.984502 |
| $2^{15}\le m<2^{31}$ | 0.492409 | 0.187597 | 0.00000117 | 0.981043 |
| $2^{31}\le m<10^{14}$ | 0.452983 | 0.187597 | 0.00000117 | 0.924163 |
| $10^{14}\le m\le2^{64}$ | 0.250596 | 0.187597 | 0.160558 | 0.863814 |

**Counting individual straddles.** If $P_n<2^{n^3}<P'_n$ fails, the absolute high cell average plus $|C_n|$ and the two allowances $10\epsilon+9\epsilon/4$ must reach $1/4-L_0$. No bit-length correction is needed for this comparison of real logs. The fraction of failing indices, unweighted, is at most

$$
\left(\frac{(5/4)(Z(M)+\|C\|_{2,m}+10\epsilon+9\epsilon/4)}
                 {1/4-L_0}\right)^2
$$

for $10^{14}\le m\le M$, since $W/(m^2|I|)\le(5/4)^2$. With the computed bounds this is below 0.001 for $M=10^{17}$ and below 0.04 for $M=10^{18}$.

**Small starts.** The sieve covers every required $n$ through 10,240. Through 1000 it uses [the earlier enclosures](xi_gaps.md#controls). For larger $n$ we keep prefix sums at multiples of eight through 209,715,200. For each prime $p$ write $p=2^s u$ with $s$ as small as possible subject to $u<2^{15}$. If $s>0$ then $u\ge2^{14}$. Interpolate $\log_2 u$ between adjacent integers with ordinates rounded down to multiples of $2^{-24}$, round down again and add $s$. Concavity and the second derivative bound show a loss below three grid units: the chord alone costs at most $2^{24}/(8\cdot2^{28}c)<1$ unit. For each row entry, rounding both endpoints down to multiples of eight omits up to seven integers at each end, with opposite signs. This costs at most $7\cdot28$ bits per entry. The remaining log errors cost at most $6n^3$ grid units per product. Both enclosures agree on their overlap in the sense that the coarser intervals contain the exact bit gaps. At 10,240 we get $25,541,066\le B_n\le30,323,146$.

**A late failure in a model.** Insert the quartet from $0.95+i(H+1)$ in the explicit formula alone. Its contribution to $D_n$ is below $10^{-6}$ in magnitude through the last block of (1), yet has weighted mean absolute value above 100 on $I_{10^{33}}$. For the latter bound use $|\cos v|\ge\cos^2 v$. The double angle has phase $4(H+1)\log n+\text{constant}$. Kuzmin–Landau and partial summation with the increasing weights $n^2$ give a weighted mean square of the cosine of at least $1/2-5(5/4)^3/(H+1)$, using $b\le10$. Subtract the reflected pair in absolute value. We have altered the spectrum here; this makes no assertion about the actual zeros.

## Reproduce

```sh
mkdir -p build
uv run --no-project experiments/xi/budget.py > build/xi-budget.txt
uv run --no-project experiments/xi/budget.py --bits 384 > build/xi-budget-high.txt
cmp build/xi-budget.txt build/xi-budget-high.txt
cmp build/xi-budget.txt experiments/xi/out-budget.txt
```

The program checks arithmetic, constants and controls. The inequalities between them are hand proofs. The [next calculation](xi_bands.md) replaces the remaining asymptotic question by a table of signed integers.
