# A routing medium: a lane of switches between two cells

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

In [the shared line](stacking_line.md), two cells tiled flush in one grid fail downstream: every operation of cell 0 sends 3 to 5 pulses into cell 1 and changes it, and cell 1 loses the entrances on its shared edge. The proposal is that cells need a medium between them. In this rule a medium cannot be passive wire, because every site is a switch that flips when a pulse passes. So the medium tested here is a **lane**: rows of ordinary sites between the cells, with fixed starting bits, that must return to those bits like any other cell.

## Design

The north line of [the shared line](stacking_line.md), with a lane of L rows between the cells: a grid 3 wide and 6 + L high. Cell 0 is rows 0 to 2, the lane is the next L rows, and cell 1 is the top three. L = 0 is the flush line, as a baseline. Only the north line is tested, because `libsg` grids are at most 6 wide and an east line with a lane is 7.

A pulse in a lane site with bit 1 goes east along the lane and leaves at the open east edge. With bit 0 it goes north, toward cell 1. The lane's west sites are boundary sites, so the host can drive pulses there.

**Question 1, the drain.** Cell 0 runs each of the four frames of the shared line (query for input 0 and 1, lesson for key 0 and 1). Search every setting of the lane's bits and every set of **auxiliary pulses**: fixed pulses at the lane's west sites and at cell 1's remaining boundary sites (its 0, 3 and 6), on ticks 0 to 15. A candidate passes a frame if, from all 16 states, nothing collides, everything drains within 24 ticks, the lane ends at its starting bits, and cell 1 ends as it started. Bounds: up to 4 auxiliary pulses for L = 0 and L = 1, up to 3 for L = 2. Counted: candidates that pass each frame, candidates that pass all four frames with the same bits and pulses, and how many of them let no pulse into cell 1 at all.

**Question 2, the entrance.** Cell 0 is idle. Cell 1's query needs pulses at its sites 1 and 2, which are no longer boundary sites: the key at site 1 (tick 4 for input 0, tick 0 for input 1) and the gate's pulse at site 2 on tick 7. Search lane bits and up to 6 pulses at the lane's west sites, for L = 1 and 2, with the whole frame delayed by Δ from 0 to 6 ticks. A candidate passes for an input if the pulses leaving the top of the lane are exactly these: one into site 1 at the key's tick plus Δ, one into site 2 at tick 7 + Δ, and into site 0 nothing except at the two ticks the gate itself drives site 0 (2 + Δ and 6 + Δ). The lane must end at its starting bits. The host then drives the rest of the gate frame at cell 1's own boundary sites. A **keyed pair** is two passing candidates, one per input, with the same bits and Δ, that differ only in the tick of one pulse.

**Question 3, the signal.** Cell 0 runs the query for both inputs from its four states, with no auxiliary pulses, for every setting of the lane's bits (and for L = 0). Counted: sites and ticks at which a pulse enters cell 1 exactly when the answer is 1 ("yes"), or exactly when it is 0 ("no"); and for how many of those settings the lane also ends at its starting bits in all eight cases.

**Witnesses.** The searches use a simulator written for this test. The first candidate found with the fewest pulses, for each question and L that has one, is run from all 16 states in `learn.simulate` and in `libsg` on scalar, NEON and OpenCL. Their traces must agree tick for tick.

## Predictions

1. **No lane drains the exhaust without letting a pulse into cell 1 and still returns.** For every L, no passing candidate of question 1 keeps cell 1 untouched. Reason: a site that sends a pulse east holds 1 and is left at 0. To return, it must be visited again, and that visit sends a pulse north. So the top row of a lane that returns has let a pulse through.
2. **Question 1, with pulses allowed into cell 1:** no prediction of whether any candidate passes, for any L.
3. **Question 2:** a weak expectation that a candidate passes for each input with L = 1. Worked by hand: a pulse delivered to site 1 leaves two lane sites flipped, and the visits that flip them back can end at sites 0 and 2, where the gate wants pulses anyway. No prediction for a keyed pair.
4. **Question 3:** a weak expectation that a "yes" signal exists for L = 0, because the query's answer is at cell 0's top corner. No prediction for "no". A weak expectation that no lane both carries a signal and returns in all eight cases: a pulse that is present in one case and absent in another flips the lane sites on its path in one case only.
5. **The witnesses agree** on every candidate run.

## Decision rules

* **The lane works as a drain** if some candidate passes all four frames.
* **The lane works as an entrance** if a keyed pair exists and cell 1's query, driven through it, answers correctly from all four states with cell 0 unchanged in all 16.
* **The lane works as a signal path** if some setting carries a "yes" or a "no" and returns.
* A part that fails, fails within these bounds only. Report the counts.

## Not tested here

Lessons through the lane (one lesson link ends at site 1 two ticks after its source, and a lane delivers there two ticks after a pulse enters it, so the existing lesson cannot be delivered unchanged), the east line, lanes wider than two rows, a cell 1 frame that uses a signal, and frames searched for the cells themselves.

## Results

Run on 22 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code and output are in [experiments/stacking](../experiments/stacking). The section above is byte for byte the file whose SHA-256 was `f0b378c53ff18616cb41f1599aae938e4eddaa56c5ba14bce530025d2772e45b` before any run. The searches take about 7 seconds.

### Question 1, the drain

Candidates that pass, by the fewest auxiliary pulses at which any passes. [Search](../experiments/stacking/out-lane.json)

| | Flush, L = 0 (up to 4) | Lane of 1 row (up to 4) | Lane of 2 rows (up to 3) |
|---|---|---|---|
| Query, input 0 | 1,252 at 3 pulses | 167,275 at 4 | none |
| Query, input 1 | 1,578 at 3 | 190,128 at 4 | none |
| Lesson, key 0 | 1,570 at 3 | 168,496 at 4 | none |
| Lesson, key 1 | none | 23,233 at 4 | none |
| All four frames, same bits and pulses | none | 8,600 at 4 | none |
| Of all these, with nothing entering cell 1 | 0 | 0 | 0 |

The first candidate that passes all four frames: a lane of one row whose west site holds 1 and whose other two hold 0, and four pulses on tick 0, one at the lane's west site and one at each of cell 1's sites 0, 3 and 6.

### Question 2, the entrance

No candidate passes for either input, with 1 or 2 rows and up to 6 pulses. There is no keyed pair.

### Question 3, the signal

No site and tick carries "yes" or "no" into cell 1, for L = 0 or for any setting of a lane of 1 or 2 rows.

### Predictions

1. **No passing candidate keeps cell 1 untouched:** 0 of the 553,532 frame passes. **Held.**
2. No prediction was made. Flush, three of the four frames can be made harmless by 3 pulses in cell 1, but the lesson for key 1 cannot, within 4. With a lane of one row, all four can, by the same 4 pulses.
3. **Failed.** No candidate delivers the query through the lane and returns.
4. **The "yes" signal for L = 0: failed,** there is none. The second part held only emptily: no lane carries a signal, so none carries one and returns.
5. **The witnesses agree.** The seven chosen candidates, each from 16 states, give the same 112 lines in `learn.simulate` and in `libsg` on scalar, NEON and OpenCL (Apple M4): every tick's activity and the final field. **Held.** [Programs](../experiments/stacking/out-lane-programs.txt) · [traces](../experiments/stacking/out-lane-run.txt)

### Decision

* **The lane works as a drain.** One row and four fixed pulses make all four of cell 0's frames harmless to cell 1, from all 16 states, and the lane returns. Without the lane no candidate does this within the same bound.
* **The lane does not work as an entrance** within these bounds.
* **The lane does not work as a signal path** within these bounds.

### Checks added after the run

Zeros prove little unless the search can find something. These were added after seeing them. [Output](../experiments/stacking/out-lane-checks.json)

* **The entrance search does find deliveries when the lane need not return.** With 2 rows, 26,432 candidates deliver input 0's pulses and 9,267 deliver input 1's. With 1 row, 10 deliver input 1's and none input 0's. So the zero comes from the return condition.
* **No lane returned at all** after 1 to 6 pulses at its west sites, whatever they delivered: of all candidates, only the ones with no pulse end at their starting bits.
* **Why: a row of switches is a counter.** A row of three sites driven from its west end holds (start + pulses) mod 8, in 128 of 128 cases measured (8 starting values, 1 to 16 pulses). It returns only every eighth pulse, and the search allowed 6. [Script](../experiments/stacking/counter.py) · [output](../experiments/stacking/out-counter.txt)
* **The flush crossings do carry the stored words, but not as an answer.** In the eight query cases, five sites and ticks have a pulse in some cases and not others. One (cell 1's site 1 on tick 10) has a pulse exactly when cell 0's word 1 is set, for both inputs. One (site 2 on tick 7) equals the answer for input 0 and is empty for input 1. None equals the answer for both inputs.

### Red-team checks, added after the commit

* **The search simulator against the witnesses.** 3,000 random programs (lanes of 0 to 2 rows, random lane bits, 1 to 8 pulses, up to 4 links between any sites), each from 16 states: the search's simulator, `learn.simulate` and `libsg` on scalar and NEON give the same 48,000 lines, 4,775 of them refusals. The seven chosen candidates also replay identically in the search's simulator.
* **Planted faults.** Six faults planted in the search's simulator (north on 1, east wrapping past the last column, no collision check, a site that does not flip, a link that always fires, an undrained run accepted) each change that comparison: 6 of 6 caught.
* **The lane-only simulator of question 2** agrees with the whole-grid simulator on entries and lane bits in 125,041,120 of 125,041,120 candidates.
* **An independent recount** in Python, with its own simulator and its own reading of the conditions, gives the same numbers for everything it covers: the flush drain for each frame up to 3 pulses (1,252, 1,578, 1,570 and none), the 8,600 one-row candidates that pass all four frames, none with cell 1 untouched, and no signal in any of the 1, 8 and 64 settings, all of which drain. [Script](../experiments/stacking/recount.py) · [output](../experiments/stacking/out-recount.txt)
* **One error found, in the earlier note.** The "3 to 5 pulses" quoted in "Where this starts" above counted visits, not crossings. Exactly 3 pulses cross in every case; see the correction in [the shared line](stacking_line.md).
* **Not rechecked independently:** the per-frame counts for lanes of 1 and 2 rows, and the entrance counts beyond the two simulators agreeing.

### What this means

* **Yes, a medium was missing, and one row of switches is enough to drain.** The lane does not keep the exhaust out of the neighbour: prediction 1 held, and no returning lane can. It reshapes the exhaust so that four fixed pulses cancel it in cell 1. This is the complement of [scaling](scaling.md) again, with the lane as part of it.
* **The medium has state, and it counts.** A lane driven from one end is a binary counter. That is why it could not serve as a simple entrance: every pulse sent through it has to be paid back by seven more, or by pulses arriving from somewhere else. A medium made of this rule is a cell with its own contract, not a wire.
* **A cell's exhaust depends on what it holds.** The crossings differ from state to state, and one of them is a stored word. Draining and signalling are therefore the same problem: what leaves the cell is information about it.
* **Bounds.** An entrance with 8 or more pulses, lanes fed from both ends or by links, and frames designed together with their lane were not searched.

### Reproduce

After the [scaling](scaling.md) reproduce steps:

```sh
mkdir -p build/stacking
cc -std=c11 -O2 -o build/stacking/lane experiments/stacking/lane.c
(cd build/stacking && ./lane ../../experiments/routing/out-scale.txt > lane.json && ./lane ../../experiments/routing/out-scale.txt checks > checks.json)
python3 -B -S experiments/stacking/lane_run.py build/stacking/lane-programs.txt > build/stacking/run-py.txt
cc -std=c11 -O2 -Iinclude -o build/stacking/lane_run experiments/stacking/lane_run.c build/libsg.a -ldl -lpthread
for b in scalar neon opencl; do build/stacking/lane_run build/stacking/lane-programs.txt $b | cmp - build/stacking/run-py.txt; done
python3 -B -S experiments/stacking/counter.py
python3 -B -S experiments/stacking/random_programs.py 3000 20261222 > build/stacking/random.txt
python3 -B -S experiments/stacking/lane_run.py build/stacking/random.txt > build/stacking/rnd-py.txt
build/stacking/lane replay build/stacking/random.txt | cmp - build/stacking/rnd-py.txt
python3 -B -S experiments/stacking/recount.py experiments/routing/out-scale.txt    # about 4 minutes
```
