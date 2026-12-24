# A flip when nothing is on its way

**Design, predictions and decision rules, written 24 December 2026 before any run of the tool on the nets named below.** Results follow in a later section; this section is not edited after the run.

## Where this starts

The red team of [Counters and shares that count](native_count.md) found a gap older than that entry. A flip is done from outside, between two programs, so the run must be at rest on that tick. The tool checked that in one run only: the one where every maybe pulse comes. With some pulses left out the switches differ, pulses take other ways, and one can be on its way when the flip is due. The tool still said "safe whatever the switches hold and whichever of the maybe pulses come". And a counter that is flipped is not the counter its contract measured, yet it was laid out by that contract.

## What is built

**At rest, whichever pulses come.** The tool already has every tick on which an input could put a pulse in and every tick on which each wire could deliver. Two plain facts turn those into the ticks something could be on its way:

* A pulse a wire carries is on its way from the tick after its source was active until it is delivered.
* A pulse put into a grid moves north or east each tick. From a site with K sites north and east of it to the far corner, it has left K ticks later, or sooner.

So a flip on tick F is at rest for sure if no input pulse and no wire delivery could span F. If one could, the net is not laid out the first way with those delays; the search goes on to other delays, and if none will do the net is run from its start as before, and the tool says a flip kept it from the first way and which pulse.

**A flipped counter** loses its contract when the net is read. It is laid out as the grid and wires it is made of.

**Seeing it.** In shaken runs and runs of every choice, a run where a flip comes with something on its way was not counted unless the run could not be cut. It is now counted, as `flip-not-at-rest`, for nets with a flip. "On its way" there is as in the first run: a pulse in a grid or in a wire.

Nothing changes for a net without a flip.

## Exploration, with no credit

All on a practice draw, `flip.py nets DIR 1`, 3,500 nets that are not in the test.

* The tool as committed (`6be8bb5`) lays 2,526 out the first way. 356 of them have a wrong run, over every choice of their maybe pulses and 20 shaken runs.
* The tool now lays 1,843 out the first way; 1,512,124 runs of those, none wrong. 2,797 are laid out one way or the other, before and now.
* Against a version of the tool that is the same but lets every flip pass (so that it counts flips not at rest, and has no contract for a flipped counter): the check closes the first way for 589 nets; 415 of those have a wrong run, 174 have none in the runs made. That is the price of being sure, on this draw.
* 11 nets, all with a flipped counter, are laid out the first way now and were not before. Without its contract a counter need not have its pulses a gap apart.
* Two wrong versions: one that takes a pulse to be out of a grid a tick sooner than it could be, and one that does not count a pulse in a wire. 138 and 160 nets laid out the first way have a wrong run.

## The test

`flip.py nets DIR 20261226` writes 3,500 nets, 500 of each form. Every net has a flip, among its pulses, just after them, or well after.

| Form | The net |
|---|---|
| A | a bare grid with maybe pulses |
| B | a grid into a column; one of the two is flipped |
| C | a grid into a counter; the grid is flipped |
| D | a counter into a column; the counter is flipped |
| E | the undo of the work entry, each pulse a maybe: pulses, a flip, the same pulses in the opposite order, a flip |
| F | a grid into a governor into a column; the grid or the column is flipped |
| G | as B with pulses that are sure to come, so that only the switches are drawn |

`flip.sh BEFORE NOW` gives a line for each net: what each tool says, and for each tool that lays the net out the first way, a run for every choice of its maybe pulses and 20 shaken runs. A run is *wrong* if it is refused, two pulses meet, the runtime differs from the tool, a governor's output is not as its interface says, a link that was needed is not there, the run cannot be cut into programs where a flip is, or a flip comes with something on its way.

The versions of the tool, each one substitution:

    unchecked      sed 's/    return clean && at_rest();/    return clean \&\& (at_rest() || 1);/' net.c
    a tick short   sed 's/flip <= t + longest/flip < t + longest/' net.c
    no wires       sed 's/t - v->d < flip/t < flip/' net.c

## Predictions

1. **Sound.** No net the tool lays out the first way has a wrong run.
2. **The gap was there.** The tool of `6be8bb5` lays out the first way at least 200 nets with a wrong run, and at least one in each form.
3. **Nothing opened but a flipped counter.** A net laid out the first way now and not before is of form D.
4. **Still laid out.** Every net laid out before, one way or the other, is laid out now.
5. **The test can tell.** Each of the two wrong versions lays out the first way at least one net with a wrong run.
6. **Mostly right to close.** Of the nets the tool does not lay out the first way and the unchecked version does, more than half have a wrong run under the unchecked version.
7. **No flip, no change (a check).** For the 3,600 nets of `count.py nets DIR 20261225`, none with a flip, the tool's line is the line of `6be8bb5`. The 2,000 undo nets of the work entry, which have flips and pulses sure to come, are run with both and what differs is reported; they were not looked at in exploration.

## Decision rules

* If 1 fails, the check is not sound as built and is not committed as a fix.
* If 2 fails, the gap is smaller than the red team said, and that is reported.
* If 3 or 4 fails, the change does more than it says, and is not committed until that is understood.
* If 5 fails, the test could not have caught a wrong check, and 1 is reported as weaker than it reads.
* If 6 fails, the check is more cautious than it is worth as built, and that is reported with the numbers.

## What this does not do

* It is cautious. A pulse is taken to stay in a grid as long as it could on any switches, and a pulse a wire could carry is taken as one it does.
* A net with a flip is more than one program and is not given to the second witness, `layout.py`.
* A share or a governor still cannot be flipped.

## Results, 24 December 2026

The section above is as it was frozen: its 6,482 bytes have SHA-256 `ca275bb601ed7b21dbb99b9b5d864e51743a34f93f7886b8b70642173033db10`, taken before the nets of the test were written.

| | Prediction | Result |
|---|---|---|
| 1 | No net laid out the first way has a wrong run | **Held.** 1,853 nets, 1,454,520 runs, none wrong. |
| 2 | The gap was there: at least 200 before, some in each form | **Held.** The tool of `6be8bb5` lays 2,573 out the first way and 380 of them have a wrong run: A 48, B 88, C 56, D 39, E 12, F 32, G 105. |
| 3 | Nothing opened but a flipped counter | **Held.** 12 nets are laid out the first way now and were not before, all of form D. |
| 4 | Still laid out | **Held.** 2,814 before and now, and no net laid out before is not laid out now. |
| 5 | The test can tell | **Held.** A tick short: 143 nets laid out the first way have a wrong run. No wires: 174. |
| 6 | Mostly right to close | **Held.** The check closes the first way for 647 nets the unchecked version lays out; 451 of them have a wrong run there, 196 have none in the runs made. |
| 7 | No flip, no change (a check) | The 3,600 nets without a flip: every line the same. The 2,000 undo nets of the work entry: every line the same, all 2,000 laid out the first way by both. |

By form, nets of 500 laid out the first way, before and now: A 439 and 384; B 413 and 287; C 315 and 199; D 293 and 128; E 485 and 462; F 222 and 129; G 406 and 264.

Form G has no maybe pulse. Its 105 are nets where the drawn switches alone send a pulse another way, so that it is still in a grid when the flip is due.

`make check` exits 0 with the tool as it stands.

## What is kept

`flip.py` and `flip.sh` make the nets and the lines. `out-flip-nets.txt` has the tool of `6be8bb5` and the tool side by side; `out-flip-unchecked.txt` the unchecked version and the tool; `out-flip-a-tick-short.txt` and `out-flip-no-wires.txt` the tool and each wrong version; `out-flip-tally.txt` the counts of all four, as `flip.py tally` gives them; `out-flip-same.txt` the check of prediction 7, as `flip.sh same` gives it.

## Limits

* Measured, not proved: 1.45 million runs of 1,853 nets.
* The 196 nets closed with no wrong run seen are the price of the caution named above. Some may have a wrong run on switches that were not drawn; that was not looked into.
* The tool of `6be8bb5` did not count a flip that comes with a pulse in a wire, so the 380 of prediction 2 are nets where the run could not be cut or a link was missing. The 451 of prediction 6 count both.
* A net closed by this check is still laid out by running it, with its one run where every pulse comes. That answer was always the weaker one and says so.

## Red team, 24 December 2026

Before it was committed the change was read against its intent by me and by a second reader given the code and not my conclusions. Neither found a net with a flip that the tool lays out the first way and that has a wrong run. The second reader drew 26,000 nets of their own with flips, in shapes the test has none of: several flips, grids 6 wide, wires out of any site, delays given, clocks, shares, governors, resets, runs cut into programs. 8,505 were laid out the first way; each was run on every choice and shaken 60 times, and none had a wrong run. On the same nets the two wrong versions were caught, 23 and 104 times. And 16,012 nets without a flip had the same line from this tool and the one before. Those nets are not kept and earn no credit.

What was found, and what was done:

**1. A pulse in a wire that the run ends before was seen by nobody.** The tool does not follow a delivery past the last tick, so neither the check nor the run counted such a pulse as on its way when a flip came. *Now* both do: the check keeps, for each wire, the first tick its source could be active with the delivery past the end, and the run counts the pulses it ends before. A clock that is running is therefore never at rest, and a net with a running clock and a later flip is turned away. The test's nets have no such pulse and its numbers did not change.

**2. Flips the runtime could never be given were not refused when the net was read.** A flip less than 2 ticks before the end of the run, or two flips one tick apart, ended as "cannot be run in pieces" with advice about inputs. *Now* each is an error at its line.

**3. What the tool said.** When the inputs alone could be on their way at a flip and the run from the start failed too, the advice was only to move the flip, though the run may have failed for a reason of its own; it now says so, and the one-line form no longer calls it a clash of inputs. A flipped counter was still reported with a count and a gap that its contract gave and it no longer has; it is now reported as flipped, once. The exit status did not count a run that could not be cut as wrong for a net with a flip; it does now.

**4. In the code.** The check of an input line looked at every pulse of the line and now works out the one that matters. The kinds of clash that are a governor's contract are marked as such where they are numbered. The file's first line names this entry.

**5. One of the frozen substitutions no longer covers what it did.** After 4, "a tick short" as written above changes the check of wires only. The version run here has a second substitution for the input line:

    sed 's/flip <= t + longest/flip < t + longest/; s/from = flip > stay ? flip - stay : 0;/from = flip >= stay ? flip - stay + 1 : 0;/' net.c

**6. Prediction 7 had nothing kept behind it.** *Now* `flip.sh same` makes it and `out-flip-same.txt` is what it says. `flip.sh` also keeps whether the first run ended as the same pulses one at a time would, and `flip.py` counts the nets laid out the first way where it did not: 0.

**Not fixed.** Where the first way is closed, the run from the start takes the first delays at which nothing collides and only then looks at the flip. A net that another delay would have saved is turned away with "move the flip later". The second reader's example is a column into a column with a flip 6 ticks on: refused as written, laid out with `delay 2` on the wire. That was so before this entry.

After all of it the test was made again from the start with the tool as it stands. Every count in the table above is the same: 1,853 nets and 1,454,520 runs with none wrong; 380 before; 12 opened, all D; 2,814 laid out before and now; 143 and 174 for the wrong versions; 451 of 647. The kept outputs are of that run. `make check` exits 0.

**Later.** The fallback search now looks at the flip: [The run from the start looks at the flip](native_fallback.md).
