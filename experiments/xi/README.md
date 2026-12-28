# How much data would reveal a misplaced zeta zero?

The Riemann hypothesis (RH) says that every nontrivial zero of the Riemann zeta function has real part exactly **½**. Our question is whether a small part of the arithmetic data could still expose even one exception.

**We have a reduction and finite checks. We have no independent proof of RH.** The mathematical arguments here are by hand. A [separate experiment](../../journal/xi_proof.md) replays an existing formal proof.

## What would settle it?

The [integer calculation](../../journal/xi_integers.md) produces a signed integer $J_k$ at each round $k$ starting at 4. There are two different targets:

| Goal | What the argument requires |
|---|---|
| Prove RH | Prove that for **every** proposed stopping point $K$ there is a round $k>K$ with $J_k\ge1$. |
| Disprove RH | Exhibit **one** round with $J_k\le0$ and verify the calculation and the implication from RH. |

There is no known winning round number for a positive run. If RH fails, our argument predicts that the numbers eventually stay negative, but it gives no universal deadline. Finding a bug in one of the derivations would invalidate the corresponding inference.

**A numerical cutoff: 23.** Using [four neighboring readings](../../journal/xi_locate.md), we get two integers $E$ and $V$. We can show that $22V$ eventually falls short of $E$. Proving that $23V$ beats $E$ at arbitrarily late rounds would prove RH. The ratio $E/V$ would tend to about $22.449$ under RH. In a model with a deliberately misplaced zero, it was near that value at round 95 and exceeded $10^{24}$ at 96.

**A bit budget.** A [product of least common multiples](../../journal/xi_lcm.md) fits in $N^3$ binary digits for every $N$ checked through 10,240. We [derived a bound on all four readings](../../journal/xi_bridge.md) from the bit budget and separately obtained a sufficient estimate from an external arithmetic theorem.

**Can factorials prove the bound?** In a [Lincoln Manifold Method pass](../../journal/xi_lmm_synth.md) we proved that a broad class of binomial products spends at least 35.64% too many bits. A signed factorial quotient removes the fixed percentage loss. We determined the best exponent for the continuous absolute error and the [actual extra bits of this quotient](../../journal/xi_lmm_mass.md). Both still depend on the unknown real parts of the zeros.

**How much signed cancellation is proved?** At each scale $X=N^2$ we can set aside $O(X^{0.216})$ oscillations and [bound the remaining absolute variation](../../journal/xi_frequencies.md) by $O_\epsilon(X^{1/2+\epsilon})$. For the actual quotient charge, $O(X^{0.117})$ oscillations suffice. [Changing the prime weights](../../journal/xi_perturb.md) can force a large error while preserving every Möbius sign and making the mean squared change as small as desired.

**How large can one oscillation be?** We [bound each possible zero contribution separately](../../journal/xi_twists.md). For the prime error the sum of their absolute sizes is at most $O_\epsilon(X^{1/2+\epsilon}K^{10})$, where $K$ measures how far the first $X^{1/10}$ Möbius steps travel at the selected frequencies, relative to square-root distance. One persistent frequency could still make $K$ grow as a power. The [bound we derive for the original coefficients](../../journal/xi_amplitudes.md) uses [classical exponential sum arguments](../../journal/xi_differences.md) and falls short of the required cancellation.

**What if we use the ordinary signs without turning the steps?** The [two- and three-list calculations](../../journal/xi_transfer.md) bound the prime error by the sizes of swings of the ordinary Möbius tally. At $X=16{,}384$ the three-list calculation recovers the error using 32 Möbius values, along with ordinary integer sums and integrals. Shortening the list raises the power on its cost.

**How long can losses last?** We can show [long winning streaks are guaranteed](../../journal/xi_gaps.md), even if we look only at the hundredth powers. If RH fails, equally long losing streaks must also recur. Counting both spare and excess bits gives a test on short blocks: proving it passes at arbitrarily large starting points would suffice.

**Adding the errors.** We [bounded the total absolute bit error](../../journal/xi_budget.md) for every ordinary block starting from 2 through $2^{64}$. We used a sieve at the small end and published estimates on primes and zeros for the rest. This is a finite result. The part controlling how the row entries round holds at every scale.

**How small can the table be?** At scale $2^k$, [three ranges of ordinary primes](../../journal/xi_bands.md) give a test with $2k+3$ signed counters. At $k=64$ the counters fit in 9,776 bytes. Collecting them would involve primes up to $2^{130}$. We constructed the tables through 9 and bounded the comparisons analytically through 64.

**What happens when groups merge?** In a [walk based on prime-factor parity](../../journal/xi_liouville.md), each step is $+1$ or $-1$. We [checked all 629,664 merges at round 9](../../journal/xi_merges.md). Using published short-interval estimates, we showed that just before the largest fractional drop among the late primes the score is asymptotic to three times its final value. The location of this drop depends on the unknown final score.

**How many misses in a row?** Choose [one merge near each square](../../journal/xi_directions.md). Count an increase or an empty prime window as a miss. Through $M=32{,}768$ we counted 44 misses. The [longest run](../../journal/xi_streaks.md) was 18. Proving that the longest run is at most $M^{0.99}$ at arbitrarily large $M$ would suffice for RH. We can bound it by a fixed fraction of $M$ eventually. The power saving remains open in this investigation.

**Can we skip the prime search?** Just check whether the tally of prime-factor signs stays within a prescribed distance of zero. The [short-block argument](../../journal/xi_windows.md) lets us sample at any fixed even power, including the 200th. The integer experiment checks the squares.

Round 95 is the last round covered by [our estimate](../../journal/xi_signs.md#what-a-verified-finite-height-buys) using Platt and Trudgian's published verification through height three trillion. We calculated the full integers through round 8, then [bounded the rounding errors](../../journal/xi_scale.md) to certify their signs directly through round 13. A round number tells you the size of our calculation. The height tells you how far up the complex plane the zeros were checked.

The [Clay Mathematics Institute rules](https://www.claymath.org/millennium-problems/rules/) require publication in a qualifying outlet, a wait of at least two years after publication, and general acceptance in the global mathematics community before CMI will consider a solution. CMI does not accept direct submissions. Its [23 December 2026 update](https://www.claymath.org/news/millennium-prize-problems-update-2/) discusses the announced proof and the work of understanding it. A successful computation or a repository release does not establish eligibility for the prize.

## What can be discarded?

* **Keep three signs.** In the [ordinary prime calculation](../../journal/xi_signs.md), the pattern **−, +, −** at arbitrarily late rounds is equivalent to RH. A planted quartet showed why the third sign matters.
* **Keep one prime in each block of 1, 3, 5, … primes.** If we use a size bound instead of the signs, [one representative per block](../../journal/xi_signs.md#keeping-only-the-square-indexed-primes) suffices. The finite check used 280 of the 78,498 primes through one million. The full cutoff grows quickly; finding the representatives can be expensive.
* **Use only integers and fractions.** The [integer recurrence](../../journal/xi_integers.md#the-exact-calculation) replaces a prime cutoff of $2^{210}$ at round 4 by 30 weighted terms. The integers themselves grow large. [A rounding control](../../journal/xi_integers.md#an-obstacle-to-reusing-rounded-coefficients) shows how a tiny change in one coefficient can create a false alarm.

## Run the experiments

From the repository root with `uv` installed:

```sh
uv run --no-project experiments/xi/signs.py
uv run --no-project experiments/xi/verify_signs.py
uv run --no-project experiments/xi/thin.py
```

The scripts pin `python-flint` in their headers. Compare with [the saved output](out-signs.txt), or run the [two-precision reproduction](../../journal/xi_integers.md#reproduce). These experiments are separate from the switch runtime and its tests.

| Question | Calculation | Output |
|---|---|---|
| [What can one surviving frequency contribute?](../../journal/xi_twists.md) | [twists.py](twists.py) | [short sums and planted zeros](out-twists.txt) |
| [How short can the Möbius list be?](../../journal/xi_transfer.md) | [transfer.py](transfer.py) | [pairs, triples and exact inversions](out-transfer.txt) |
| [Which frequencies can still matter?](../../journal/xi_frequencies.md) | [frequencies.py](frequencies.py) | [intervals and absolute errors](out-frequencies.txt) |
| [How sensitive is the cancellation?](../../journal/xi_perturb.md) | [perturb.py](perturb.py) | [altered weights and signs](out-perturb.txt) |
| [Can entries share prime factors?](../../journal/xi_lmm_reflect.md) | [carries.py](carries.py) | [exact multiples and constants](out-carries.txt) |
| [What if we can divide out factors?](../../journal/xi_lmm_signed.md) | [signed_carries.py](signed_carries.py) | [signed multiples and controls](out-signed-carries.txt) |
| [What does the quotient actually cost?](../../journal/xi_lmm_mass.md) | [mass.py](mass.py) | [both signs and multiple zeros](out-mass.txt) |
| [What limits a streak of misses?](../../journal/xi_streaks.md#checks-and-reproduction) | [streaks.cpp](streaks.cpp), [streaks.py](streaks.py) | [squares through 32,768²](out-streaks.txt) |
| [What can a short block detect?](../../journal/xi_windows.md#checks-and-reproduction) | [windows.py](windows.py) | [multiple poles and no rightmost pair](out-windows.txt) |
| [Which way does one merge go?](../../journal/xi_directions.md#checks-and-reproduction) | [directions.py](directions.py) | [counts and controls](out-directions.txt) |
| [Where is the largest late drop?](../../journal/xi_merges.md#how-we-checked-the-merges) | [merges.cpp](merges.cpp), [merges.py](merges.py) | [all merges through 9](out-merges.txt) |
| [Can the prime-factor signs reinforce each other?](../../journal/xi_liouville.md#checks-and-reproduction) | [liouville.py](liouville.py) | [group sums and controls](out-liouville.txt) |
| [Can we keep just a few signed sums?](../../journal/xi_bands.md#reproduce) | [bands.py](bands.py) | [integer tables and controls](out-bands.txt) |
| [How large is the total absolute error?](../../journal/xi_budget.md#reproduce) | [budget.py](budget.py) | [sieve and block bounds](out-budget.txt) |
| [How long can losses last?](../../journal/xi_gaps.md#reproduce) | [gaps.py](gaps.py) | [bit counts and models](out-gaps.txt) |
| [How often does the product fit?](../../journal/xi_lcm.md#checks-credit-and-reproduction) | [lcm.py](lcm.py) | [two products and four readings](out-lcm.txt) |
| [Why does 23 work as a cutoff?](../../journal/xi_locate.md#reproduce) | [locate.py](locate.py) | [four readings](out-locate.txt) |
| [How close is the scaled integer to one?](../../journal/xi_scale.md#reproduce) | [enclose.py](enclose.py), [scale.py](scale.py) | [direct](out-enclose.txt), [finite-height](out-scale.txt) |
| [Hankel matrices and planted zeros](../../journal/xi.md) | [check.py](check.py), [verify.py](verify.py) | [out.txt](out.txt) |
| [Moving the expansion point](../../journal/xi_primes.md) | [primes.py](primes.py) | [out-primes.txt](out-primes.txt) |
| [Direct positivity bounds and a failed shortcut](../../journal/xi_bounds.md) | [bounds.py](bounds.py) | [out-bounds.txt](out-bounds.txt) |
| [External proof replay and statement control](../../journal/xi_proof.md#reproduce-the-proof-check) | [replay.py](replay.py), separate downloads and Lean checkers | [out-replay.txt](out-replay.txt) |
