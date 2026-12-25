# Every start must come to rest

**Design, predictions and decision rules, written 24 December 2026 before any run of the tool on the nets named below.** Results follow in a later section; this section is not edited after the run.

## Where this starts

The red team of [every start](native_starts.md) found a net called safe from every start that had starts which cannot be cut into programs, and left one thing open: whether the first way has the same fault. It has. The first way proves that no two pulses collide whatever the switches hold. It says nothing of whether the run comes to rest, and it has to: the runtime takes no program that ends with a pulse inside a grid (`src/program.c`, `SG_PENDING`), and a program is 640 ticks at most. So a run can be cut only where no pulse is inside any grid, and a start that has one inside at every tick of some 640 cannot be run at all. The tool looked for such places in the run from the net's own start only.

A net made by hand shows it. A switch says whether a loop starts; the loop feeds two columns a tick apart. The tool of `87649ed` says `safe always`, "safe whatever the switches hold", and exits 0. Of its 256 starts, 96 cannot be cut.

## What is built

**Rest, proved.** The first way knows every tick on which a pulse could be put into a grid: the inputs, sure and maybe, and every link. A pulse put in at a site is out as many ticks later as there are sites north and east of it, or sooner. So for each tick the tool knows whether a pulse could be inside any grid after it. The first way now cuts only at ticks where none could. If the run can be cut so, the same programs serve every start, and "whatever the switches hold" covers the cutting too.

**Rest, by running.** Where it cannot be cut so and the starts are few enough (16 switches and maybe pulses, as in the third way), the tool runs every start and cuts each where it is at rest. If all can be cut the line says `cut every-start cut-starts N`; if not, `cut this-start cut-starts N cut-good G`.

**Rest, not known.** Where the starts are too many, the line says `cut this-start`: the run from the net's own start is cut where it is at rest, and no more is known.

In each of the last two the net is still `safe always`: no start collides. What changes is that the tool says which starts can be run.

Nothing changes for the second and third ways, which claim only the starts they ran.

## Exploration, with no credit

Against the tool as committed (`87649ed`), on nets that are not in the test.

* A reviewer's 20,150 nets from the red team of the last entry, 6,015 of them the first way and 1,981 of those more than one program: 1,897 can be cut where no pulse could be inside, and no line of the 20,150 moved but for the new words on the other 84. Of those 84, every start of every one can be cut when run (24,058 starts): the proof is more cautious than it need be, and running settles 82 of them; the other 2 have one start.
* 20 drawn starts for each of the 1,897: 37,940 runs through both backends on the proved cuts, none wrong.
* `cut.py nets DIR 2`, 3,200 long nets of eight forms, 3,128 the first way: 2,368 cut by proof, 349 by running every start, 54 where some starts cannot be cut, 357 not known. No other line moved; no wrong run in 62,560 shaken runs and 1,065,784 starts; where the tool counts the starts that can be cut, the second witness counts the same.
* The tool of `87649ed` on the same nets: 142 nets `safe always` with a start that cannot be cut and nothing said.
* A wrong version, which counts a pulse as inside for one tick only: 478 nets with a wrong shaken run, 312 with a wrong run among all starts.

## The test

A fresh draw: `cut.py nets DIR 20270101`, 3,200 nets. `cut.sh BEFORE NOW` gives a line for each net with the line of each build, 20 shaken runs of NOW and, where NOW will, every start. Before is the tool of `87649ed`.

The wrong version is two substitutions:

    sed 's/out = t + longest(\([^;]*\));/out = t + (longest(\1) > 0);/' net.c

## Predictions

1. **The fault is there before.** With the tool of `87649ed` as both builds, at least 20 nets of the draw are `safe always`, have a start that cannot be cut, and say nothing of it.
2. **It is closed.** With the tool now, every first-way net with a start found that cannot be cut says `cut this-start` on its line. None whose line has no such words has one, in 20 shaken runs and in every start where those are run.
3. **The proved cuts run.** No first-way net has a wrong run, shaken or among all its starts: none refused, none meeting, none where the runtime differs, no wire without its link, no flip not at rest. No tool exits 3.
4. **Counted right.** No net that says `cut every-start` has a start that cannot be cut. Where the line gives `cut-good`, it is the starts less those the second witness cannot cut.
5. **Nothing else moves.** Every line is the line of before but for the words this entry adds.
6. **How far the proof goes.** At least 60% of the first-way nets are cut by proof, and at least 200 more by running every start.
7. **The test can tell.** With the wrong version, at least one first-way net has a wrong run.
8. **Checks.** `make check` exits 0. On the three draws of the last entry (10,600 nets) every line is the line the tool of `87649ed` gives.

## Decision rules

* If 2, 3 or 4 fails the change is not committed until that is understood.
* If 5 or 8 fails, what moved is reported, and whether it should have.
* If 1 fails the fault is rarer than the exploration said; if 6 fails the proof does less. Both are reported.
* If 7 fails, 3 is reported as weaker than it reads.

## What this does not do

* **The proof is cautious.** It counts a pulse as inside for as long as it could be. In the exploration it turned down 84 nets of a reviewer's and every start of each could in fact be cut.
* **A start is the switches of the bare grids and the maybe pulses,** for the runs, as in the last entry. The proof does not need that: it holds whatever any switch holds.
* **It does not make a run that never rests runnable.** That is the runtime's rule and is left alone.
* **`cut this-start` with too many starts says no more than before,** only that it is now said.

## Results, 24 December 2026

The section above is as it was frozen: its 6,212 bytes have SHA-256 `e445d7e124ec7e183a991d11937dec39f6b3db02bd1a2d6943a6a9df4dfcbad1`, taken before the nets of the test were written.

| | Prediction | Result |
|---|---|---|
| 1 | With the tool of `87649ed`, at least 20 nets `safe always` with a start that cannot be cut and nothing said | **Held.** 135: 48 of form D, found among all their starts, and 87 of form H, found among 20 drawn starts each. |
| 2 | Every such net now says `cut this-start`; none without those words has such a start | **Held.** All 135 say it. Of the 2,340 nets cut by proof, none has a start that cannot be cut in 20 shaken runs each, nor in every start of each. |
| 3 | No first-way net has a wrong run; no tool exits 3 | **Held.** 3,125 nets, 62,500 shaken runs and 993,702 starts through the clock and both backends: none wrong, no exit 3. |
| 4 | `cut every-start` has no start that cannot be cut; `cut-good` is the witness's count | **Held.** For all 383 and for all 48. |
| 5 | Every line is the line of before but for the new words | **Failed, by one net of 3,200.** `E.1837`: 1,280 ticks, 2 programs before and 3 now. See below. |
| 6 | At least 60% of the first-way nets cut by proof, and 200 more by running | **Held.** 2,340 of 3,125 (74.9%), and 383. |
| 7 | The wrong version has a wrong run | **Held.** 472 nets with a wrong shaken run, 306 with one among all starts; 485 nets where a tool exits 3. |
| 8 | `make check` exits 0; the 10,600 lines of the last entry's draws are the same | **Held.** Exit 0; 3,600, 3,500 and 3,500 lines the same. |

By form, the 3,125 first-way nets, every one more than one program:

| Form | First way | Cut by proof | By running every start | Some starts cannot be cut | Not known |
|---|---|---|---|---|---|
| A: a grid into a column, pulses all along | 400 | 400 | 0 | 0 | 0 |
| B: a clock into a column | 400 | 400 | 0 | 0 | 0 |
| C: a clock into a counter, its carry into a column | 400 | 393 | 7 | 0 | 0 |
| D: a switch says whether a loop starts | 380 | 87 | 245 | 48 | 0 |
| E: a loop through two columns | 400 | 269 | 131 | 0 | 0 |
| F: a long run with a flip | 391 | 391 | 0 | 0 | 0 |
| G: maybe pulses and a clock | 400 | 400 | 0 | 0 | 0 |
| H: as D, too many switches to run each start | 354 | 0 | 0 | 0 | 354 |

**Prediction 5.** The net that moved has 1,280 ticks, twice a program. Its own run is at rest at tick 640 and was cut there, into two. Tick 640 is not a place where no start could have a pulse inside, so the first way now cuts earlier and needs three. The prediction should have said that the number of programs can move; the practice draws had no such net and I did not think of it. The move is the change doing what it is for, and the three programs ran from all 64 of the net's starts.

**A fault found in the tool while reading that net, after the test was run.** The sentences this entry adds to the long form were put in the middle of a chain of `if` and `else`, and the last `else` then hung on the wrong `if`: a first-way net whose cut is proved also printed "Timetable found by running it, on run 0, and then run from every start there is, 0 of them". The one-line form, which is all `cut.sh` reads, was not touched by it. The sentences were moved after the chain and the whole test run again with that build: every line the test reads is the same, byte for byte. A check added for this, with no credit since it was not predicted: the long form of each of the 3,200 nets, the tool of `87649ed` against the tool, differs by the new cut sentences and the count of programs and by nothing else, for all 3,200; with the faulty build 2,340 differed otherwise. The kept files, and the wrong version of prediction 7, are those of the build as it is now.

**The cost.** One `--line` for each of the 3,200 nets, 10 processes: 2.4 seconds with the tool of `87649ed`, 2.6 now.

## What is kept

`cut.py` draws the nets and counts; `cut.sh` makes the lines. `out-cut-nets.txt` has the tool of `87649ed` and the tool side by side for the draw, with the shaken runs and every start; `out-cut-before.txt` the same with the tool of `87649ed` as both; `out-cut-wrong.txt` with the wrong version; `out-cut-tally.txt` the counts. `nets/never-rests.net` is the net made by hand.

## Limits

* **Not known is still not known.** 354 nets say `cut this-start` and no more, and 20 drawn starts found one that cannot be cut in 87 of them. The proof is all there is for a large net, and it is cautious.
* **Why the proof turns a net down is not said.** It does not name the pulse that could be inside, as the tool does for a collision.
* **By running, the programs are not the same for every start.** Each start is cut where it is at rest. Only the proof gives one set of programs for all.
* **The long form is read by no test but the one added here.** The fault above was found by eye.
* Not yet read by anyone else.
