# The four ends the closure left open

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The closure](exhaust_closure.md) ended with four things not known: whether the 166,644 one-element changes seen by neither observer are the same cell; why each of the 29 escapes works; what two wrong elements do; and how the counts grow with the size of a cell.

An **escape** changes the outcome on some declared case and keeps the exhaust on every one. An **answer escape** changes an answer and keeps the exhaust.

## The instrument

One call of `sg_execute_lanes` with taps on every edge site on every tick and on the declared taps gives, for 128 runs, the status, the answers, the final switches and the exhaust. The closure checked this exhaust against traces in 20,430,740 cases. Every count here uses it.

**Control.** The one-element sweep of the closure, repeated with this instrument on all nineteen cells, must give the same seven counts for every cell and kind.

## Part 1: the unseen one-element changes

Every one-element change that neither observer sees on the declared cases is run against the original on every possible starting state (cells of at most 18 sites) or on 65,536 random ones (the eight-key query), with every input value. It is **the same cell** if the status, answers, final switches and exhaust agree on every one.

## Part 2: the anatomy of the 29 escapes

In `learn.simulate`, for each escape and each declared case: the visits (tick, site) that the original makes and the changed cell does not, and the reverse.

## Part 3: two elements wrong

A **nudge** moves one field of one element by one: a tick or a site, up or down. A **local change** is a nudge or the deletion of an element.

* **Exhaustive:** every pair of local changes to two different elements, for all nineteen cells.
* **Sampled:** 1,000,000 random pairs of one-element changes to two different elements (deletions and moves to anywhere; no additions), from a fixed generator, for each of the lesson and the two queries. This is a sample and gives a rate, not a bound.

## Part 4: size

No cell larger than the eight-key query exists: [nesting](nesting.md) stops at two address bits. So size is varied the one way available: k copies of the four-key query side by side in one file, k = 1, 2 and 4, on their own grids, driven by the same two input bits. Declared starts: all 16 for k = 1, all 256 for k = 2, and 256 drawn from a fixed generator for k = 4. Every one-element change of the closure's six kinds, including moves and added links that cross from one copy to another.

## Predictions

1. **Control.** The counts match the closure's for every cell and kind. *Firm.*
2. **Unseen.** More than half of the 166,644 differ from the original on some start beyond the declared ones. *Weak.*
3. **Anatomy.** In every escape, in every case, at most two visits differ. All 14 moved deliveries skip exactly one visit and add none. *Weak.*
4. **Two local changes reach the answer.** At least one pair of local changes is an answer escape. *Weak.*
5. **Still rare.** In the exhaustive pairs and in each sample, escapes are fewer than 0.1% of the changes that change the outcome. *Weak.*
6. **Size, escapes.** The number of escapes for k copies is at least k times the number for one. *Weak.*
7. **Size, answers.** No one-element change is an answer escape at any k. *Weak.*
8. **Size, rate.** Escapes as a fraction of the changes that change the outcome are no higher at k = 4 than at k = 1. *Weak.*

## Decision rules

* If prediction 1 fails, nothing else here is reported.
* If prediction 4 holds, the exhaust's completeness for answers is bounded at one wrong element, and the count is the gap. If it fails for the exhaustive pairs and no sampled pair is an answer escape, the bound is not found here.
* If prediction 7 fails, completeness for answers does not survive composition.

---

SHA-256 of everything above this line, taken before the first run: `dca289c3f816c0456956297df3855cf2f71fb45ae16f487372c2664475b7fa6f`.

# Results

22 December 2026. Apple M4. The first run is the one reported; 139 processes, ten at a time, 749 seconds. The tool is [open.c](../experiments/exhaust/open.c); Part 2 is [anatomy.py](../experiments/exhaust/anatomy.py); the recount is [open.py](../experiments/exhaust/open.py). Outputs are in `experiments/exhaust/`.

**Control: held.** With the lanes observer, the one-element sweep gives the closure's seven counts for every cell and kind, and the same 29 escapes line for line. The sweep of one copy of the four-key query in Part 4 gives them a third time.

**Witness.** The six escapes found among pairs were rebuilt in `learn.simulate`: 6 of 6 are escapes, each in the final switches.

## Part 1: the unseen one-element changes

| | Seen by neither | Same cell on every start tested | Different on some start |
|---|---:|---:|---:|
| Sixteen gates | 1,297 | 1,280 | 17 |
| Four-key lesson | 24,902 | 21,806 | 3,096 |
| Four-key query | 26,786 | 23,512 | 3,274 |
| Eight-key query | 113,659 | 102,536 | 11,123 |
| **All** | **166,644** | **149,134** | **17,510** |

By kind: 148,840 of 166,160 added links and 294 of 484 moved sources are the same cell.

**89.5% of what neither observer sees is the same cell**, on every possible starting state for the gates, the lesson and the four-key query, and on 65,536 random ones for the eight-key query. The other 17,510 are different cells that behave differently only where the file declares nothing.

## Part 2: the anatomy of the 29 escapes

Every escape is one of three shapes.

| Shape | Escapes | Which |
|---|---:|---|
| **One visit skipped,** nothing else changed | 14 | the 6 moved gate pulses; 8 moved deliveries (all 6 in the queries, 2 in the lesson) |
| **One visit added,** nothing else changed | 11 | the 9 added links; 2 moved deliveries in the lesson |
| **Up to two visits lost and one gained** | 4 | 4 moved deliveries in the lesson |

In every case of every escape at most 3 visits differ, and the number of final switches that differ equals the number of visits that differ. A skipped visit is a pulse put down where it was going next, a tick later: (18, 0) becomes (19, 1). An added visit is one more pulse at one site on one tick, with every later visit the original's. In both, the visits are the original's from the next tick on, so every exit is the same; the one switch that was passed over, or passed once more, is all that is left.

## Part 3: two elements wrong

**Exhaustive, every pair of local changes to two elements, nineteen cells.**

| Tried | Run | Outcome and exhaust | Escapes | Answer escapes | Exhaust only | Neither |
|---:|---:|---:|---:|---:|---:|---:|
| 205,855 | 100,161 | 98,416 | 1 | 0 | 1,717 | 27 |

The one escape is in the OR gate: two conditional pulses nudged, final switches only.

**Sampled, 1,000,000 random pairs of one-element changes per cell.**

| Cell | Run | Outcome and exhaust | Escapes | Answer escapes | Exhaust only | Neither |
|---|---:|---:|---:|---:|---:|---:|
| Four-key lesson | 113,003 | 112,934 | 4 | 0 | 63 | 2 |
| Four-key query | 168,313 | 168,090 | 1 | 0 | 201 | 21 |
| Eight-key query | 166,707 | 166,655 | 0 | 0 | 45 | 7 |

Each of the five sampled escapes is one of the 29 known moved deliveries paired with a moved link source.

No pair, exhaustive or sampled, changes an answer and keeps the exhaust: 0 of 98,417 local pairs that change the outcome, and 0 of 447,684 sampled.

## Part 4: size

k copies of the four-key query, every one-element change.

| k | Sites | Links | Cases | Tried | Run | Outcome and exhaust | Escapes | Answer escapes | Exhaust only | Neither |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 18 | 24 | 64 | 213,816 | 45,743 | 18,724 | 4 | 0 | 229 | 26,786 |
| 2 | 36 | 48 | 1,024 | 854,448 | 181,904 | 74,246 | 8 | 0 | 458 | 107,192 |
| 4 | 72 | 96 | 1,024 | 3,416,160 | 725,480 | 295,684 | 16 | 0 | 916 | 428,864 |

* **Escapes grow with the number of copies and no faster:** 4, 8, 16. Every one is a moved delivery or an added link inside one copy.
* **Changes caught by both grow with the square:** 18,724, 74,246, 295,684, because a change may now reach across copies. So the escape rate halves with each doubling: 0.021%, 0.011%, 0.0054% of the changes that change the outcome.
* **No answer escape at any size.**
* **Changes caught by the exhaust alone also grow only with the copies:** 229, 458, 916.

## Predictions against results

1. **Control: held.**
2. **Unseen: failed.** 10.5% differ on some start, not more than half.
3. **Anatomy: failed.** Up to 3 visits differ, not 2; 8 of the 14 moved deliveries skip one visit and add none, not all 14.
4. **Two local changes reach the answer: failed.** No pair is an answer escape.
5. **Still rare: held.** 0.0010% of the exhaustive pairs that change the outcome; 0.0035%, 0.0006% and 0 in the samples.
6. **Size, escapes: held,** with equality: exactly k times.
7. **Size, answers: held.**
8. **Size, rate: held.** It falls.

## Reading

* **An escape is a pulse that leaves its path for at most a step and rejoins it.** That is why it can only ever cost a switch or three, never an exit, and why none has reached an answer: an answer is a pulse at a place and a tick, and a pulse that is there goes on to leave.
* **By the decision rule, the bound on the exhaust's completeness for answers is not found here.** It holds for one wrong element in any way, for two elements each wrong by a step, and in 3,000,000 sampled pairs wrong in any way. The sample is not a bound.
* **Most of what the observers miss is nothing.** Nine in ten changes they do not see are the same cell from every start. The rest is the standing limit: a file proves its declared cases.
* **Size, as far as it can be varied, makes the exhaust stronger, not weaker.** Escapes stay inside one copy and grow in step with it; everything that crosses between copies is caught.

## Limits

* The size series is copies side by side that do not interact. It says what composition without coupling does. No larger coupled cell exists to test.
* The 17,510 different cells among the unseen were not examined.
* Two elements wrong in any way were sampled, not exhausted: about 5.1 thousand million pairs for the eight-key query alone.
* Why a gained visit leaves the exits alone was read from the visits, not from the switches: the anatomy shows that the paths rejoin, not the rule by which they must.
* Nineteen cells and their tilings.
