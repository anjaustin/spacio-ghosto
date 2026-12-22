# Scaling past two keys: a four-key memory from two two-key memories

**Predictions and decision rules, written 21 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

In [closing the loop](closed_loop.md), a two-key system runs every operation without a host decision. The router lesson there is a keyed write: 6 links in 24 ticks, with the key's own pulse supplying both signals.

## Question

Do the interfaces keep composing past two keys, and at what cost? Can two layout-2 memories act as one four-key memory, addressed by two input pulses, with every lesson and query a fixed program chosen only by its kind? And how many links does each operation take, compared with two keys?

## Design

**The key** is (r, w): rectangle r and word w, each 0 or 1. Rectangle 0 is sites 0 to 8 and rectangle 1 is sites 9 to 17, both in layout `240 3 1`. A **lesson** of key (r, w) gives word w of rectangle r its recorded value (word 0 cleared, word 1 set, the layout-2 contract) and keeps the other three words. A **query** of key (r, w) answers word w of rectangle r.

**Input, ticks 0 to 11.** Rectangle 0 runs the gate frame with w as its input, and rectangle 1 runs it with r. Both return. As in the closed loop, each input gives two signals: "yes" (site 1 on tick 0, or site 10 for r) and "no" (site 1 on tick 4, or site 10).

**Operation, ticks 12 to 23.** Below, op ticks are program ticks minus 12. Pulses that depend on both r and w would need an AND of two signals, and a link copies one site. So the pulses that depend on w go to both rectangles. The rectangle not selected also gets a **complement** from the other r signal, chosen to make them harmless:

* **Lesson.**
  * Rectangle r gets the pulses its lesson pair shares (A) from its r signal: "no" for rectangle 0, "yes" for rectangle 1.
  * Both rectangles get the pulses that differ from the w signals: K0 from "no" and K1 from "yes".
  * Each rectangle gets a complement B from its opposite r signal, and has its pair's two lesson links.
  * In the rectangle selected, A ∪ K_w is the lesson frame. In the other, B ∪ K_w must return the rectangle from all four states, for both w, with its lesson links present.
* **Query.**
  * Rectangle r gets the gate frame's five pulses (G) from its r signal.
  * Both rectangles get copies of the input at site 1 of their own grid: op tick 0 from w's "yes" and op tick 4 from its "no".
  * The rectangle not selected gets a complement B' from its opposite r signal. B' plus the input pulse must return that rectangle and keep its probe (site 8 of its grid, op tick 6) quiet, for both w.
  * The answer is read at two fixed site-ticks, sites 8 and 17 on tick 18. Either active means 1. The reading is the same for every key.

Complements are searched over pulses on the five ports at op ticks 0 to 11. They avoid every slot the program already reserves in that rectangle. The search takes the fewest pulses first, then the first one found. The lesson pair is the closed loop's. If that pair has no complement within bounds, the search goes on to the 15,058 pairs with 4 routing links, in list order. **Bounds:** B up to 4 pulses, B' up to 5.

## Predictions

1. All four input signals are clean: for each input, in all 8 cases (2 values × 4 states of its rectangle).
2. The closed loop's pair has a lesson complement of at most 4 pulses. This is a weak expectation: in [the combined grid](combined_grid.md), frames of 6 pulses that return every state were common.
3. A query complement of at most 5 pulses exists. Also weak.
4. In `learn.simulate`, the lesson and query programs each hold in all 64 cases (4 keys × 16 states), in the end state and, for queries, the answer.
5. In `libsg`, all 64 cases of each program hold on scalar, NEON and OpenCL.
6. **Episodes:** lessons and queries over the four keys from random states, 100,000 operations on scalar and NEON and 10,000 on OpenCL. The field is checked after every operation and the answer after every query. Prediction: no mismatch.
7. **Cost.**
   * A lesson schedules 2(|A| + |K0| + |K1| + |B|) + 4 links, and a query 2(5 + |B'|) + 4.
   * For the closed loop's pair (|A| = 4, |K0| = |K1| = 2), that is 20 + 2|B| per lesson, against 6 for two keys. Prediction: more than three times as many links per lesson.
   * Time per lesson, the 24-tick program against the host-picked 12-tick frame for its key: a weak expectation that it is slower on the CPU and about the same on the GPU.

## Decision rules

* **It composes to four keys** if predictions 4 to 6 hold.
* **It fails within bounds** if no lesson complement exists for any searched pair, or no query complement exists.
* Either way, report links, ticks and host decisions per operation for two keys and for four.

## Not tested here

* More than two rectangles. One of four rectangles from two bits of r is the same problem nested.
* Routes between specialists at this size.
* Other layouts and other hardware.

## Results

Run on 21 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code is in [experiments/routing](../experiments/routing). The section above is byte for byte the file whose SHA-256 was `7b7e0371d66853e5ebac657b82c312a40b65265f105ba941d0686668cfe41bcb` before any run.

1. **The input signals are clean** in 8 of 8 cases in the gate frame, and in all 64 cases of each program, for both inputs at once. **Held.** [Search](../experiments/routing/out-scale.json)
2. **The closed loop's pair has no lesson complement** of 4 pulses or fewer: none at any size from 0 to 4. **Failed.** As the frozen rule says, the search went on through the pairs with 4 routing links in list order. The 67th has a complement of 4 pulses, the fewest searched.
3. **Query complements first appear at 5 pulses:** 7,094 of them, none smaller. **Held.**

| Part, rectangle grid sites (op ticks) | Pulses |
|---|---|
| Lesson pair 67, shared (A) | (0, 2), (0, 6), (1, 0), (1, 1) |
| Its K0 and K1 | (1, 3), (3, 0); and (0, 0), (5, 3) |
| Its lesson links | site 6 at 3 to site 3 at 4; site 2 at 3 to site 1 at 5 |
| Lesson complement (B) | (0, 1), (1, 6), (2, 0), (2, 2) |
| Query complement (B') | (0, 6), (1, 1), (1, 6), (2, 1), (3, 1) |

[Programs](../experiments/routing/out-scale.txt)

4. **`learn.simulate`: 64 of 64** for the lesson program, and 64 of 64 for the query in end state and answer. **Held.** [Output](../experiments/routing/out-verify-scale.txt)
5. **`libsg`: 64 of 64** for each program on scalar, NEON and OpenCL (Apple M4). **Held.**
6. **Episodes: no mismatch.** **Held.**

| | Scalar | NEON | OpenCL, Apple M4 |
|---|---|---|---|
| Operations, mismatches, errors | 100,000, 0, 0 | 100,000, 0, 0 | 10,000, 0, 0 |
| Lessons, of which new | 50,248, 19,052 | 50,248, 19,052 | 5,033, 1,912 |
| Queries | 49,752 | 49,752 | 4,967 |
| Links fired per lesson, of 28 | 12.38 | 12.38 | 12.38 |
| Links fired per query, of 24 | 12.00 | 12.00 | 12.00 |

7. **Cost.** The lesson schedules 28 links and the query 24, as the formulas give with |B| = 4 and |B'| = 5. Against 6 links for a two-key lesson that is 4.7 times as many: more than three times, so that part **held**. The time part **partly failed**: the program was slower on the CPU, as expected, but also on the GPU, where the ranges do not overlap. Ranges are over three runs; apart from time, the three outputs are identical. [Runs](../experiments/routing/out-scale-run-1.json) · [2](../experiments/routing/out-scale-run-2.json) · [3](../experiments/routing/out-scale-run-3.json)

| µs per lesson | Scalar | NEON | OpenCL, Apple M4 |
|---|---|---|---|
| The 24-tick program | 0.48 to 0.54 | 0.45 to 0.47 | 526 to 569 |
| Host-picked 12-tick frame | 0.27 to 0.30 | 0.27 | 429 to 485 |

**Decision: it composes to four keys.** Two two-key memories act as one four-key memory, and no operation needs a host decision.

### Two keys and four

| Per operation | Two keys | Four keys |
|---|---|---|
| Query: links scheduled, mean fired, ticks | 0, 0, 12 | 24, 12.00, 24 |
| Lesson: links scheduled, mean fired, ticks | 6, 2.38, 24 | 28, 12.38, 24 |
| Host decisions | 0 | 0 |

### What this means

* **No AND was needed.** Pulses that depend on both bits go to both rectangles. In the rectangle not selected, a complement from the other rectangle signal makes them pass without effect. The selection is done by what each rectangle receives, not by a gate that combines two signals.
* **The cost is in links, not ticks.** Both programs keep 24 ticks. But every operation now drives both rectangles, so a query grows from 0 links to 24 and a lesson from 6 to 28. About half of them fire.
* **Complements are not rare, but not universal either.** The first pair searched had none within 4 pulses, and the 67th had one. Queries had 7,094 at 5 pulses. Why the first pair has none was not measured.
* **What it leaves open.** With more than two rectangles, choosing one takes two or more bits of r. That is the same problem one level down, and this run does not show whether complements nest.

### Reproduce

After the [routing](routing.md) reproduce steps:

```sh
cc -std=c11 -O2 -o build/routing/scale experiments/routing/scale.c
(cd build/routing && ./scale layouts.txt solutions-clear0.txt solutions-set1.txt > scale.json)
python3 -B -S experiments/routing/verify_scale.py build/routing/scale.txt
cc -std=c11 -O2 -Iinclude -o build/routing/scale_run experiments/routing/scale_run.c build/libsg.a -ldl -lpthread
build/routing/scale_run build/routing/scale.txt
```

Run as written, both search outputs are identical to the saved ones byte for byte, the check gives 64 of 64 for both programs, and the native run matches the saved runs in everything but time. Its CPU times were higher than all three saved runs, for both the program and the frame: 0.80 µs against 0.59 on scalar and 0.66 against 0.47 on NEON. On OpenCL they were 535 µs against 483. The program stayed the slower of the two on all three.
