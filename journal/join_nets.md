# Joining beyond a chain: a value read twice, two answers meeting, and a part that remembers

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The join](join.md) held for chains of gates: each gate fed once by the gate before. Its limits name what was left out. This tests three of them: a value read by more than one gate, two answers meeting at one gate, and a part that holds state.

## The claim

The same as for chains. **If each part does inside the whole what its own file says it does alone, the whole is proved by its parts**: its answers are the parts' functions composed, its exhaust is the parts' own exhausts each in its place and window, and its final switches are the parts' own.

## Part 1: nets of gates

A **net** of n gates over three input bits. Gate k works in ticks 12k to 12k + 11 on its own grid. Each of its two inputs is drawn, each choice as likely as another, from the three input bits and the taps of gates 0 to k - 1. A tap may be read by any number of gates, a gate may take both inputs from taps, and both from the same one. A join is made as in a chain: one link from the tap to each place where the gate's file puts a pulse for that input. Every gate that no gate reads gets a tap, and those taps are the net's answers.

5,000 nets drawn from a fixed generator at each of 2, 3, 4, 5 and 6 gates. For every case of every net that builds: each answer against the gates' functions composed; the whole exhaust against the one assembled from the gates' own exhausts alone; every switch ending as it started. Results are also given for the nets where a tap is read more than once, and where a gate takes both inputs from taps.

Every one-element change of the first 300 nets drawn at 2, 3 and 4 gates.

## Part 2: a part that remembers

The memories are the two four-key files, lesson4 and query4 (24 ticks, 16 starts, input bits w and r). Each puts a pulse for a 1 in one place and for a 0 in another, so a value that feeds it needs both: a gate F and a gate F' whose answer is always the opposite. Among the sixteen gate files there are 24 such ordered pairs. query4 answers on either of two taps.

* **Into.** F and F' in ticks 0 to 11, each on its own grid, both on input bits 0 and 1. The memory in ticks 12 to 35. One of its inputs (w or r) is fed by links: from F's tap to where the file puts the pulse for 1, from the tap of F' to where it puts the pulse for 0. Its other input is input bit 2. All 24 pairs, either input, both memories: 96 wholes of 128 cases.
* **Out of.** query4 in ticks 0 to 23 and a gate X in ticks 24 to 35. One of query4's taps feeds X's first input and the other its second, either way round. X's tap is the answer. All 16 gates, both ways: 32 wholes of 64 cases.
* **Through.** Into query4 and out of it: F and F', query4, X, in 48 ticks. All 1,536 wholes of 128 cases.

For every case: the answers against the parts' functions composed (the memory's function is its own file's table of start and input); the whole exhaust against the one assembled from each part's exhaust alone; the final switches against each part's own.

Every one-element change of all 96 wholes into, all 32 out of, and the first 20 drawn through.

## A control before any of it

The tool that builds nets replaces the one that built chains. Before any new run it must give, for chains, the recorded soundness lines for 1, 2 and 3 gates and the recorded fault output for one gate, byte for byte.

## Predictions

1. **Nets of gates are sound.** In every net that builds, every case has the composed answers, the assembled exhaust and the starting switches. *Firm.*
2. **Joins with a memory are sound**, into, out of and through: every case has the composed answer, the assembled exhaust and the parts' own final switches. *Firm.*
3. **At least half the nets build** at every size. *Weak.*
4. **No answer escapes in nets of gates.** *Weak.*
5. **No answer escapes in joins with a memory.** *Weak:* query4 alone has none, but here the value that drives it has no tap, and its answer is read only through a gate.
6. **Escapes a gate stay where they were.** At 2, 3 and 4 gates the mean number of escapes for each gate of a net is between 0.25 and 0.50. Chains gave 0.369 to 0.376. *Weak.*
7. **A whole with a memory has no more than twice its parts' escapes.** For each of the three shapes, the mean number of escapes of a whole is at most twice the mean, over the same wholes, of its parts' own escapes alone added together. *Weak.*

## Decision rules

* If 1 and 4 hold, the join rule stands for nets of gates under one-element changes. If 2 and 5 hold, it stands for a whole with one memory in it.
* If 1 or 2 fails, the parts do not behave in that shape as they do alone, and nothing is carried there.
* **The rule that ends the line:** if answer escapes appear in nets or in wholes with a memory, where chains had none, a proof of the parts carries along a line and no further.

---

# Results

Frozen text above: SHA-256 `83dbc916bbc3ca2c5d56e48919ad149ab7e1a4b8d27bbc3f361e06da5e31f608`, taken before the tool was changed.

Run on 22 December 2026 with `open join` in [open.c](../experiments/exhaust/open.c). Outputs: [out-nets-sound.txt](../experiments/exhaust/out-nets-sound.txt), [out-nets-faults.txt](../experiments/exhaust/out-nets-faults.txt), [out-nets-escapes.txt](../experiments/exhaust/out-nets-escapes.txt), [out-nets-negative.txt](../experiments/exhaust/out-nets-negative.txt). Every soundness run was made on NEON and on the scalar backend with identical output. The fault runs were made on NEON; one shard of each of nets of 2 and 4 gates, into, out of and through (100 wholes) was repeated on scalar with identical output.

## The control

The new builder gave the recorded soundness lines for chains of 1, 2 and 3 gates, the recorded fault output for one gate, and the first tenth of the recorded fault output for two gates, byte for byte. **Held.**

## Predictions

| | Prediction | Result |
|---|---|---|
| 1 | Nets of gates are sound | **Held.** 195,072 cases of 24,384 nets: every one has the composed answers, the assembled exhaust and the starting switches. |
| 2 | Joins with a memory are sound | **Held.** 210,944 cases of 1,664 wholes, into, out of and through. |
| 3 | At least half the nets build | **Held.** The fewest is 4,656 of 5,000, at six gates. |
| 4 | No answer escapes in nets of gates | **Held.** 0 of 2,935,192 changes that alter an outcome. |
| 5 | No answer escapes in joins with a memory | **Held.** 0 of 6,765,934 changes that alter an outcome. |
| 6 | Escapes a gate between 0.25 and 0.50 | **Held.** 0.367, 0.378 and 0.349 at 2, 3 and 4 gates. |
| 7 | A whole with a memory has at most twice its parts' escapes | **Failed.** Into: 13.417 against 9.833 for the parts. Out of: 4.563 against 4.375. Through: 12.150 against 4.650, which is 2.61 times. |

By the decision rules: 1 and 4 hold, so **the join rule stands for nets of gates**; 2 and 5 hold, so **it stands for a whole with one memory in it**, both under one-element changes. The rule that ends the line is not met.

## Part 1: nets of gates

| Gates | Nets | Built | Cases | Composed answers | Assembled exhaust | Starting switches | With a tap read twice, built | With two taps meeting, built |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 2 | 5,000 | 5,000 | 40,000 | 40,000 | 40,000 | 40,000 | 321 | 321 |
| 3 | 5,000 | 4,979 | 39,832 | 39,832 | 39,832 | 39,832 | 1,273 | 1,066 |
| 4 | 5,000 | 4,923 | 39,384 | 39,384 | 39,384 | 39,384 | 2,499 | 2,012 |
| 5 | 5,000 | 4,826 | 38,608 | 38,608 | 38,608 | 38,608 | 3,487 | 2,955 |
| 6 | 5,000 | 4,656 | 37,248 | 37,248 | 37,248 | 37,248 | 4,075 | 3,600 |

Every case of the nets with a tap read twice and of those with two taps meeting matches as well; the counts for each are in the output. At two gates the two kinds are the same nets: the one way to read a tap twice is for the second gate to take both inputs from the first.

| Nets | Wholes | Changes tried | That run | Outcome and exhaust both change | Escapes | Answer escapes | Exhaust only | Neither | Escapes a net | Escapes a gate |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 2 gates | 300 | 1,858,907 | 886,828 | 255,888 | 220 | 0 | 22,404 | 608,316 | 0.733 | 0.367 |
| 3 gates | 299 | 9,001,282 | 4,327,659 | 845,670 | 339 | 0 | 56,207 | 3,425,443 | 1.134 | 0.378 |
| 4 gates | 294 | 26,023,246 | 12,618,585 | 1,832,664 | 411 | 0 | 98,010 | 10,687,500 | 1.398 | 0.349 |
| 4 gates, a tap read twice | 165 | 14,491,364 | 7,018,557 | 1,023,879 | 238 | 0 | 54,196 | 5,940,244 | 1.442 | 0.361 |
| 4 gates, two taps meeting | 126 | 11,043,033 | 5,341,686 | 765,494 | 183 | 0 | 42,610 | 4,533,399 | 1.452 | 0.363 |
| 4 gates, neither | 112 | 10,122,433 | 4,916,430 | 717,598 | 154 | 0 | 38,133 | 4,160,545 | 1.375 | 0.344 |

Of the 300 nets drawn, 1 at three gates and 6 at four did not build. Nets are counted as drawn; whether any two drawn are the same net was not checked. Every escape leaves a switch changed and no answer. By kind: 2 gates: 200 move-pulse, 20 move-delivery; 3 gates: 269 move-pulse, 70 move-delivery; 4 gates: 293 move-pulse, 118 move-delivery. No net has more than 5.

Added together, the gates' own escapes alone are 220, 335 and 413 for the same nets; the nets have 220, 339 and 411.

## Part 2: a part that remembers

| Shape | Wholes | Built | Cases | Composed answers | Assembled exhaust | Parts' own final switches |
|---|---:|---:|---:|---:|---:|---:|
| Into lesson4 | 48 | 48 | 6,144 | 6,144 | 6,144 | 6,144 |
| Into query4 | 48 | 48 | 6,144 | 6,144 | 6,144 | 6,144 |
| Out of query4 | 32 | 32 | 2,048 | 2,048 | 2,048 | 2,048 |
| Through query4 | 1,536 | 1,536 | 196,608 | 196,608 | 196,608 | 196,608 |

| Shape | Wholes | Changes tried | That run | Outcome and exhaust both change | Escapes | Answer escapes | Exhaust only | Neither | Escapes a whole | Parts' own escapes a whole |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Into lesson4 | 48 | 29,393,552 | 7,751,976 | 1,799,536 | 784 | 0 | 16,160 | 5,935,496 | 16.333 | 15.333 |
| Into query4 | 48 | 29,108,048 | 7,890,280 | 1,798,548 | 504 | 0 | 20,540 | 6,070,688 | 10.500 | 4.333 |
| Into, both | 96 | 58,501,600 | 15,642,256 | 3,598,084 | 1,288 | 0 | 36,700 | 12,006,184 | 13.417 | 9.833 |
| Out of query4 | 32 | 17,334,156 | 4,590,485 | 1,626,205 | 146 | 0 | 20,690 | 2,943,444 | 4.563 | 4.375 |
| Through query4 | 20 | 24,146,641 | 7,199,239 | 1,539,968 | 243 | 0 | 17,584 | 5,641,444 | 12.150 | 4.650 |

The parts' own escapes are those of each file alone: 15 for lesson4 and 4 for query4 ([open](exhaust_open.md)), and 0 or 1 for each gate (chains of one gate in [join](join.md)). The 20 wholes drawn through are 20 different wholes.

Every escape leaves a switch changed and no answer. By kind: into: 448 move-delivery, 768 add-link, 40 move-pulse, 32 move-source; out of: 82 move-delivery, 64 add-link; through: 47 move-delivery, 172 add-link, 11 move-pulse, 13 move-source. The most in one whole is 32 into, 6 out of and 33 through.

**Where the escapes are** (read from the recorded escapes after the run; not predicted). By the part the changed or added element delivers to:

| Shape | Added link, memory to memory | Moved delivery, to the memory | Moved source, to the memory | Moved pulse, to the memory | To a gate |
|---|---:|---:|---:|---:|---:|
| Into | 768 | 448 | 32 | 8 | 32 |
| Out of | 64 | 64 | 0 | 0 | 18 |
| Through | 172 | 36 | 13 | 4 | 18 |

No escape is an added link that crosses from one part to another.

## A check that the check can fail

Made after the run and not predicted. The tool was built once more with one line changed, so that a value read from a tap is taken as its opposite when the reference is assembled. Then, of 39,384 cases of nets of four gates, 20,166 have the composed answers and 10,544 the assembled exhaust; into, 0 of 12,288 have the assembled exhaust; out of, 512 of 2,048; through, 0 of 196,608; chains of three gates, 65,536 of 262,144. The comparison is not one that passes whatever it is given.

## What this shows

* **A part does in a net, and beside a memory, what its file says it does alone**, in every case tried: answers, every exit, every final switch. A tap read by several gates, two taps meeting at one gate, a memory fed by a value and its opposite, and a memory's answer read by a gate all leave that unchanged.
* **Checked against the reference assembled from the parts, no one-element change gives a wrong answer unseen**: 0 of 9,701,126 changes that alter an outcome, with no tap on any value between parts.
* **In nets of gates the escapes are the gates' own**: 0.349 to 0.378 a gate, and the totals are within 4 of the gates' own added together.
* **With a memory, the whole has more escapes than its parts**, 2.61 times through query4. They are not at the joins. They are added links inside the memory and deliveries moved within it, each leaving a switch of the memory wrong with no exit moved and no answer changed.

## Limits

* A wrong switch in a memory is a wrong stored state. No answer is wrong in the operation where it happens, and nothing here ran a second operation on it. [What happens after](exhaust_clear.md) was measured for the memories alone, not for these wholes.
* Why a memory inside a longer whole has more such escapes than alone was not measured. The whole runs 12 or 24 ticks longer than the memory's own file, and no cause is claimed.
* One memory in a whole, four keys, one operation. Gates that feed a memory are the six that have an opposite among the sixteen: constants, one input, or its inverse.
* No loop: no part reads a later part. Every part still has its own window; no two joined parts work in the same ticks.
* Every part's exhaust is read. One-element changes only; four gates at most for faults in nets.
* The whole is still run on every case here, to check the claim. Nothing was built that is too large to run.
