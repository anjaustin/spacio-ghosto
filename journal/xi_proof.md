# Trying to prove RH from the prime tables

**27 December 2026 · [Direct bounds](xi_bounds.md) · [Arithmetic test](xi_primes.md) · [Local proof check](../experiments/xi/replay.py) · [Checker output](../experiments/xi/out-replay.txt)**

**We checked an existing formal proof locally.** Two proof checkers accepted the shorter version of Levent Alpöge's proof with Claude, rewritten by Luke Sernau and collaborators. We also changed the required real part from $1/2$ to $1$ in a separate copy of the question. The first checker correctly rejected the match.

**Our independent attempt is incomplete.** We can prove that the prime tables work on a large space of weights, and show exactly how a shortcut can produce a false alarm. One bad direction outside the space would still defeat the test. The [direct argument](xi_bounds.md) explains this limitation.

**Where the two approaches meet.** Below is a way to finish the argument using two earlier results inside the formal proof. It needs very few Taylor coefficients in the limit. The arithmetic estimate that makes those coefficients small is the hardest part, and the credit for it belongs to the existing proof. Our deductions here are by hand.

**Next attempt:** [three signs from ordinary primes](xi_signs.md) and [one integer per round](xi_integers.md) avoid these two external inputs in the reduction. The required sign for infinitely many rounds remains unproved independently.

## From two arithmetic results to all the tables

An off-line zero would make some Taylor coefficients grow faster than the arithmetic estimate permits. Contributions from different zeros can cancel at a particular order. We move the expansion point far enough to expose the excess growth, then show that even a sparse list of orders contains some at which the contributions reinforce each other.

### Inputs from the checked solution

Use $Q=18480$, $\phi=\varphi(Q)=3840$, and primes $d\equiv9239\pmod Q$. Let $\chi_d$ be the Legendre symbol modulo $d$. For $\Lambda$ the von Mangoldt function, write

$$
\lambda_d(r)=\mathbf{1}_{r\equiv1\bmod Q}\Lambda(r)(1-\chi_d(r)),\qquad
R_d(x)=\sum_{r\le x}\lambda_d(r)(1/r-1/x)-\frac{\log x}{\phi}-C_d .
$$

The constant is chosen so $R_d(x)\to0$; see the [definitions in the pinned source](https://github.com/lsernau/grh-lean/blob/72fead102f663d5c7a407964a13dc0cf9d977207/grh/src/New/Reduction/Zeros/PrimeError.lean#L45-L67). We use these two results:

1. **A one-sided prime estimate.** For each such $d$ and each $\varepsilon>0$, eventually $R_d(x)\le x^{-1/2+\varepsilon}$. This is [New.eventually_primeRemainder_le_rpow](https://github.com/lsernau/grh-lean/blob/72fead102f663d5c7a407964a13dc0cf9d977207/grh/src/New/Reduction/OneSidedBound.lean#L200-L232). Its threshold can depend on both parameters.
2. **A choice of twist.** For each $\beta>1/2$ and finite $H>0$ we can choose one such $d$ so all $L(s,\psi\chi_d)$, for characters $\psi$ modulo $Q$, are nonzero on $\operatorname{Re}s\ge\beta,\ |\operatorname{Im}s|\le H$. This is [New.exists_entireL_quadTwist_ne_zero](https://github.com/lsernau/grh-lean/blob/72fead102f663d5c7a407964a13dc0cf9d977207/grh/src/Lib/Analytic/QuadraticTwist.lean#L796). The class 9239 is a unit modulo $Q$ and is 7 modulo 8. The twists are nonprincipal because $d$ is prime to $Q$.

These are inputs to the original [one-sided criterion](https://github.com/lsernau/grh-lean/blob/72fead102f663d5c7a407964a13dc0cf9d977207/grh/src/New/Reduction/Zeros/Criterion.lean) and [half-plane theorem](https://github.com/lsernau/grh-lean/blob/72fead102f663d5c7a407964a13dc0cf9d977207/grh/src/New/Reduction/OneSidedBound.lean#L239). The original argument uses Landau's theorem; see also [Banks, §§1 and 3](https://arxiv.org/html/2612.09198v1#S3). We use a Taylor coefficient argument in its place. Both named results occur as theorems in the solution export. Matching the mathematical descriptions above to their Lean statements is a human reading step.

### How few coefficients suffice?

For each fixed integer $a\ge2$ put

$$
B_m(d,a)=\frac1{(m-1)!}\int_1^\infty R_d(x)x^{-a}(\log x)^{m-1}\,dx,\qquad m\ge1 .
$$

For our deduction it suffices that, for each $d,a$,

$$
\limsup_{\substack{m\to\infty\\ m\in\mathcal S}}
\max(0,B_m(d,a))^{1/m}\ \le\ \frac1{a-1/2},
\qquad
\mathcal S=\bigcup_{j\ge1}\{j!,2j!,\ldots,j\,j!\}. \tag{1}
$$

Below $(J+1)!$ this uses at most $J(J+1)/2$ orders per center and twist. For example, only 55 of the first 39,916,799 orders occur. Each individual coefficient can be expensive. The condition involves infinitely many orders with no fixed stopping point.

Input 1 gives (1): increase a positive constant $K$ to cover the initial interval, so $R_d(x)\le K x^{-1/2+\varepsilon}$ everywhere for $0<\varepsilon<1/2$. Integration with $v=\log x$ gives $B_m\le K/(a-1/2-\varepsilon)^m$. Take $m$th roots of the positive parts and then send $\varepsilon$ to zero. This direction never needs a lower bound.

### Why an exception would violate (1)

For $\operatorname{Re}s>1$, character orthogonality and the Euler products give

$$
D_d(s)=\sum_{r\ge1}\lambda_d(r)r^{-s}
=\frac1\phi\sum_{\psi\bmod Q}
\left(\frac{L'}{L}(s,\psi\chi_d)-\frac{L'}{L}(s,\psi)\right).
$$

Integrating a single term from $r$ to infinity gives $r^{-s}/[s(s-1)]$. Thus

$$
F_d(s)=\int_1^\infty R_d(x)x^{-s}\,dx
=\frac{D_d(s)}{s(s-1)}-\frac1{\phi(s-1)^2}-\frac{C_d}{s-1}.
$$

This gives meromorphic continuation to $\operatorname{Re}s>0$. At 1 the singularity is removable: $D_d$ has residue $1/\phi$ there, and $C_d$ is the constant term of $D_d$ at 1 minus $1/\phi$. Equivalently $R_d(x)\to0$ implies $(s-1)F_d(s)\to0$ as real $s\downarrow1$. At the center $a$, differentiation under the absolutely convergent integral gives

$$
[z^{m-1}]F_d(a-z)=B_m(d,a).
$$

Suppose $\zeta(\rho)=0$ with $1/2<\operatorname{Re}\rho<1$. Choose $1/2<\beta<\operatorname{Re}\rho$. Choose an integer $a$ large enough that $|a-\rho|<a-\beta$; after squaring, this only requires $2a(\operatorname{Re}\rho-\beta)>|\rho|^2-\beta^2$. **Now** choose $d$ by input 2 with $H=a$. This protects the entire disk $|a-s|<a-\beta$ from twisted zeros.

The principal untwisted character contributes the zeta zero, since the finitely many omitted Euler factors are nonzero there. Every untwisted zero $\omega$ in this disk produces a simple pole of $F_d$ with residue

$$
A_\omega=\frac{N_\omega}{\phi\,\omega(1-\omega)},\qquad N_\omega>0
$$

where $N_\omega$ counts all untwisted multiplicities. There are no zeros for $\operatorname{Re}s\ge1$ by classical nonvanishing. Each residue has positive real part: for $\omega=b+it$, $\operatorname{Re}(\omega(1-\omega))=b(1-b)+t^2>0$.

Let $r$ be the distance to the nearest pole and $W$ the finite nonempty set of nearest poles. Choose $r'>r$ inside the disk with no further poles up to radius $r'$. Subtracting the nearest principal parts and applying Cauchy's estimate gives

$$
r^mB_m(d,a)=\sum_{\omega\in W}A_\omega
\left(\frac r{a-\omega}\right)^m+O((r/r')^m).
$$

All the factors in parentheses have modulus 1. They approach 1 simultaneously along a subsequence of $\mathcal S$. Indeed, write them as $e^{2\pi i\theta_\omega}$. For $h=|W|$ partition the unit $h$-cube into $\lfloor j^{1/h}\rfloor^h\le j$ equal boxes. Two of the $j+1$ vectors of fractional parts of $\ell\,j!\,(\theta_\omega)_{\omega\in W}$, $0\le\ell\le j$, lie in the same box. The difference gives an order $m$ in the $j$th block with every phase within $1/\lfloor j^{1/h}\rfloor$ turns of zero.

On this subsequence $r^m B_m$ tends to a strictly positive number, since the poles occur with their conjugates and all residues have positive real part. The left side of (1) is therefore at least $1/r>1/(a-1/2)$. Contradiction. The functional equation reflects any zero in the left half of the critical strip to the right. This proves RH from the two stated inputs.

For the [prime tables](xi_primes.md#the-error-cannot-manufacture-a-negative-direction) the consequence is quantitative. All transformed nodes are now real, so the exact quadratic form is a sum of real squares. The error estimate then gives

$$
c^\top M_kc\ \ge\ nE_k\|c\|_2^2\qquad(k\ge3).
$$

The dependency runs from the two external arithmetic results to RH and then to this bound. Using this last inequality as an independent proof of RH would count the same argument twice.

### Replacing the integrals by finite sums

Condition (1) still refers to the entire half-line. Here is a version with finite inputs at each order. It uses more arithmetic data than the original prime tables.

For order $m$ set $N=10^m$. In the expression for $F_d$ truncate $D_d$ to its Dirichlet series through $N$. We must also approximate $C_d$. Write $\psi_0$ for the principal character modulo $Q$. Expanding $D_d$ at 1 gives

$$
\phi C_d=\sum_{\psi\bmod Q}\frac{L'}L(1,\psi\chi_d)
-\sum_{\psi\ne\psi_0}\frac{L'}L(1,\psi)
-\gamma-\sum_{p\mid Q}\frac{\log p}{p-1}-1 ,
$$

where $\gamma$ is Euler's constant. This uses $L(s,\psi_0)=\zeta(s)\prod_{p\mid Q}(1-p^{-s})$. For each remaining character $\chi$, use the sums of $\chi(r)/r$ and $-\chi(r)\log r/r$ through $N$ for $L(1,\chi)$ and $L'(1,\chi)$. Use $\sum_{r\le N}1/r-\log N$ for $\gamma$. The characters are nonprincipal and have bounded partial sums at fixed $d$. Summation by parts and nonvanishing at 1 give an error $O_d(\log N/N)$ in $C_d$. Any zero denominator in these approximations occurs only at finitely many orders for that $d$; set the affected ratio to zero there.

Take $[z^{m-1}]$ of the resulting finite expression at $s=a-z$ to obtain $\widetilde B_m$. On $|z|=(a-1)/2$ we have $\operatorname{Re}s\ge3/2$, so the omitted part of $D_d$ is $O(\log N/\sqrt N)$ by absolute summation. Cauchy's estimate gives

$$
\limsup_{m\to\infty}|\widetilde B_m-B_m|^{1/m}
\le\frac{2}{(a-1)\sqrt{10}}<\frac1{a-1/2}\qquad(a\ge2).
$$

Thus (1) is unchanged with $\widetilde B_m$ in place of $B_m$: in either direction the positive part is bounded by the other positive part plus the absolute error. This reduces the remaining arithmetic target to an upper bound along sparse orders. It offers no practical speedup at large $m$ and does not establish the bound independently.

## What was checked locally

We used [Andrew Sutherland's published exports](https://math.mit.edu/~drew/shortgrh/#rerun) of the readable edition at [commit 72fead10](https://github.com/lsernau/grh-lean/tree/72fead102f663d5c7a407964a13dc0cf9d977207/grh). The proof terms were exported with Lean 4.35.0. We checked the file digests and ran **con-ron** and **con-leche** from Lean 4.37.0-rc2 in `--verified --compare` mode. They accepted 216,571 solution declarations and matched all five requested theorems in the 52,173-declaration challenge, including `riemannHypothesis : RiemannHypothesis`. The [Rust checker is a port of the Lean checker](https://github.com/leanprover/con-ron); they share a design.

The [challenge](https://github.com/lsernau/grh-lean/blob/72fead102f663d5c7a407964a13dc0cf9d977207/grh/Challenge.lean) contains placeholders by design. The [solution](https://github.com/lsernau/grh-lean/blob/72fead102f663d5c7a407964a13dc0cf9d977207/grh/src/Main.lean) supplies the proofs. Its only explicit axiom records are `propext`, `Quot.sound` and `Classical.choice`. We checked ten source and configuration files, including the two arithmetic inputs, against [Sutherland's source manifest](https://math.mit.edu/~drew/shortgrh/source-files.sha256). We inspected the exported conclusion and compared it with [Mathlib's definition](https://github.com/leanprover-community/mathlib4/blob/56a005855ea17e0b0958f73ec801ae140b0a1679/Mathlib/NumberTheory/LSeries/RiemannZeta.lean#L185-L186):

```lean
def RiemannHypothesis : Prop :=
  ∀ (s : ℂ) (_ : riemannZeta s = 0) (_ : ¬∃ n : ℕ, s = -2 * (n + 1)) (_ : s ≠ 1), s.re = 1 / 2
```

This excludes the negative even integers and the pole. [The same source](https://github.com/leanprover-community/mathlib4/blob/56a005855ea17e0b0958f73ec801ae140b0a1679/Mathlib/NumberTheory/LSeries/RiemannZeta.lean#L214-L218) identifies the function with the usual Dirichlet series for real part greater than 1. In the control, we replaced the right-hand side of the final equality by its numerator in the challenge alone. `con-ron` reported a mismatch specifically at `riemannHypothesis`.

This is a replay of published proof terms. We did not rebuild the exports from source, conduct a complete human review of the upstream argument, or formalize the derivations in this journal. The [Lean FRO and Mathlib statement](https://leanprover-community.github.io/blog/posts/riemann-hypothesis/) and [Clay's December update](https://www.claymath.org/news/millennium-prize-problems-update-2/) describe the verification and the work of understanding the proof.

## Reproduce the proof check

With `python3`, `zstd`, `curl`, and `con-ron` and `con-leche` from [Lean 4.37.0-rc2](https://github.com/leanprover/lean4/releases/tag/v4.37.0-rc2) on `PATH`, run from the repository root. The compressed exports total about 621 MB. Allow about 6 GB of disk space for the data and temporary copy.

```sh
mkdir -p build/xi-proof
curl -fSL https://math.mit.edu/~drew/shortgrh/challenge.ndjson.zst -o build/xi-proof/challenge.ndjson.zst
curl -fSL https://math.mit.edu/~drew/shortgrh/readable-solution.ndjson.zst -o build/xi-proof/readable-solution.ndjson.zst
zstd -d build/xi-proof/challenge.ndjson.zst build/xi-proof/readable-solution.ndjson.zst
python3 experiments/xi/replay.py build/xi-proof
```

Alternatively pass `--bin-dir /path/to/lean/bin` to the script. It checks the [pinned SHA-256 digests](https://math.mit.edu/~drew/shortgrh/exports.sha256) before comparison, runs the checkers sequentially and requires the altered challenge to fail with the expected diagnostic. The [saved output](../experiments/xi/out-replay.txt) omits timing and worker statistics. The large downloads stay out of the repository.
