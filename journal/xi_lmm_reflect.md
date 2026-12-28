# What sharing prime factors can save

**27 December 2026 · REFLECT · [Dependencies](xi_lmm_nodes.md) · [Decision](xi_lmm_synth.md) · [Checks](../experiments/xi/carries.py)**

**A prime factor can help several proposed constructions, but a single copy can pay for only one occurrence in the product.** Give each prime a price depending on its size. If the priced factors in *any* binomial coefficient cost at most its logarithm, the same holds when we pool all the factors. This lets us test all possible choices of splits at once.

Let $X=N^2$, $c=\log 2$, and $L(t)=\operatorname{lcm}(1,\ldots,\lfloor t\rfloor)$. Recall the [product and tent](xi_lcm.md#the-prime-powers-counted-by-a-row)

$$
P_N=\prod_{N<j\le2N}\frac{L(2N^3/j)}{L(N^3/j)},\qquad
T(v)=\max(0,\min(2v-1,2-v)).
$$

The prime number theorem gives $\log_2 P_N\sim N^3$. The [target](xi_bridge.md#how-much-can-the-missing-upper-bound-grow) needs control of the error down to $O_\epsilon(N^{2+\epsilon})$ for every $\epsilon>0$.

## How much a positive product must cost

Let $B_N$ be a product of at most $N^{1+o(1)}$ binomial coefficients with top indices bounded by **any fixed power of $N$**, times an arbitrary positive integer with $o(N^3)$ bits. Choices may depend on the primes. If $P_N\mid B_N$, then

$$
\boxed{\displaystyle
\liminf_{N\to\infty}\frac{\log_2 B_N}{N^3}
\ \ge\ 2c-\frac{\log^2(4/3)}{4c}
\ =\ 1.356444649135\ldots .} \tag{1}
$$

The same bound holds down any unbounded sequence of such multiples. Multinomials count according to how many binomials they split into. In fact the proof allows a small fixed power beyond $N$ factors, depending on the polynomial bound. We do not claim the constant is optimal.

This answers two questions left by the [separate divisibility argument](xi_lcm.md#what-divisibility-gives).

* **Must each entry supply its own primes?** No. The construction below strictly improves the old $1.386294\ldots$ by sharing. Inequality (1) shows why pooling cannot save the whole excess.
* **Could a long list of thin intervals beat the prime number theorem error?** We separate the cases by top and smaller part. For large tops we count possible carries on arithmetic progressions of integers, with an error that saves a power uniformly in the choice of top. This is where the size limits enter.

### A construction that really shares

Write $Y_j=\lfloor2N^3/j\rfloor$. Normally use $Y_j!/\lfloor Y_j/2\rfloor!^2$. For $j>9N/5$ pair it with $i=3N+1-j$, and put $a=\lfloor Y_i/3\rfloor$. If $a>\lfloor Y_j/2\rfloor$, switch the factor at $j$ to $\binom{Y_j}{a}$. These partners $i$ are distinct and stay in the unchanged part. Also $a<2X/3<Y_j$.

Legendre's formula counts a contribution at each prime power $r$. The switched factor still supplies every required $r$ in $(a,Y_j]$. For $Y_j/2<r\le a$ we have

$$
3r\le Y_i<2X<4r .
$$

The unchanged factor at $i$ contributes $3-2=1$ there. Its own row only needs $r>Y_i/2$, so this copy is spare. All other contributions are nonnegative. Summing at each prime proves exact divisibility. At $N=8$, row 16 is short of 37 and row 9 has a spare 37. Making both rows 15 and 16 rely on row 9 leaves the whole product short by exactly 37.

For $s=j/N$, let $y=2/s$, $a_s=2/(3(3-s))$ and
$h(a,b)=(a+b)\log(a+b)-a\log a-b\log b$, with $0\log0=0$. The scaled split tends to $(a_s,y-a_s)$ on $9/5<s\le2$. At the lower endpoint the two parts coincide. Stirling's formula and Riemann summation give the limiting cost in units of $N^3$ bits:

$$
2\log(9/5)+\frac1c\int_{9/5}^2 h(a_s,2/s-a_s)\,ds
\approx1.381254092339 .
$$

### Pricing one carry

Set $\tau=(4/3)^{1/4}/2$. On $\tau\le u\le2$ put

$$
w(u)=1+\log(u/\tau)-
\sum_{\substack{i=2,3\\i\tau\le u}}\frac{1+\log(u/(i\tau))}{i},
$$

and put $w=0$ elsewhere. The weight increases on each of its three pieces. Checking the endpoints gives $0\le w\le1+c$. Let $W(z)=\int_0^z w(u)\,du$ and

$$
F(z)=\int w(u)\lfloor z/u\rfloor\,du=\sum_{k\ge1}W(z/k).
$$

Here and below the integrals without limits are over positive reals. We claim for **all** $a,b\ge0$ that

$$
F(a+b)-F(a)-F(b)\le h(a,b). \tag{2}
$$

The left side integrates the $0$ or $1$ from subtracting the two denominator floors in a binomial. To see how the price was chosen, write $f(z)=z\log(z/\tau)$, $f(0)=0$, $f_+=\max(f,0)$. Up through 2,

$$
W(z)=f_+(z)-f_+(z/2)-f_+(z/3),\qquad F(z)=f_+(z).
$$

The terms at 2 and 3 cancel in the sum over $k$; $4\tau>2$. Also $h(a,b)=f(a+b)-f(a)-f(b)$. This proves (2) for $a+b\le2$ (below $\tau$ the left side is zero).

For larger tops $f-F$ is increasing beyond 2. Indeed, almost everywhere there,

$$
F'(z)\le(1+c)\sum_{z/2<k\le z/\tau}1/k < 1+\log(z/\tau).
$$

On $[2,3)$ and $[3,4)$ use $k=2,\ldots,5$ and $2,\ldots,7$ respectively for the upper bound, and the left endpoints for the lower bound on $f'$. For $z\ge4$ the harmonic sum is at most $\log(3/\tau)$ since $\lfloor z/2\rfloor\ge z/3$. These three strict inequalities are [checked with intervals](../experiments/xi/carries.py). If the smaller part is at most 2, $f-F\le0$ on that part, and monotonicity starting from zero at 2 proves (2). If both parts exceed 2, the carry integral is at most $(2-\tau)(1+c)<4c=h(2,2)$ and $h$ increases in each argument.

### Passing to ordinary primes

For a positive integer $B$ define

$$
\mathcal C(B)=\sum_p w(p/X)\,v_p(B)\log p ,
$$

where $v_p$ is the full exponent. This price adds under multiplication and increases under divisibility. For $p$ in the support, $p^2>2X$ eventually, so the exponent in $P_N$ is $NT(X/p)+O(1)$ uniformly. The prime number theorem gives

$$
\frac{\mathcal C(P_N)}{NX}\longrightarrow\int w(u)T(1/u)\,du
=2c^2-\frac14\log^2(4/3).
$$

Indeed with $l=\log(1/\tau)$, integration by parts gives $-\int_\tau^1 W(u)du/u^2+2\int_1^2 W(u)du/u^2=2c^2-(l-c)^2-(l-\log(3/2))^2/3$. Our $\tau$ minimizes the sum of the two squares with these weights.

**A stronger conclusion for continuous comparisons.** Suppose we approximate the tent by any finite nonnegative linear combination $G(u)$ of carries $\lfloor(a+b)/u\rfloor-\lfloor a/u\rfloor-\lfloor b/u\rfloor$. Here $a,b$ can be arbitrary positive reals. The unweighted integral of one carry is $h(a,b)$: integrate first with weight $u^{s-1}$ for $s>1$, obtaining $\zeta(s)((a+b)^s-a^s-b^s)/s$, then let $s\downarrow1$. By (2), $\int (w-1)G\le0$. Since $|w-1|\le1$,

$$
\int |T(1/u)-G(u)|\,du\ \ge\ \int(w-1)T(1/u)\,du
=2c^2-\tfrac14\log^2(4/3)-c .
$$

This exceeds **35.64% of the area of the tent**, even with unlimited terms and no requirement that the approximation stay above it. For a difference $G_+-G_-$ of two such combinations, add $\int G_-$ to the left to retain the inequality, since $w-1\ge-1$. Thus an approximation with vanishing error must remove at least that much area. This statement is exact and needs no information on primes. We now prove the integer assertion, which only assumes divisibility at the primes.

Fix an integer $D\ge2$. We prove for $B=\binom yb$, $1\le b\le y/2$, $y\le X^D$,

$$
\mathcal C(B)\le(1+o(1))\log B+O_D(X^{1-\sigma}\log^2 X),
\qquad \sigma=\frac{1}{20(D+1)2^D}. \tag{3}
$$

All errors are uniform in $y,b$. We give the larger-top details because using the prime number theorem separately at each discontinuity with a fixed relative error would leave a gap here.

**Bounded multiples of $X$.** At $y\le KX$ for fixed $K$, there is only the first power of each priced prime eventually. The prime number theorem and partial summation give

$$
\mathcal C(B)= X\big(F(y/X)-F((y-b)/X)-F(b/X)\big)+o_K(X).
$$

There are only $O_K(1)$ floor jumps on the support, and the prime number theorem error is uniform in their positions. By (2) and Stirling this is at most $\log B+o_K(X)$. This proves (3) whenever $b\ge\eta X$ here, for fixed $\eta>0$, since $\log B\ge b\log(y/b)\ge b\log2$.

**Small parts or moderate tops.** For $y\le X^{1.1}$ still only the first power occurs. A carry requires $y-b<kp\le y$ for some integer $k$ between $y/(4X)$ and $y/(\tau X)$. Each interval of possible primes has length at most $b/k$. On any interval of length $s$ in the band the sum of $\log p$ is $O(s+X^{0.7})$. Here is a short sieve proof.

Write $\mu$ for the Möbius function and $\varphi$ for Euler's totient. Enlarge to length $s\ge X^{0.7}$ if needed, take $R=\lfloor s^{1/8}\rfloor$ and $G_0=\sum_{l\le R}\mu(l)^2/\varphi(l)\ge\sum_{n\le R}1/n$ by grouping integers by their product of distinct prime factors. Choose $u_d$ by inversion of $\sum_{d\le R,\,l\mid d}u_d/d=\mu(l)/(\varphi(l)G_0)$ for $1\le l\le R$. Thus $u_1=1$, $|u_d|\le d$. Each prime in the band contributes 1 to $\sum_n(\sum_{d\mid n,\,d\le R}u_d)^2$ on the interval. Expanding and using $\gcd(d,e)=\sum_{l\mid d,\,l\mid e}\varphi(l)$ gives

$$
s\sum_{l\le R}\varphi(l)\left(\sum_{l\mid d,\,d\le R}u_d/d\right)^2+O(R^4)
=s/G_0+O(R^4)\ll s/\log X .
$$

This proves the prime bound after multiplying by $\log(2X)$. The sum of $1/k$ in the carry range is bounded. Therefore

$$
\mathcal C(B)\le C_0(b+X^{0.8})
$$

for a fixed $C_0$. When $b\le e^{-C_0}y$ the first term is paid by $\log B$. Otherwise $b> e^{-C_0}y$. For $y>KX$ take $K$ so large that $b\log2$ pays the entire $O(X)$ price of one copy of every prime in the band. For the remaining $y\le KX$ we can use the preceding case with $\eta=e^{-C_0}\tau$, since $y<\tau X$ supplies nothing.

**Large polynomial tops.** Suppose now $y>X^{1.1}$. There are at most $D+1$ possible powers per prime for large $X$, each contributing at most one. If $b\ge X$, $\log B\ge\log\binom yX\ge0.1X\log X$ pays the $O_D(X)$ price. Take $b<X$. A carry at $p^j$ requires

$$
\{y/p^j\}< b/p^j\le b/(\tau X)^j.
$$

Indeed when $b\ge p^j$ the first inequality is automatic, and otherwise it expresses the crossing of a multiple. For $j\ge2$ and $y/X^j<X^{0.1}$ the condition $y-b<kp^j\le y$ leaves $O_D(X^{0.1})$ intervals of length $O_D(1)$, by the derivative of $k t^j$ on the band.

For the other powers put $T_0=y/X^j\ge X^{0.1}$. Here is the integer estimate we use. In a **fixed** residue class modulo a fixed $Q$, the number of integers $m\in[\tau X,2X]$ with $\{y/m^j\}$ in an interval of length $\lambda$ is

$$
\lambda (2-\tau)X/Q + O_{D,Q}(X^{1-\sigma}\log X). \tag{4}
$$

To verify (4), take $H=\lfloor X^{1/(20(D+1))}\rfloor$. In the Erdős–Turán discrepancy inequality use frequencies $1\le h\le H$ and write $m=Qn+r$. Take $q=\lfloor\log_X T_0-0.1\rfloor$, so $0\le q\le D$. Difference the phase $hy/(Qn+r)^j$ successively with $q$ shifts $1\le d_i\le H$. By integrating the derivative of order $q+2$ on the shift box, the absolute second derivative of the resulting phase is comparable throughout the remaining interval to

$$
hT_0 d_1\cdots d_q/X^{q+2}.
$$

This is between constant multiples of $X^{-1.9}$ and $X^{-0.85}$. The classical van der Corput second derivative bound $O(X\sqrt{\lambda_0}+1/\sqrt{\lambda_0})$ at derivative size $\lambda_0$ gives $O_{D,Q}(X^{0.95})$. Undo the differences: if $E_i$ is the maximum absolute sum after $i$ shifts divided by $X$, the van der Corput inequality gives $E_i^2\ll H^{-1}+E_{i+1}$. This follows by averaging $H$ translates of the zero-extended sequence, applying Cauchy–Schwarz and expanding. Hence $E_0\ll_{D,Q}X^{-\sigma}$. The discrepancy bound costs $O(X/H+X E_0\sum_{h\le H}1/h)$, proving (4).

For $j\ge2$, even $Q=1$ now suffices: the main term is $O_D(1)$. For $j=1$ take a fixed product of small primes with $\varphi(Q)/Q<1/200$, possible by divergence of the prime reciprocal sum. All priced primes eventually lie in the coprime classes. Sum (4) there with length $\min(1,b/(\tau X))$. The priced main term is at most

$$
(1+c)\frac{\varphi(Q)}Q\frac{2-\tau}{\tau}\,b\log(2X)
<0.1 b\log X\le \log B
$$

eventually. All the errors, including the log weights, fit in (3). This proves the large-top assertion without an equidistribution assumption on primes.

Finally, even $N X^{\sigma/2}$ factors give a total **absolute** additive error $o(NX)$. The extra integer costs at most $1+c$ times its log in price. Apply (3) to the product and compare with $\mathcal C(P_N)$ to obtain (1).

## What the restrictions do

If we allow sufficiently many factors we can write every prime copy as $\binom p1$. If we allow arbitrarily large tops, a single $\binom{P_N}1$ works. These examples explain the restrictions without proving either threshold sharp. The argument also stops working when a denominator can remove prime factors: an upper bound for the price of a factor cannot be subtracted as an upper bound for the price of a quotient.

We pursued that last case separately. [Signed factorials](xi_lmm_signed.md) give an explicit multiple of $P_N$ whose relative overhead tends to zero, and a lower bound for the error of the continuous comparison used to construct it.
