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

## Red team, 24 December 2026

The entry was committed as `7ad99c2` and then read by a reviewer who was given the code and not the conclusions, and attacked again here. Nothing above this section is changed. Two of its claims were false, both with exit 0; four smaller faults were found with them. All six are mended and the test run again. The numbers below are after the fact and earn no credit as predictions.

**1. "The same programs serve every start" was false.** A wire's pulse that is on its way across a cut is driven into the next program, and whether it is there depends on the start. The proof is about pulses inside grids; it says nothing of pulses in wires. The reviewer's net, kept as `nets/carried-across.net`: its programs, taken from the run with `start 0` and run on the runtime from `start 1`, end with switches `3 2` where the true end is `3 1`, and every program returns `SG_OK`. Measured here with the tool of `7ad99c2` and a probe that counts (`cut-carry.diff`): of the 2,340 nets of the test cut by proof, 1,559 have a link that crosses a cut, and in 111 the pulses carried across differ between the net's own start and one of 20 drawn (10 of form A, 87 of D, 14 of G; A and D have no maybe pulses). What the test did show, and still shows, is that the places are right: every start can be cut there. So the words are changed, not the proof: every start is cut in the same places, and the programs of two starts differ only in the pulses put in, those that may or may not come and those a wire has on its way across a cut. A stricter rest, with no pulse in a wire either, would give programs that are the same; the probe finds it for 791 of the 2,340 (all 400 of form A and the 391 of F) and for no net with a clock, whose wire is never empty. It is not built.

**2. The end of the run was not asked to be at rest.** The last program ended where the run ends, whatever could be inside, and the runtime keeps nothing of a program that ends with a pulse inside a grid. The reviewer's net, kept as `nets/ends-inside.net`: called cut for every start, and 32 of its 256 starts are refused with `SG_PENDING`. The witness counted such a start as good, because the check against the runtime passed a run that both sides call pending. Now the proof must hold at the last tick too, a start is good only if it also ends at rest, in the first way and in the third, and a drawn or enumerated run that ends with a pulse inside is counted as one that cannot be cut. The control for this, `sed 's/const int proved = phase && CLEAR\[T - 1\] && /const int proved = phase \&\& /'`: 200 nets of the test are then called cut by proof with a start that ends so, and the tool exits 3 on each (`out-cut-no-end.txt`). The answer of the net's own run is as it was: `end running` and exit 0; the long form no longer says "nothing refused" of it.

**3. A sentence gave one cause where there are four.** "The others have a pulse inside a grid at every tick of some 640" was printed for a net 600 ticks long whose cut failed on the 2,048 links a program holds. A cut can fail on the 640 ticks, on the links, on the 2 ticks a program must have, or on a flip. The sentences now say that there is no place where a program must end, and the message for a net that cannot be cut names all the limits and no longer advises spacing the inputs.

**4. The cut was greedy and could strand itself.** Each program was made as long as it could be. In the reviewer's net, kept as `nets/flip-at-the-edge.net`, that leaves 1 tick before a flip, and the net was turned away though an earlier cut serves. This is older than the entry. Now a tick no program can start at is marked and the program before ends sooner. One net of the test, `F.2304`, is laid out that was not, and all 2,048 of its starts run.

**5. A count was thrown away.** Where the net's own start cannot be cut the tool said so and stopped, though it had run every start. It now gives the count on that line and in a sentence: 20 nets of the test, form D. The witness does not run for a net that is not laid out, so each of the 20 was written again with a start that can be cut and the witness run on that: the count is the witness's for all 20.

**6. Words left out.** "Every start there is" did not say that counters, shares, governors and clocks start as written, nor that the count includes the choices of the maybe pulses. It says both now.

Also changed: the long form gives the ticks the programs end on, which nobody outside could see before; `SURE` is `CLEAR`, so that it is not a third thing called sure; `every_cut` and `every_start` share `start_at`, `own_start` and `ends_well`. One rule of exit 3 went: a net with a flip and a run that cannot be cut. A flip that comes with a pulse on its way is still counted and still exits 3; a run that cannot be cut is wrong only where the tool said every start can be, and it now says when not. Without this the 10 nets below with a flip and a start that ends with a pulse inside exited 3 for a thing the line had said.

**The test again, the same 3,200 nets** (`out-cut-nets.txt`, `out-cut-tally.txt`; the files of the first run are in `7ad99c2`):

| | first run | now |
|---|---|---|
| Laid out, first way | 3,125 | 3,126 |
| Cut by proof | 2,340 | 1,947 |
| Every start run, all can be cut and end at rest | 383 | 328 |
| Every start run, some cannot | 48 | 497 |
| Not known | 354 | 354 |
| Own start cannot be cut, count given | 0 | 20 |
| Shaken runs, starts by the witness | 62,500 and 993,702 | 62,520 and 995,750 |
| Wrong runs, exit 3 | 0, 0 | 0, 0 |
| Cut by proof, or all by running, with a start that cannot be cut | 0 | 0 |
| `cut-good` not the witness's count | 0 | 0 |
| Wrong version: nets with a wrong shaken run, with a wrong start, exit 3 | 472, 306, 485 | 247, 203, 344 |

By form, cut by proof / all by running / some cannot / not known: A 391/0/9/0, B 341/0/59/0, C 276/86/38/0, D 55/0/325/0, E 158/242/0/0, F 392/0/0/0, G 334/0/66/0, H 0/0/0/354. Prediction 6 asked for 60% by proof; it is 62.3% now (1,947 of 3,126). A start that cannot be run was found in 851 first-way nets, among them all 354 of form H, each from 20 drawn starts; the tool of `87649ed` says nothing of any.

**The earlier draws.** The 10,600 nets of the three draws of `native_starts.md`: every line is the line of the tool of `7ad99c2`. Their runs are 640 ticks past the last input, and no line of theirs says `end running`. The 20,150 nets a reviewer made for that entry are not so kind: 888 lines moved and no exit code. 483 one-program nets of the first way now say `cut every-start`, the end not proved but every start ending at rest; 213 say some starts cannot be run, and 30 more that said every start could; 6 with no bare grid say `cut this-start`. And the third way is corrected in 156: 69 nets that `87649ed` called `safe every-start` have a start that ends with a pulse inside a grid and are `safe from-this-start` now, and in 87 the count of good starts fell. The witness was run on all 888, 270,568 starts: every count is its count, and every exit is 0.

**The reviewer could not break:** the places themselves. With a simulator of the reviewer's own, sharing no code with the tool, over every start of 1,087 nets cut by proof (2,123,096 starts of 1,700 nets drawn), no start had a pulse inside a grid at a proved cut between two programs; 600 more nets with counters, shares, governors, clocks, flips and resets ran under the address and undefined-behaviour sanitizers with no report, as do the five nets kept here and one of 65,536 ticks.

`make check` exits 0. The cost, one `--line` for each of the 3,200 nets, 10 processes: 2.7 seconds with the tool of `7ad99c2`, 3.1 now. The reviewer's worst case, 32,768 starts of 1,280 ticks: 730 ms where the tool of `87649ed` takes 14.

### Limits, after the red team

* **The programs are not one set.** They are one set of places. A host must carry a wire's pulse across a cut, from the trace of the program before.
* **The witness is the tool's own run and its own cut.** What is independent is the runtime: it refuses a program that ends with a pulse inside, at every cut. The cross-check of one start's programs from another start was the reviewer's, by hand.
* **A counter or a share under contract is taken at its contract** for the proof too; no net can start one off its own cycle, and nothing here tests that.
* **`end running` is still exit 0** for the net's own run, as it has been since `native_net.md`, though the runtime keeps nothing of that last program.
* The limits above stand, but the third: by proof, too, the programs differ.
