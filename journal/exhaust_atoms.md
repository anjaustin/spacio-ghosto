# From the atom up: what the exhaust fixes, in the substrate and in the cells

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Two questions are open after [the ratio](exhaust_ratio.md).

* **Substrate or construction.** The exhaust fixes the answer in all 19 cells, and all 19 were built. Nothing measured says whether that comes from the rule or from how those cells were made.
* **The observer who holds the start.** The observer of the last experiment knew the inputs and not the start, and use did not help them. The one who holds the start was not run over sessions.

## Words

A **probe** is one site on one tick: is there a pulse there. A declared tap is one probe. A probe **varies** if it differs between two cases of a cell. The exhaust **fixes** a probe if every two cases with the same exhaust agree on it; it fixes it **knowing the input** if every two cases with the same input and the same exhaust agree. A **flip** is one site: does its switch end different from how it started.

## Part 1: the atom, bare grids

Every grid of 1 to 3 sites wide and 1 to 3 high, with no links. Every non-empty set of sites driven on tick 0 that the runtime accepts, every one of the 2^sites starts, 7 ticks at most. For each driven set: which varying probes and flips the exhaust fixes.

## Part 2: the built cells, every probe

All 19 cells, every site on every tick, over the declared cases: how many probes vary, how many the exhaust fixes, how many knowing the input; the same for flips.

## Part 3: random cells

The four-key query and the eight-key query with every link replaced by a random one: tick uniform from 0 to ticks - 2, site uniform, later tick uniform above the tick, destination uniform, from a fixed generator. Grids, pulses, inputs, starts and ticks are kept. A draw that does not build, or does not run every declared case, is counted and drawn again, until 1,000 cells of each are accepted. For each: the number of distinct exhausts, and the share of varying probes the exhaust fixes knowing the input.

## Part 4: the observer who holds the start

The sessions of the last experiment, same cells, same changes, 1 to 4 operations, with an observer who knows the start as well as every input, and so follows one state.

## Predictions

1. **Control.** In Part 2 the exhaust fixes every declared tap of all 19 cells. *Firm.*
2. **A line is transparent.** In a grid one site wide or one site high, the exhaust fixes every varying probe. *Firm.*
3. **A plane is not.** In every grid at least two wide and two high, some driven set has a varying probe the exhaust does not fix. *Firm:* two paths from a corner reach the opposite corner on the same tick.
4. **Mostly not.** In the 3 by 3 grid the exhaust fixes fewer than half of the varying probes, counted over driven sets. *Weak.*
5. **The built cells do not show everything either.** In each of the three memory cells some varying probe is not fixed by the exhaust knowing the input. *Weak.*
6. **Built beats random.** For both scaffolds, the median random cell has a smaller share of varying probes fixed, knowing the input, than the built cell. *Weak.*
7. **Control for Part 4.** With the start held, no session is accepted with a wrong answer, at any length. *Firm:* the accepted exhaust is the one the correct cell shows from the state held, and the exhaust fixes the answer.
8. **A wrong state does not last.** With the start held, the share of sessions accepted with a wrong state falls by at least half with each added operation, in each query. *Weak.*
9. **But some do.** In each memory cell some change still has an accepted session with a wrong state at four operations. *Weak.*

## Decision rules

* If 3 and 6 hold, that the exhaust fixes the answer is **construction**: the rule gives the direction of an exit and no more, and a cell fixes its answer by where its taps and links are put.
* If the random cells fix as large a share as the built ones, it is **substrate**.
* If 7 fails, the instrument is wrong and Part 4 is not reported.

---

# Results

Frozen text above: SHA-256 `8fae07eb3c82c75f41a0a3d27d0b8d92dc25770b10a549e899c4519dd26e7d7b`, taken before the tool was written.

Run on 22 December 2026 with `open probes`, `open random`, `open bare` and `open concert ... held` in [open.c](../experiments/exhaust/open.c). Outputs: [out-atoms-bare.txt](../experiments/exhaust/out-atoms-bare.txt), [out-atoms-probes.txt](../experiments/exhaust/out-atoms-probes.txt), [out-atoms-random.txt](../experiments/exhaust/out-atoms-random.txt), [out-atoms-held.txt](../experiments/exhaust/out-atoms-held.txt). Parts 1, 2 and 3 were run on NEON and on the scalar backend with identical output. Part 4 on the scalar backend agrees for one copy of the lesson and of the four-key query; the two-copy cells and the eight-key query were run on NEON only.

## A departure from the frozen procedure

Part 3 as frozen could not be run. The runtime lets a link deliver only to an open port, once a tick, so a cell with every link drawn freely is refused nearly always: the first 3,000 draws were all refused. As run, **each link the runtime refuses is drawn again by itself**, and a cell is drawn again only if it then fails a declared case. 78,859 links were redrawn and 2,249 cells refused for the four-key scaffold, 250,551 and 4,175 for the eight-key. The random cells are therefore random among cells the runtime accepts, link by link, which is not the same distribution as the frozen one.

## Predictions

| | Prediction | Result |
|---|---|---|
| 1 | Control: every declared tap fixed | **Held.** 22 of 22. |
| 2 | A line is transparent | **Held.** |
| 3 | A plane is not | **Held**, in all four grids at least two by two. |
| 4 | The 3 by 3 grid fixes fewer than half | **Held.** 96 of 312. |
| 5 | Each memory cell has a probe the exhaust does not fix | **Failed.** The lesson has none: 148 of 148 fixed. |
| 6 | Built beats random | **Failed.** The median random cell fixes 81.8% and 80.2%; the built cells 77.5% and 76.9%. |
| 7 | Control: no wrong answer accepted with the start held | **Held.** 0 in every cell at every length. |
| 8 | A wrong state's share halves with each operation | **Failed**, narrowly: it falls to about 0.55 of itself from the second operation on. |
| 9 | Some change keeps an accepted wrong state at four operations | **Held.** 2,295, 1,066 and 3,204 changes. |

By the decision rules: prediction 6 failed, so the reading "construction" is not supported; the random cells fix as large a share as the built ones, which is the frozen condition for **substrate**. Prediction 3 still stands beside it: the substrate fixes most of what happens inside, and does not fix all of it.

## Part 1: bare grids

| Grid | Driven sets accepted | Refused | Sets with every varying probe fixed | Varying probes | Fixed | Varying flips | Fixed |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1 by 1 | 1 | 0 | 1 | 0 | 0 | 0 | 0 |
| 1 by 2 | 3 | 0 | 3 | 2 | 2 | 2 | 2 |
| 1 by 3 | 7 | 0 | 7 | 12 | 12 | 10 | 10 |
| 2 by 1 | 3 | 0 | 3 | 2 | 2 | 2 | 2 |
| 2 by 2 | 7 | 8 | 3 | 18 | 10 | 15 | 7 |
| 2 by 3 | 15 | 48 | 3 | 80 | 32 | 57 | 17 |
| 3 by 1 | 7 | 0 | 7 | 12 | 12 | 10 | 10 |
| 3 by 2 | 15 | 48 | 3 | 80 | 32 | 57 | 17 |
| 3 by 3 | 31 | 480 | 3 | 312 | 96 | 199 | 35 |

A set is refused when it drives a site that is not an open port. Probes and flips are counted over the accepted sets.

## Part 2: the built cells

| Cell | Cases | Exhausts | Varying probes | Fixed | Fixed knowing the input | Varying flips | Fixed | Taps | Fixed |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Sixteen gates, summed | 64 | 36 | 63 | 63 | 63 | 0 | 0 | 16 | 16 |
| Four-key lesson | 64 | 64 | 148 | 148 | 148 | 4 | 4 | 0 | 0 |
| Four-key query | 64 | 44 | 142 | 110 | 110 | 0 | 0 | 2 | 2 |
| Eight-key query | 2,048 | 1,344 | 295 | 227 | 227 | 0 | 0 | 4 | 4 |

In every gate and in the lesson the exhaust fixes every probe that varies: the whole history of pulses, not the answer alone. In the queries it fixes 110 of 142 and 227 of 295. No flip varies in a gate or a query.

## Part 3: random cells

1,000 cells for each scaffold. Least, lower quartile, median, upper quartile, most:

| | Four-key scaffold | Eight-key scaffold |
|---|---|---|
| Distinct exhausts | 36, 40, 48, 50, 64 | 210, 288, 336, 432, 1024 |
| The built cell | 44 | 1,344 |
| Varying probes | 50, 56, 61, 67, 99 | 75, 85, 92, 99, 138 |
| The built cell | 142 | 295 |
| Share fixed, percent | 63, 71.9, 81.8, 87.5, 100 | 61, 74.4, 80.2, 84.5, 100 |
| The built cell | 77.5 | 76.9 |
| Random cells with a larger share than the built | 617 | 653 |
| Random cells with every varying probe fixed | 71 | 6 |

Summed over the random cells the exhaust fixes 51,177 of 62,324 varying probes and 74,970 of 93,254, and exactly as many knowing the input. In no cell, random or built, does knowing the input fix a probe that the exhaust alone does not.

## Part 4: the observer who holds the start

Sessions accepted with a wrong state. None is accepted with a wrong answer.

**Four-key query** (18,728 changes)

| Operations | Sessions | Accepted, wrong state | In 10,000 | Changes with one |
|---:|---:|---:|---:|---:|
| 1 | 1,198,592 | 11,974 | 99.9 | 1,639 |
| 2 | 4,794,368 | 16,810 | 35.1 | 1,095 |
| 3 | 19,177,472 | 37,281 | 19.4 | 1,066 |
| 4 | 76,709,888 | 82,019 | 10.7 | 1,066 |

**Two copies of it** (74,254 changes)

| Operations | Sessions | Accepted, wrong state | In 10,000 | Changes with one |
|---:|---:|---:|---:|---:|
| 1 | 76,036,096 | 730,048 | 96.0 | 6,678 |
| 2 | 304,144,384 | 1,018,400 | 33.5 | 4,496 |
| 3 | 1,216,577,536 | 2,266,176 | 18.6 | 4,370 |
| 4 | 4,866,310,144 | 5,000,544 | 10.3 | 4,370 |

**Eight-key query** (66,996 changes)

| Operations | Sessions | Accepted, wrong state | In 10,000 | Changes with one |
|---:|---:|---:|---:|---:|
| 1 | 137,207,808 | 749,440 | 54.6 | 5,204 |
| 2 | 1,097,662,464 | 1,827,472 | 16.6 | 3,204 |
| 3 | 8,781,299,712 | 8,087,232 | 9.2 | 3,204 |
| 4 | 70,250,397,696 | 36,468,848 | 5.2 | 3,204 |

**Four-key lesson** (18,989 changes)

| Operations | Sessions | Accepted, wrong state | In 10,000 | Changes with one |
|---:|---:|---:|---:|---:|
| 1 | 1,215,296 | 12,996 | 106.9 | 2,477 |
| 2 | 4,861,184 | 33,275 | 68.5 | 2,330 |
| 3 | 19,444,736 | 91,605 | 47.1 | 2,295 |
| 4 | 77,778,944 | 254,909 | 32.8 | 2,295 |

**Two copies of it** (75,138 changes)

| Operations | Sessions | Accepted, wrong state | In 10,000 | Changes with one |
|---:|---:|---:|---:|---:|
| 1 | 76,941,312 | 809,152 | 105.2 | 9,912 |
| 2 | 307,765,248 | 2,084,576 | 67.7 | 9,380 |
| 3 | 1,231,060,992 | 5,742,240 | 46.6 | 9,242 |
| 4 | 4,924,243,968 | 15,998,944 | 32.5 | 9,242 |

## What this adds

* **At the atom.** In a line of sites the exhaust fixes everything that varies. In a plane it does not: 96 of 312 varying probes in the 3 by 3 grid.
* **In the cells.** A random cell on either scaffold has about four fifths of its varying probes fixed by the exhaust, a little more than the built queries. That the exhaust tells most of what happened inside is therefore not a property of how the 19 cells were built.
* **What the built cells have that the random ones mostly lack** is that everything is fixed: all sixteen gates and the lesson, against 71 and 6 of 1,000 random cells. The queries do not have it, and their taps are among the probes that are fixed.
* **The input is in the exhaust.** Knowing the input fixes nothing more, in any of the 2,019 cells.
* **The start is what turns a filter into a check of the answer.** With the start held, 0 sessions are accepted with a wrong answer, against 216 to 12,235 for the four-key query without it. Wrong states are barely affected: 11,974 accepted at one operation with the start held, 12,254 without.
* **A wrong state fades by sessions and not by faults.** Its share falls to about 0.55 of itself with each operation, and the number of changes that still have such a session stops falling after three: 1,066, 3,204 and 2,295.

## Limits

* Whether the scaffold's tap positions are fixed in the random cells was not recorded.
* Random cells keep the scaffold's grids, pulses, inputs and starts; only links are drawn, and by the departure above.
* Bare grids stop at 3 by 3 and at pulses driven on tick 0.
* Sessions stop at four operations; changes are one element.
