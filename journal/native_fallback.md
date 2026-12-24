# The run from the start looks at the flip

**Design, predictions and decision rules, written 24 December 2026 before any run of the tool on the nets named below.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[A flip when nothing is on its way](native_flip.md) left one thing not fixed. Where the first way is closed, the tool runs the net from its start with one choice of delays after another and takes the first at which nothing collides. Only then did it look at the flip. If something was on its way when the flip was due the net was turned away with "move it later", though another delay might have left the flip at rest.

## What is built

**The run looks at the flip.** In the run from the start, a flip that comes with something on its way stops the run, as a collision does, and the search goes on to another choice of delays. "On its way" is as in the first run of that entry: a pulse in a grid, or in a wire, whether or not the run is long enough to see it delivered. If a wire is carrying the pulse, that wire is the one given a new delay.

**What it says when no choice will do.** If every run stopped at a flip, the tool says the flip comes while a pulse is on its way, with every choice of delays tried. If the runs stopped for different reasons, it says what closed the first way and that running did not find a choice either.

**A guard.** After a net is laid out, either way, its run is looked at once more. A flip not at rest there would mean the tool is at odds with itself; it says so in capitals and exits 3.

The first way is not touched.

## Exploration, with no credit

On practice draws that are not in the test.

* `fallback.py nets DIR 1`, 2,500 nets: the tool as committed (`2f95b8b`) lays out 2,197 and turns 303 away for a flip not at rest. The tool now lays out 2,433: the same 2,197, each with the same line, and 236 of the 303. Of the other 67, the runs stopped for different reasons and the tool says so.
* `flip.py nets DIR 2`, 3,500 nets of the earlier entry's forms: 2,816 laid out before and now, each with the same line; none opened. In those nets the flip is put among the pulses or soon after and no delay helps. 19 nets turned away before for another reason are now turned away for the flip, every run having stopped there.
* A wrong version, which does not count a pulse in a wire when the run looks at a flip: on the first practice draw the guard speaks for 296 nets.

## The test

`fallback.py nets DIR 20261227` writes 2,500 nets, 500 of each form. In each, a delay of 1 on a wire brings its pulse onto a port on the tick another pulse is put there, and a flip follows 3 to 30 ticks on.

| Form | The net |
|---|---|
| P | a site into a column that has a pulse of its own on that tick; one of the two is flipped |
| Q | two sites into one port, their pulses on one tick; the column is flipped |
| R | a site into a counter that has a pulse of its own on that tick; the site is flipped |
| S | a chain of three, the last with a pulse of its own on the tick the chain's would come; one of the three is flipped |
| U | as P, the column's own pulse a maybe |

`fallback.sh BEFORE NOW` gives a line for each net with the whole line of each build. The first run of a net laid out is *sound* if it ends at rest or cut off by the end of the run, both backends of the runtime agree with the tool, and it ends as the same pulses one at a time would wherever the tool can say.

The wrong version is one substitution:

    sed 's/for (unsigned i = 0; i < NW && !RESTLESS; i++)/for (unsigned i = NW; i < NW \&\& !RESTLESS; i++)/' net.c

## Predictions

1. **Opened.** At least 100 of the 2,500 are laid out now and were not before, at least one in each form, and every one of them was turned away before for a flip not at rest.
2. **Nothing else moves.** Every net laid out before is laid out now with the same line.
3. **Sound.** Every net laid out now has a sound first run, and the guard speaks for none.
4. **The test can tell.** With the wrong version the guard speaks for at least one net.
5. **The earlier nets (a check).** For the 3,500 nets of `flip.py nets DIR 20261226`, every net laid out before is laid out now with the same line; what else differs is reported. For the 3,600 nets of `count.py nets DIR 20261225`, none with a flip, every line is the same.

## Decision rules

* If 2 or 3 fails, the change is not committed until that is understood.
* If 1 fails, the gap is smaller than was said, and that is reported.
* If 4 fails, the guard could not have caught a wrong check, and 3 is reported as weaker than it reads.

## What this does not do

* The answer for a net opened here is the weaker one: safe from this start and with these inputs. Nothing is claimed for other switches or for maybe pulses that do not come.
* The search is as before: a new delay for the wire blamed, or for a drawn wire, up to its limit of runs. A net it does not find a choice for may still have one.

## Results, 24 December 2026

The section above is as it was frozen: its 4,990 bytes have SHA-256 `6ab5785370895ad4f14d8ff73763213128560074eee5868bb0385d4355ea47c1`, taken before the nets of the test were written.

| | Prediction | Result |
|---|---|---|
| 1 | At least 100 opened, some in each form, each turned away before for a flip not at rest | **Held.** 255: P 67, Q 59, R 24, S 49, U 56. All 255 were turned away before for a flip not at rest. |
| 2 | Every net laid out before is laid out now with the same line | **Held.** 2,180 of 2,180. |
| 3 | Every net laid out now has a sound first run; the guard speaks for none | **Held.** 2,435 nets, none with a first run that is not sound, the guard silent. |
| 4 | With the wrong version the guard speaks | **Held.** For 311 nets. |
| 5 | The earlier nets (a check) | The 3,500 nets of the flip entry: 2,814 laid out before and now, each with the same line; none opened. 21 turned away before for another reason are now turned away for the flip, every run having stopped there. The 3,600 nets without a flip: every line the same. |

Before, 320 of the 2,500 were turned away for a flip not at rest. Now none is: 255 are laid out, and for the other 65 the runs stopped for different reasons, which the tool says.

`make check` exits 0 with the tool as it stands.

## What is kept

`fallback.py` and `fallback.sh` make the nets and the lines. `out-fallback-nets.txt` has the tool of `2f95b8b` and the tool side by side; `out-fallback-no-wires.txt` the same with the wrong version; `out-fallback-flip-nets.txt` the nets of the flip entry; `out-fallback-tally.txt` the counts of all three, and the line `flip.sh same` gives for the nets without a flip.

## Limits

* The 255 are laid out the weaker way. For 56 of them, form U, a maybe pulse is in the net and nothing is claimed for the runs where it does not come.
* The 65 not laid out were not looked into one by one. Some may have a choice of delays the search did not reach.
* The nets of the test were drawn to have this gap. In the 3,500 nets of the flip entry, drawn without it in mind, the change opens nothing.

## Red team, 24 December 2026

After the results above, the change was read again and given to a reviewer who had the code and not the conclusions. The reviewer drew 19,500 nets of their own and built 5,000 by hand. They found no net laid out with a wrong run, and the guard never spoke. What they did find, and what was done:

**Prediction 2 held in the test and was not true of the change.** Every net of the test laid out before was laid out the first way, so the test could not see the second way move. In the reviewer's hand-built nets, 58 that both builds laid out the second way had different lines: once a run stopped at a flip, the search went a different way from there. *Fixed.* Up to the first run in which nothing collides, the search now makes the runs it made before flips were looked at. If that run has every flip at rest, the net is laid out as before. If not, the search goes on from there, each run stopping at the first flip not at rest. On the reviewer's 5,000: 1,074 laid out by both, each with the same line; 3,926 opened.

**A net with no hope cost the whole limit of runs.** Two of the reviewer's nets went from under a hundredth of a second to 9.63 and 10.59 seconds. *Fixed in part.* A pulse on its way at a flip is *fated* if no wire with a delay still to choose leads to where it is; every run then has it there, and the search stops. Both nets now print 0.00 seconds. A wrong version of that would lose nets, so it was checked: against a build without the early stop, on the 3,500 nets of the flip entry, 347 nets stop early and no net is laid out by one build and not the other. Where the pulse could be moved by a delay and no choice is found, the search still runs to its limit.

**The flip took the place of other reasons.** A net turned away for a governor's contract, with a flip among its pulses, was told to move the flip. *Fixed* by the same change: a net is turned away for the flip only if a run was found in which nothing collides. On the 3,500 nets of the flip entry, the 21 that had changed their reason are back as they were: every net not laid out says what the tool of `2f95b8b` said, with the number of runs added, and `fated` where it stopped early.

**The wrong version of the frozen section could no longer be made.** The line it changes was rewritten. The one now used, with the same meaning (a pulse in a wire is not counted when the run looks at a flip):

    sed 's/s < t; s++)/s > t; s++)/' net.c

**Smaller things.** The line of the flip the last run stopped at was held in a variable that two functions wrote with two meanings; each now hands back its own. A condition that did nothing is gone. The message says how many choices were tried and for what, and says when no choice of delays could help. The guard is marked as a check on the tool.

### With the tool as it stands

The kept outputs are of the tool after these changes; `out-fallback-tally.txt` has the counts.

| | Result |
|---|---|
| 1 | 255 opened: P 67, Q 59, R 24, S 49, U 56, each turned away before for a flip not at rest. As before the red team. |
| 2 | 2,180 of 2,180 laid out with the same line. The other 65 are turned away for the flip, as they were. |
| 3 | 2,435 laid out, none with a first run that is not sound, the guard silent. |
| 4 | With the wrong version above the guard speaks for 311 nets. |
| 5 | The 3,500 nets of the flip entry: 2,814 laid out before and now, each with the same line; none opened; 613 turned away for the flip before and now. The 3,600 nets without a flip: every line the same. |

On the reviewer's 11,500 drawn nets with flips (their draws, not this entry's): 5,401 laid out before, each with the same line now; 123 opened; none lost; no net turned away for a different reason than before. 22 of the nets laid out by both end with a clock or governor still running, which the measure of this entry does not call sound; their lines are the same in both builds. On their 3,000 without a flip every line is the same.

`make check` exits 0.

### Limits added

* **The search is by chance, and the fix cost some of it.** On those 11,500 nets the tool as first written opened 131 (the reviewer's count) and the tool as it stands 123. One of the eight was looked at: the first shape found its delays on run 180,433 of 200,000.
* **The early stop was checked on one draw.** No net of this entry's test stops early; the 347 are in the nets of the flip entry.
* **One free wire has 64 delays and the search still makes 200,000 runs.** That was so before this change, which makes it more common.
* **Not done again after the fixes:** the reviewer's own run. The numbers of this section are from runs made here on their nets.
