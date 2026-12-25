# Every start

**Design, predictions and decision rules, written 24 December 2026 before any run of the tool on the nets named below.** Results follow in a later section; this section is not edited after the run.

## Where this starts

The tool has two answers. The first is found without running: safe whatever the switches hold and whichever maybe pulses come. The second is found by running the net from its start: safe from this start and with these inputs. [The short delays first](native_search.md) left the second as weak as it was.

A first try at joining the two gave nothing, with no credit: the delays the second way found were written onto the wires of 1,024 nets and the first way asked again. It took none. The delays are not what closes it.

What the two say together is more. Where the first way is closed and the run is safe, shaking the switches told two kinds of net apart: those that then go wrong, and those that never do, which the first way is too cautious to take. For a net with few switches there is no need to shake. Every start can be run.

## What is built

**The third way.** Where the first way is closed and the second finds delays, the tool runs the net with those delays from every start there is: every setting of the switches of its bare grids, with every choice of its maybe pulses. It does so where the switches and maybe pulses together are 16 or fewer, and the runs times the ticks no more than 65,536 runs of 640.

**Safe from every start.** If every run is safe (nothing collides, every flip comes at rest), the links of all the runs are put together, so that a wire delivers whenever its source is active, whichever the start. The tool then says `safe every-start`: safe whatever the switches hold and whichever maybe pulses come, found by running each.

**One layout.** The runtime takes one pulse for a site on a tick, and that is checked when a program is written, not when it runs. So the links of all the runs must not put two onto one site on one tick, nor one where an input pulse is put. If they do, or the programs cannot hold them, the net keeps the second answer and the links of its own start, and the tool says every start is safe but no one layout serves them all.

**How many, where not all.** If some starts are not safe, the net keeps the second answer and its line says how many starts there are and how many are safe with these delays.

**A second witness.** `net --starts FILE` runs every start through the tool's clock and both backends of the runtime, as `--shake` does for drawn starts: with the one layout where the answer is `every-start`, and for a net with the second answer each start with the links of its own run. It counts the starts in which nothing is refused, nothing meets, every flip is at rest, no wire is without its link and the runtime agrees. The search for delays uses none of this code but the run itself.

Not claimed for `every-start`: that a governor gives its outputs when its interface says. Where the first way is closed by a governor's contract the net is outside it, and the tool says so as before.

## Exploration, with no credit

On practice draws that are not in the test, against the tool as committed (`8a016fc`).

* `count.py nets DIR 1`, 3,600 nets: 1,250 laid out the second way; every start run for 1,218; 1,094 safe from every start, 7,007,688 runs through the runtime with none wrong; for the other 124, 1,456,924 of 1,617,504 starts are safe. Nothing lost; no line moved but for the answer, the links and the count of starts.
* `flip.py nets DIR 2`, 3,500 nets: 974 the second way; every start run for 853; 309 safe from every start, 2,209,072 runs with none wrong; for the other 544, 5,667,940 of 6,556,672 starts are safe.
* `search.py nets DIR 1`, with an earlier build of this change: 31 nets safe from every start, all of form R, with 2 starts each.
* In all of these the tool's count of safe starts and the second witness's are the same for every net.
* **Two things went wrong on the way and shaped the design.** Putting together the links of runs that are not safe made the runtime turn the programs away, and so did links of safe runs that land on one site on one tick: hence the one layout rule, and links only where every run is safe. And the second witness at first passed over a wire with no link, and counted starts as safe that were not.
* A wrong version, which runs only the starts with the first switch at 0, each twice, and counts them as all: on the flip practice draw 7 nets it calls safe from every start have a wrong run, and the two counts differ for 78.
* A net made by hand, where either of two wires brings the pulse to one site on one tick according to a switch: every one of its 128 starts is safe, and the tool says no one layout serves them.

## The test

Three fresh draws, with the generators of the earlier entries: `count.py nets DIR 20261229` (3,600 nets), `flip.py nets DIR 20261230` (3,500) and `search.py nets DIR 20261231` (3,500). `starts.sh BEFORE NOW` gives a line for each net with the line of each build and, where every start was run, what `--starts` says. Before is the tool of `8a016fc`.

The wrong version is one substitution:

    sed 's/start_at(k >> maybes), \*good +=/start_at(k >> maybes \& ~1ul), *good +=/' net.c

## Predictions

1. **Safe from every start.** At least 500 nets of the first draw, 100 of the second and 10 of the third are `safe every-start` now, and each was laid out the second way before.
2. **Sound.** No net that is `safe every-start` has a wrong run in `--starts`: none refused, none meeting, none where the runtime differs, no wire without its link, no flip not at rest or run that cannot be cut where there is a flip.
3. **Two witnesses.** For every net where every start was run, the tool's count of safe starts is the second witness's.
4. **Nothing else moves.** No net is lost. A net that is not `safe every-start` has the line it had, but for the count of starts. One that is has it but for the answer and the number of links.
5. **The test can tell.** With the wrong version on the second draw, at least one net it calls `safe every-start` has a wrong run.
6. **Checks.** `make check` exits 0. The net made by hand says no one layout serves it, and `--starts` finds its 128 starts safe.

## Decision rules

* If 2 or 3 fails, or a net is lost, the change is not committed until that is understood.
* If 1 fails, the third way does less than the exploration said, and that is reported.
* If 5 fails, 2 is reported as weaker than it reads.

## What this does not do

* **Small nets only.** 16 switches and maybe pulses is 65,536 runs. A grid of 5 by 5 is already past it.
* **A start is the switches of the bare grids.** A counter starts where it is written to, and a share, a governor and a clock as they are built.
* **The delays are still those found from the net's own start.** No search is made for delays that are safe from more starts.
* **It is a run of each case and no more.** Nothing is learned that would carry to a larger net.

## Results, 24 December 2026

The section above is as it was frozen: its 7,029 bytes have SHA-256 `2ac4021eeabab76f05f67345ba774881eadf3a7fa9163ad1a5cbfa32d62cda7d`, taken before the nets of the test were written.

| | Prediction | Result |
|---|---|---|
| 1 | At least 500, 100 and 10 nets `safe every-start`, each laid out the second way before | **Held.** 1,098, 301 and 27, every one the second way before. |
| 2 | None of them has a wrong run in `--starts` | **Held.** 1,426 nets, 9,515,666 starts, each through the tool's clock and both backends of the runtime: none wrong. |
| 3 | The tool's count of safe starts is the second witness's | **Held.** For all 2,438 nets where every start was run. |
| 4 | Nothing else moves | **Held.** None lost. No line moved but for the count of starts, or for the answer and the links where the answer is new. |
| 5 | The wrong version is caught | **Held.** 4 nets it calls `safe every-start` have a wrong run; the two counts differ for 89. |
| 6 | Checks | `make check` exits 0. The net made by hand, kept as `nets/either.net`, says no one layout serves it, and `--starts` finds its 128 starts safe. |

By draw:

| Draw | Nets | Laid out the second way before | Every start run | Safe from every start | The rest: safe starts of all |
|---|---|---|---|---|---|
| `count.py` 20261229 | 3,600 | 1,268 | 1,222 | 1,098 | 1,343,709 of 1,480,320 |
| `flip.py` 20261230 | 3,500 | 954 | 827 | 301 | 4,457,388 of 5,196,000 |
| `search.py` 20261231 | 3,500 | 389 | 389 | 27 | 236,716 of 267,264 |

Of the 2,611 nets that had the weaker answer, 1,426 now have the stronger one, and 1,012 more say how many of their starts are safe. The other 173 have too many switches to run every start.

Two of the nets safe from every start, both in the second draw, have a governor that does not give its outputs when its interface says, in some starts. That is not claimed, and the tool reports it as before.

In no net of the test was every start safe and no one layout to be had; that path is shown by the net made by hand only.

## What is kept

`starts.py` and `starts.sh` make the lines and count them. `out-starts-count.txt`, `out-starts-flip.txt` and `out-starts-search.txt` have the tool of `8a016fc` and the tool side by side for the three draws, with what `--starts` says; `out-starts-half.txt` the second draw with the wrong version; `out-starts-tally.txt` the counts, and the two lines for `nets/either.net`.

## Limits

* **The third draw gains least, and only where it is easiest.** Its 27 are all nets with one switch, 2 starts each. Its 362 others are the nets of the flip entries, where a column's own pulse is near the flip: 89% of their starts are safe, and no choice of delays was looked for that would make it more.
* **The time is in the second witness, not the tool.** The three draws took 234, 135 and 7 seconds, on 10 processes, with both builds and `--starts` for each net. What the third way adds to one run of the tool was not timed.
* **One layout for every start was needed in no drawn net.** The rule that turns it down is tested by one net made by hand.
* Not yet read by anyone else. (It since was: see the red team below.)

## Red team, 24 December 2026

Read after the commit (`bba2cc0`), by me and by a reviewer who was given the code and not the conclusions. The reviewer wrote nets by hand, two generators of their own and a second simulator in another language; none of that is kept here but three nets. Nothing above this section is changed. What was found, most serious first, and what was done.

**1. A net was called safe from every start when some of its starts cannot be run at all.** The tool counted a start as good if its run was safe. It asked whether the run can be cut into programs for the net's own start only. `nets/loop-or-not.net`, the reviewer's: a switch decides whether a loop starts; 2,000 ticks. The tool of `bba2cc0` said `safe every-start`, `starts 4096 good 4096`, and its own second witness `cannot-cut 1536 … good 2560`. So prediction 3 does not hold for every net: it held in the test because every one of the 1,426 nets given the answer there has 640 ticks, one program or two with a flip between. *Done:* a start is good only if its run is safe and can be cut; and the answer is `every-start` only if every start can be cut with the links of all of them. The net now says `starts 4096 good 2560`, as the witness does.

**2. A net with one start was given the answer.** With no bare grid and no maybe pulse there is one start, the net's own, and the tool of `bba2cc0` ran it once more and said `safe every-start`, `starts 1 good 1` (`nets/no-bare-grid.net`). No net of the test is one of these; of the reviewer's first 20,000 nets, 254 of the 2,570 given the answer were. *Done:* where the net's own start is the only one, nothing is run and nothing is said.

**3. The tool's sentence said more than was run.** "Safe whatever the switches hold" is the first way's sentence. Here only the switches of the bare grids are tried. The entry said so under what it does not do; the tool and the comment at its head did not. It matters for every net of the test: each of the 1,426 has a counter, a share or a governor (first draw: a counter in all 1,098, a share in 257, a governor in 1,002; second: a counter in 246, a governor in 55; third: a counter in all 27), which started as written in every run. The reviewer's pair: a flipped counter from 0 with a column is `safe every-start`; the same net with the counter from 1 has no timetable. *Done:* the sentence is "safe whatever the switches of the bare grids hold", with a note that a counter, a share, a governor and a clock start as they are written and no other start of theirs was run. **The results above are to be read so.**

**4. The second witness numbered the starts with the code it was checking.** Both went through `start_at()`. The reviewer changed it to set the first switch of every bare grid to 1: the tool of `bba2cc0` so changed says `safe every-start … starts 8 good 8` of a net with 4 good starts, and its witness agrees, `good 8`. The wrong version of the test changed the caller, not `start_at()`, and so did not show this. *Done:* `--starts` numbers the starts its own way, the last grid first and the maybe pulses on top. With that, on the second draw: the reviewer's wrong version calls 402 nets safe from every start, 113 of them have a wrong run in `--starts`, and the two counts differ for 203 (`out-starts-forced.txt`); on the reviewer's net it exits 3. The wrong version of the test, now one substitution in `start_at()`,

    sed 's/uint64_t s = k >> maybes;/uint64_t s = k >> maybes \& ~1ull;/' net.c

gives what it gave: 4 nets with a wrong run, 89 where the counts differ, and `out-starts-half.txt` is byte for byte the file it was. *Still shared:* which maybe pulses come (`came()`), the run that gives a second-way net its links (`exact()`), and the clock. The reviewer's own simulator, which shares none of it, ran all 794,606 starts of 3,548 nets against the tool of `bba2cc0` and its count of safe starts was the tool's for every net.

**5. A collision the tool foresaw was booked as the runtime disagreeing.** The clock let a wire's pulse land on a site an input pulse was put on in the same tick, as one pulse; the runtime turns that program away as it is written, and `--starts` counted it under `runtime-differs` (`nets/wire-on-input.net`: `runtime-differs 8`). No answer was wrong by it, since such a start was never counted good. *Done:* the clock refuses it, as the run that looks for delays always did. That net now says `refused 4 … runtime-differs 0`. Four lines of `out-starts-count.txt` change so, nets with the second answer: `runtime-differs` 256, 10,240, 3,072 and 16,384 become 0, and `refused` rises.

**6. Prediction 4 was worded too narrowly.** With the links of every start a run can need more programs. The reviewer's `n00902`: 1,116 links and one program before, 2,293 and two now. In the test no line moved so.

**7. The cost, which was not timed, is not small.** One `--line` for each net of a draw, 10 processes, seconds, for the tool of `8a016fc`, of `bba2cc0` and now:

| Draw | `8a016fc` | `bba2cc0` | now |
|---|---|---|---|
| first | 12.5 | 36.7 | 61.9 |
| second | 2.9 | 14.6 | 31.0 |
| third | 1.5 | 1.9 | 2.6 |

The slowest net found, the reviewer's, with 16 switches and 245 wires: 0.17, 11.9 and 24.1 seconds. Finding 1 is what doubled it: each start is now run through the clock and cut.

**8. Smaller things.**
* `one_layout()` looked for a link on a site and tick an input pulse is put on. It cannot find one where every start is safe: the run that made the link has that pulse too, or is the same up to that tick as a run that has, and that run collides. The reviewer took the look out and no line of 20,150 nets changed. It is taken out, with the reason in its place.
* Where every start was safe but the programs could not hold the links of them all, the tool went back to the links of its own start and said no one layout serves. That is another cause and now has its own word, `no-room`. It was reached by no net, so it was tried with the runtime's 2,048 links a program brought down to 6 in the tool's cutting: 230 nets of the first draw say `no-room`, and each has the line the tool of `8a016fc` gives it with the same 6. (The path it replaces was tried the same way before it went, with 3, 6, 10 and 16: 438 nets, each with the old tool's line.)
* `--starts` now turns down a net the tool would not run every start of, for its length as for its switches.
* The loop of `every_start()` did two things in one expression. It is plain loops now, one thing each, and `start_at()` sets the choice of maybe pulses as well as the switches.

**Looked for and not found.**
* An unsafe start under `safe every-start`. The reviewer's first 20,000 nets (bare grids, counters, clocks, wires that converge, maybe pulses, flips, 641 to 1,600 ticks, delays given and free), with the tool as it is now: every start run for 3,294; 2,316 safe from every start, 487,022 starts through the clock and both backends, none wrong and none that cannot be cut; 91 say `no-one-layout`; the two counts agree for all 3,294. Against the tool of `bba2cc0`: the 254 one-start nets lose the answer and no other line or exit code moves. The reviewer's second generator, with shares, governors and resets: 10,601 nets, nothing flagged, with seven of its eight workers stopped on time.
* A refused start counted good. The line that counts reads as if it forgot them; it does not, since a refused run has left the loop before it. In the 1,216 nets of the second and third draws where every start was run, 6,944,590 starts were counted good and none of them was refused.
* State kept from one run to the next. The reviewer read each global through each path; all are put back or written before they are read.
* The same fault in the first way: a net `safe always` with a start that cannot be cut. 1,757 such nets of more than one program, 20 drawn starts each, 35,140 runs: none. That is a look and not a proof; the first way's exit code still passes over a run that cannot be cut where there is no flip.

**After all of it,** the three draws of the test again, with the tool as it is now: every count in the table of results is the same (1,098, 301 and 27; 9,515,666 starts, none wrong; the two counts agree for all 2,438; nothing lost and no line moved otherwise), and of 10,600 lines the four of finding 5 are the only ones that differ from what was kept. `make check` exits 0. The kept files are those of the tool as it is now.

**Still open.**
* The counters, shares, governors and clocks are not varied. A counter has as many states as it counts to, so trying each is within reach, and is not built.
* The witness for a net with the second answer takes its links from the same run the tool judges by.
* The cost in finding 7. A net with 16 switches can take the better part of half a minute.
