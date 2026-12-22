# Nesting: selecting one cell of four and of eight by address bits

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

In [scaling](scaling.md), two two-key memories act as one four-key memory. One address bit r selects the cell: the cell that matches r gets the lesson's shared pulses, and the other gets a complement that makes the word's pulses harmless. That note left open whether the same selection works with two or more address bits, which is hypothesis 1 of [the architecture note](architecture.md).

## Question

Can k address bits select one of 2ᵏ layout-2 cells, for k = 2 (eight keys) and k = 3 (sixteen keys), with every lesson and query a fixed program chosen only by its kind, and what does each cost in links?

## Design

**The key** is (r, w): k address bits r and the word w. Cell c is sites 9c to 9c + 8, and its address is the bits of c. A lesson of key (r, w) gives word w of cell r its recorded value (word 0 cleared, word 1 set) and keeps every other word. A query answers word w of cell r.

**Input, ticks 0 to 11.** Cell 0 runs the gate frame with w as its input, and cell 1 + b runs it with address bit b. Each input gives "yes" (its cell's site 1 on tick 0) and "no" (site 1 on tick 4).

**Operation, ticks 12 to 23,** in op ticks. Every pulse enters through a link from an input signal. A link copies one signal, so no pulse can depend on two bits at once. Instead each address bit b brings a cell one of two sets of pulses: **X_b** if the cell's bit b matches the key's, from the matching signal, and **Y_b** if it does not, from the other one.

* **Lesson.** Every cell gets K0 from w's "no" and K1 from w's "yes", and has its pair's two lesson links. The lesson pair is the one [scaling](scaling.md) chose, with shared pulses A.
  * The X_b are a split of A among the k bits: every pulse of A in exactly one X_b; an X_b may be empty. So the cell that matches every bit receives A and K_w, the lesson frame.
  * For every other cell, with M the bits it does not match (not empty): the X_b of its matching bits, the Y_b for b in M, and K_w must return the cell from all four states, for both w, with its lesson links present.
* **Query.** Every cell gets a copy of the input at its own site 1: op tick 0 from w's "yes", op tick 4 from its "no".
  * The X_b are a split of the gate's five pulses G. The cell that matches receives the gate frame.
  * For every other cell, its X_b, its Y_b for b in M and the input pulse must return the cell from all four states and keep its probe (site 8, op tick 6) quiet, for both w.
  * The answer is read at site 8 of every cell on tick 18. Any active means 1.

All sets of one cell use different slots, and none uses a slot the cell's lesson links end at. Pulses are at the five boundary sites on op ticks 0 to 11.

**Search.** Every split of A (or G) among the bits, and every choice of the Y_b within bounds. **Bounds:** each Y_b up to 4 pulses for lessons and up to 5 for queries. The chosen solution has the fewest complement pulses in total, then comes first in the search's order. If the lesson pair of [scaling](scaling.md) has no solution for k = 2, the search goes on through the pairs with 4 routing links in list order, up to the first 200 pairs with their own one-bit complement search skipped. k = 3 is searched only with the pair chosen for k = 2.

**Checks.**

* The search uses the reference simulator of [scaling](scaling.md).
* For k = 2: every case of each program in `learn.simulate` and in `libsg` on scalar, NEON and OpenCL: 8 keys × 256 states = 2,048.
* For k = 3: every case in `libsg` on scalar and NEON: 16 keys × 65,536 states = 1,048,576. On OpenCL and in `learn.simulate`, 2,000 cases drawn by a fixed generator.
* **Episodes** in `libsg`, for each k with a solution: lessons and queries over all keys from random states, 100,000 operations on scalar and NEON and 10,000 on OpenCL. The field is checked after every operation and the answer after every query.

## Predictions

1. **k = 2, lesson:** a weak expectation that a solution exists for the pair of [scaling](scaling.md). Reason: one-bit complements were not rare there. The split that gives one bit all of A needs a complement that cancels a whole lesson frame, which is the part I am least sure of; other splits may avoid it.
2. **k = 2, query:** a weak expectation that a solution exists.
3. **k = 3:** no prediction, for lessons or queries.
4. **Whatever the search finds holds everywhere:** every case of each program in every checker above, and no mismatch in the episodes.
5. **Cost.** A lesson schedules 2ᵏ × (|K0| + |K1| + |A| + the sum of |Y_b| + 2) links, and a query 2ᵏ × (2 + 5 + the sum of |Y_b|). For k = 2, a lesson schedules more than 56 links, twice the 28 of four keys. Time per lesson on the CPU is more than the four-key program's.

## Decision rules

* **Nesting works to depth k** if a lesson and a query solution exist for k and prediction 4 holds for them.
* **Nesting fails within bounds at depth k** if either search finds nothing.
* Either way, report links scheduled and fired, ticks and host decisions per operation beside the two-key and four-key numbers.

## Not tested here

Designs that route a signal through cells instead of sending it to all of them, other layouts, cells sharing a grid, k above 3, and hardware other than this Mac.

## Results of the frozen runs

Run on 22 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code is in [experiments/routing](../experiments/routing). The section above is byte for byte the file whose SHA-256 was `baf264744a5f507d9f72422614920123cf2383ad7638553de440499db70ad60a` before any run.

| | k = 2 | k = 3 |
|---|---|---|
| Lesson, the pair of [scaling](scaling.md) | none | none |
| Lesson, the first 200 pairs with 4 routing links | none | not searched, by the frozen rule |
| Query | found: 5 complement pulses in total, 318 solutions at that total, in 8 of the 32 splits | none |

1. **k = 2, lesson: failed.** The pair of [scaling](scaling.md) has no solution with complements of up to 4 pulses, and neither has any of the first 200 pairs. [Search](../experiments/routing/out-nest-2.json)
2. **k = 2, query: held.** The chosen solution gives bit 0 four of the gate's pulses and bit 1 the fifth. [Program](../experiments/routing/out-nest-2.txt)

| Part, cell sites (op ticks) | Pulses |
|---|---|
| X₀, from bit 0 when it matches | (1, 3), (6, 0), (7, 2), (9, 6) |
| Y₀, from bit 0 when it does not | (0, 0), (0, 2), (0, 6), (2, 3) |
| X₁, from bit 1 when it matches | (2, 0) |
| Y₁, from bit 1 when it does not | (4, 0) |

3. **k = 3:** no solution for lessons or for queries. No prediction was made. [Search](../experiments/routing/out-nest-3.json)
4. **The two-bit query holds everywhere.** 2,048 of 2,048 cases return every cell, answer correctly and have clean input signals, in `learn.simulate` and in `libsg` on scalar, NEON and OpenCL (Apple M4). **Held** for the one program found. The episodes were not run: they need a lesson program. [Check](../experiments/routing/out-verify-nest-2.txt) · [runs](../experiments/routing/out-nest-run-2.jsonl)
5. **Cost.** The query schedules 48 links, as the formula gives: 4 × (2 + 5 + 5). 24 fire in every case. The lesson part was not reached.

| Query | Two keys | Four keys | Eight keys |
|---|---|---|---|
| Links scheduled, fired, ticks | 0, 0, 12 | 24, 12.00, 24 | 48, 24.00, 24 |
| Host decisions | 0 | 0 | 0 |

**Decision: nesting fails within bounds at depth 2.** Queries nest to two address bits and no further. Lessons do not nest at all within these bounds.

### What the lists show

The search first lists, for each part R of the pulses being split, the sets Y that are harmless together with R. A solution needs such sets for the part each bit leaves to the others. For the lesson pair of [scaling](scaling.md), with A = (0, 2), (0, 6), (1, 0), (1, 1):

| Part of A present | Harmless sets, by pulses |
|---|---|
| none | 925 of 4 pulses |
| (0, 2) | 166 of 3 |
| (0, 6) | 142 of 3 |
| (0, 2) and (0, 6) | 25 of 2 |
| any part with (1, 0) or (1, 1) | none |

Every harmless set has exactly 4 pulses together with its part of A. And no set is harmless once (1, 0) or (1, 1) is present, so both bits would have to supply those two pulses, and a split gives each pulse to one bit. That is why this pair has no solution, whatever the complements.

## Follow-up predictions, written 22 December 2026 after the frozen runs and before these

These runs are post-hoc and do not change the decision above.

1. **Every pair.** The two-bit lesson search over all 15,058 pairs with 4 routing links, same bounds. A weak expectation of none, after 200 of 200.
2. **Why.** For each pair, whether any split leaves both bits a part that has a harmless set at all. This is necessary for a solution. No prediction of how many pairs pass it. For the pairs that pass it and still have no solution, no explanation is offered in advance.
3. **Larger complements** for the pair of [scaling](scaling.md): each Y_b up to 6 pulses. Prediction: none, because the table above shows the two tick-1 pulses of A are never part of a harmless frame of up to 4 added pulses, and I expect the same at 5 and 6.

## Follow-up results

The file above, through the follow-up predictions, is byte for byte the one whose SHA-256 was `f6a1780d0ad30af191acee8be1a8eb31a044ac2662c8e15282536ac1bfd78843` before any follow-up run.

1. **Every pair: none.** Of the 15,058 pairs with 4 routing links, none has a two-bit lesson solution. The weak expectation held. The scan took about 6 minutes on 10 cores. [Counts](../experiments/routing/out-nest-2-pairs.json)
2. **Why: no pair passes the necessary condition.** In 0 of 15,058 pairs does any split leave both bits a part that has a harmless set. So the search never reaches the step of fitting two complements together: in every pair, some pulse of the shared part A cannot be made harmless by any complement of up to 4 pulses, and a split has to hand that pulse to one bit and leave it present when the other bit mismatches.
3. **Larger complements: none.** For the pair of [scaling](scaling.md) with each Y_b up to 6 pulses, the lists are the same as with 4: no harmless set has 5 or 6 pulses, and none exists with either tick-1 pulse of A. The prediction held. [Output](../experiments/routing/out-nest-2-bound6.json)

### One more diagnostic, added after those

To see whether the lesson links are what blocks it, the same search for the pair of [scaling](scaling.md) with no lesson links in the cell. Still no solution. Without the links, sets become harmless with (1, 0) present (322 of 3 pulses, and smaller ones with more of A), but none with (1, 1). So the links are part of the obstacle and not all of it. Site 1 holds word 1, and (1, 1) is a pulse driven straight into it. [Output](../experiments/routing/out-nest-2-nolinks.json)

### A flaw found and fixed in the output

After the search had gone through the 200 pairs, the program file it wrote carried the last pair's K0, K1 and links, though no lesson was found. The query lines were right and the checks read only those. The search now writes lesson lines only when it has a lesson; the JSON and the query program are unchanged, and the checks were rerun on the corrected file with the same results.

### Red-team checks, added after the commit

* **A positive control: the same search at one address bit.** With one bit, the split is trivial and the search is the one of [scaling](scaling.md). It reproduces that note: the pair of scaling has 925 lesson complements, the fewest with 4 pulses and the first equal to the one scaling chose; queries have 7,094 at 5 pulses; and going through all pairs, the first with a complement is the 67th. So the lists, the pair order and the scan do find solutions where they exist. New from this control: 1,232 of the 15,058 pairs have a one-bit complement. [Output](../experiments/routing/out-nest-1.json) · [pairs](../experiments/routing/out-nest-1-pairs.json)
* **An independent recount** in Python, with a simulator that moves one pulse at a time and its own reading of the conditions, gives the same numbers for everything it covers. [Script](../experiments/routing/nest_recount.py) · [output](../experiments/routing/out-nest-recount.txt)
  * every list of harmless sets for the lesson pair (925, 166, 142, 25 and no others) and for the gate (all 20 parts that have any);
  * the two-bit query: 5 complement pulses, 318 solutions at that total, in 8 splits;
  * no two-bit or three-bit lesson and no three-bit query;
  * 15,058 pairs with 4 routing links, counted from the solution lists;
  * for 20 pairs drawn by a fixed generator: none has a split that leaves both bits a part with a harmless set, and 3 have a one-bit complement, each matching the search's line for that pair.
* **The simulator** in `nest.c` is the text of the one in `scale.c`, compared mechanically.
* **Planted faults in the search,** each compared with the two-bit output: a check of one word only, no probe check, any drained end state accepted, three starting states instead of four, the two-mismatch cell not checked, the lesson links ignored, and a split that gives a pulse to both bits each change the output: 7 caught. One does not: letting the two complements share a slot changes nothing here, because no such pair is harmless at the smallest total. The recount enforces that condition on its own and agrees.
* **Planted faults in the query program,** each run in `learn.simulate` and in `libsg` on NEON: a pulse dropped from Y₀, X₁ and Y₁ swapped, a pulse of X₀ moved by a tick, and Y₁ emptied. All four are reported by both, with the same counts.
* **Not rechecked independently:** the lists of the other 15,038 pairs, the search with complements of up to 6 pulses, and the search without lesson links.

### What this means

* **Reading nests one level, writing does not nest at all.** A query selects one of four cells by two bits with no host decision: 48 links, 2,048 of 2,048 cases. A lesson cannot, for any of the 15,058 lesson pairs, in this design.
* **The reason is sharper than "no complement was found".** Selection by cancellation needs every pulse of the operation to be cancellable when its bit matches and another does not. A query's pulses are: the gate is a frame that returns the cell anyway. A lesson's are not: every lesson pair has a pulse that no complement of up to 4 pulses can make harmless.
* **Three bits fail even for queries.** The lists for the gate show why it is tight: of the 32 parts of the gate, 12 have no harmless set at all, and a three-way split needs three parts that do.
* **Cost where it works:** links double with each level: 0, 24, 48 scheduled per query for two, four and eight keys, and half fire.
* **What it does not rule out.** Other layouts; lesson frames longer than 12 ticks or with more links; a design that makes the AND instead of avoiding it, for example a cell whose "yes" is the conjunction of two signals, as the inverter made a "no"; and routing the lesson to one cell instead of sending it to all. The last two are where I would look next: this result says that broadcast and cancel stops at one address bit for writes.

### Reproduce

After the [scaling](scaling.md) reproduce steps:

```sh
mkdir -p build/nesting && cd build/nesting
cc -std=c11 -O2 -o nest ../../experiments/routing/nest.c
./nest ../../experiments/routing/out-scale.txt 2 ../routing/solutions-clear0.txt ../routing/solutions-set1.txt > nest-2.json
python3 -B -S ../../experiments/routing/verify_nest.py nest-2.txt
cc -std=c11 -O2 -I../../include -o nest_run ../../experiments/routing/nest_run.c ../libsg.a -ldl -lpthread
for b in scalar neon opencl; do ./nest_run nest-2.txt $b; done
./nest ../../experiments/routing/out-scale.txt 3 > nest-3.json
for i in 0 1 2 3 4 5 6 7 8 9; do ./nest ../../experiments/routing/out-scale.txt 2 ../routing/solutions-clear0.txt ../routing/solutions-set1.txt all $i 10 > all-$i.txt & done; wait
NEST_LESSON_BOUND=6 ./nest ../../experiments/routing/out-scale.txt 2 > bound6.json
NEST_NO_LINKS=1 ./nest ../../experiments/routing/out-scale.txt 2 > nolinks.json
./nest ../../experiments/routing/out-scale.txt 1 > one.json
for i in 0 1 2 3 4 5 6 7 8 9; do ./nest ../../experiments/routing/out-scale.txt 1 ../routing/solutions-clear0.txt ../routing/solutions-set1.txt all $i 10 > one-$i.txt & done; wait
python3 -B -S ../../experiments/routing/nest_recount.py ../../experiments/routing/out-scale.txt ../routing/solutions-clear0.txt ../routing/solutions-set1.txt    # about 7 minutes on 10 cores
```

The searches exit with status 1 when a lesson or a query is missing, as here.
