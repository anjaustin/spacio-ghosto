# Joining cells: does a proof of the parts carry to the whole

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The benchmark](bench_gaps.md) left one need that decides: a cell larger than eight keys. A cell is proved by listing every case, and the cases of a whole multiply. A larger cell that can still be proved has to be made of proved parts, with a rule that carries the proof across the join. This tests such a rule on the smallest thing it can be tested on.

## The join

A **chain** of n gates, each one of the sixteen gate files, each on its own grid. Gate k works in ticks 12k to 12k + 11. Gate 0 takes the first two input bits. Each later gate takes the answer of the gate before it on one of its inputs, and a fresh input bit on the other. The join is made of links: from the tap of the gate before, one link to each place where the gate's own file puts a pulse for that input. Only the last gate's tap is the chain's answer. No tap is put on the gates between.

## The claim

**If each gate does inside the chain what its own file says it does alone, the chain is proved by its parts.** The chain's answer is then the gates' functions one after another, and its exhaust is the gates' own exhausts, each in its window. Proving n gates takes 4n cases. Running the chain takes 2^(n+1).

## Part 1: is the join sound

Every chain of 1, 2 and 3 gates, and 5,000 drawn from a fixed generator at each of 4, 5 and 6. For every case of every chain that builds:

* the answer against the gates' functions applied in turn;
* the whole exhaust against the one assembled from the gates' own exhausts, each run alone for as many ticks as remain, moved to its grid and window;
* that every switch ends as it started.

## Part 2: do faults in the whole escape

Every one-element change (delete, move a pulse, move a link's source or delivery, add a pulse, add a link) of: all 16 chains of one gate, all 512 of two, and the first 300 drawn of three and of four. A change **escapes** if it alters an answer or a final switch on some case and leaves the whole exhaust the same on every case; it is an **answer escape** if it alters an answer.

## Predictions

1. **The join is sound.** In every chain that builds, every case has the composed answer, the assembled exhaust and the starting switches. *Firm.*
2. **Most chains build.** At every length at least nine chains in ten build. *Weak.*
3. **No answer escapes.** At no length does a one-element change alter the chain's answer and keep its exhaust. *Weak:* it held for 494,496 changes of other cells, and here the values between gates have no tap.
4. **Escapes grow no faster than the parts.** The mean number of escapes per chain at four gates is at most twice the mean at two. *Weak.*

## Decision rules

* If 1 and 3 hold, the join rule stands for chains of gates under one-element changes: a proof of the parts carries, and a whole checked against the exhaust assembled from its parts lets no wrong answer through.
* If 1 fails, the parts do not behave in the whole as they do alone, and nothing is carried.
* **The rule that ends the line:** if answer escapes appear and their number per chain grows from two gates to four, proofs do not carry.

---

# Results

Frozen text above: SHA-256 `c32b8b381025a18e5d9edb1b027548582d9d8a09f00cc6b98715ee1c1c62e611`, taken before the tool was built.

Run on 22 December 2026 with `open join` in [open.c](../experiments/exhaust/open.c). Outputs: [out-join-sound.txt](../experiments/exhaust/out-join-sound.txt), [out-join-faults.txt](../experiments/exhaust/out-join-faults.txt), [out-join-escapes.txt](../experiments/exhaust/out-join-escapes.txt). Part 1 was run on NEON and on the scalar backend with identical output at every length. Part 2 was run on NEON; the chains of one gate and one tenth of the chains of two were repeated on scalar with identical output.

## Predictions

| | Prediction | Result |
|---|---|---|
| 1 | The join is sound | **Held.** 1,368,000 cases of 31,755 chains: every one has the composed answer, the assembled exhaust and the starting switches. |
| 2 | At least nine chains in ten build | **Held.** All to four gates; 4,972 of 5,000 at five and 4,871 at six. |
| 3 | No answer escapes | **Held.** 0 at every length, of 3,206,402 changes that alter an outcome. |
| 4 | Escapes grow no faster than the parts | **Held.** 0.746 a chain at two gates, 1.477 at four: 1.98 times. |

By the decision rules: 1 and 3 hold, so **the join rule stands for chains of gates under one-element changes.** The rule that ends the line is not met.

## Part 1: the join

| Gates | Chains | Built | Cases | Composed answer | Assembled exhaust | Starting switches | Cases to prove the parts | Cases of the whole |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 16 | 16 | 64 | 64 | 64 | 64 | 4 | 4 |
| 2 | 512 | 512 | 4,096 | 4,096 | 4,096 | 4,096 | 8 | 8 |
| 3 | 16,384 | 16,384 | 262,144 | 262,144 | 262,144 | 262,144 | 12 | 16 |
| 4 | 5,000 | 5,000 | 160,000 | 160,000 | 160,000 | 160,000 | 16 | 32 |
| 5 | 5,000 | 4,972 | 318,208 | 318,208 | 318,208 | 318,208 | 20 | 64 |
| 6 | 5,000 | 4,871 | 623,488 | 623,488 | 623,488 | 623,488 | 24 | 128 |

The chains that did not build at five and six gates were refused by the limits of a cell file or by the runtime; which was not recorded.

## Part 2: faults in the whole

| Gates | Chains | Changes tried | That run | Outcome and exhaust both change | Escapes | Answer escapes | Exhaust only | Neither | Escapes a chain | Escapes a gate |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 16 | 7,294 | 3,502 | 1,977 | 6 | 0 | 222 | 1,297 | 0.375 | 0.375 |
| 2 | 512 | 3,181,824 | 1,522,479 | 448,585 | 382 | 0 | 41,664 | 1,031,848 | 0.746 | 0.373 |
| 3 | 297 | 8,751,542 | 4,211,106 | 831,587 | 335 | 0 | 63,064 | 3,316,120 | 1.128 | 0.376 |
| 4 | 300 | 27,126,083 | 13,105,204 | 1,923,087 | 443 | 0 | 119,771 | 11,061,903 | 1.477 | 0.369 |

At three gates 300 chains were drawn and 297 are distinct; a chain drawn twice is counted once.

Every escape leaves a switch changed and no answer. By kind: 1 gate: 6 move-pulse; 2 gates: 298 move-pulse, 84 move-delivery; 3 gates: 233 move-pulse, 102 move-delivery; 4 gates: 305 move-pulse, 138 move-delivery. No chain has more than 4.

## What this shows

* **A gate does in a chain what its file says it does alone**, in every case tried: the answer, every exit, every switch. So the reference for a chain can be assembled from its parts' files without running the chain.
* **Checked against that assembled reference, no one-element change gives a wrong answer unseen**, to four gates, with no tap between the gates.
* **Escapes stay at 0.369 to 0.376 a gate** at every length. They are wrong switches left behind, as in a single gate.
* **The cost of proving grows with the parts.** Six gates are proved by 24 cases of their files; the chain has 128.

## Limits

* Chains only: one line of gates, each feeding the next once. No fan-out, no two answers meeting at one gate, no loop.
* Gates only. They hold no state between operations: every switch ends as it started. A part with memory was not joined.
* Every part's exhaust is read. [A hidden part's exhaust](exhaust_verify.md) lets wrong answers through, and that is not changed by this.
* One-element changes; four gates at most for faults, six for soundness.
* The whole is still run on every case here, to check the claim. Nothing was built that is too large to run.
