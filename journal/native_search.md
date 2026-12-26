# The short delays first

**Design, predictions and decision rules, written 24 December 2026 before any run of the tool on the nets named below.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The run from the start looks at the flip](native_fallback.md) let the search for delays go on past a flip that was not at rest. Looking at what it then found, on that entry's 2,500 nets and with no credit, showed three things.

* **The nets it lays out are weak in one way.** Of 5,100 runs with the switches shaken, none was refused, none had pulses meet, and 1,212 had the flip not at rest. Few choices of delays work: a median of 3 in 64 with one wire to choose, about 10 in 4,096 with two.
* **Most of what it turns away cannot be laid out.** Of the 65 nets turned away, 62 have no choice of delays that works, every choice having been run.
* **It can be trapped.** The other 3 have choices that work and 200,000 runs did not find one. The search gave a new delay to the wire that was carrying the pulse at the flip, 199,913 times, and the wire that had to change was the one before it.

## What is built

The search starts as before: one run after another, each with a new delay for the wire blamed, until a run in which nothing collides. If every flip is at rest in that run, the net is laid out with it, as before. What comes after is new.

**The short delays first.** If that run has a flip not at rest, or no such run comes, the tool goes through the choices of delays in rounds: every choice with no delay over 1, then those with a delay of 2 and none over, and so on, for as long as the runs of the rounds so far are no more than the limit of runs. It stops after the first round in which a choice works.

**The most slack.** Of the choices of that round that work, it keeps the one with the most *slack*: the fewest ticks of rest before any flip, taken over the flips. The first such choice is kept.

**It says how far it got.** A net not laid out says up to which delay every choice was run. At 64 that is every choice there is, and the tool says none works.

The search that gave a new delay to the wire carrying the pulse is gone. A first try at the trap, a new delay for a drawn wire among those that lead to the pulse, lost 17 nets of 500 on a practice draw of chains of five and was dropped.

## Exploration, with no credit

On practice draws that are not in the test, against the tool as committed (`b253f0a`).

* `search.py nets DIR 1`, 3,500 nets: 3,396 laid out before, 3,413 now; 17 opened (S 11, V 2, Y 4), none lost. Of 332 nets both lay out the second way, all with other delays now, 6,640 shaken runs have the flip not at rest in 1,490 before and 697 now; no net has more now than before; no run is wrong another way.
* Of the 87 not laid out now, the 64 with 1 or 2 wires all say every choice was run, and running every choice with the tool as committed, each written onto the wires, finds none that works.
* A wrong version, which passes over every choice with a delay of 2 on the first wire and still says every choice was run: 13 of the nets it does not lay out have a choice that works.
* 8,500 nets drawn by the reviewer of the earlier entry, 3,000 of them with no flip: 3,825 laid out before, 3,839 now, none lost. On these the shaken runs barely move: flip not at rest in 1,173 before and 1,165 now, wrong another way 900 before and 913 now.

## The test

`search.py nets DIR 20261228` writes 3,500 nets, 500 of each form. P, Q, R, S and U are the forms of the earlier entry, with 1 or 2 wires. V is a chain of four with 3 wires and Y a chain of five with 4, where there are more choices than are all run.

`search.sh BEFORE NOW` gives a line for each net with the line of each build and, where a build lays the net out the second way, what its 20 shaken runs gave. `search.sh truth` runs choices of delays written onto the wires, so that the tool makes one run and does not search: every choice for a net with 1 or 2 wires; for more, the 64 with all wires but the last at 1.

The wrong version is one substitution:

    sed 's/if (longest == most) {/if (longest == most \&\& d[0] != 2) {/' net.c

## Predictions

Before is the tool of `b253f0a` unless said.

1. **Opened, none lost.** At least 5 nets are laid out now and not before. Every net laid out before is laid out now.
2. **As it was where it was.** Every net the tool of `2f95b8b` lays out, from before flips were looked at in the search, is laid out now with the same line.
3. **Sound.** Every net laid out now has a sound first run, as the earlier entry has it, and the guard speaks for none.
4. **Every choice means every choice.** Every net with 1 or 2 wires that is not laid out says every choice was run, and the truth run finds no choice that works for any of them.
5. **More room.** Over the nets both lay out the second way, the shaken runs with the flip not at rest are at least a quarter fewer now than before; no net has more now than before; no run is wrong another way.
6. **The test can tell.** With the wrong version, the truth run finds a choice that works for at least one net it does not lay out.
7. **The earlier nets (a check).** For the nets of `fallback.py nets DIR 20261227`, `flip.py nets DIR 20261226` and `count.py nets DIR 20261225`: every net the tool of `2f95b8b` lays out is laid out now with the same line, and none laid out by `b253f0a` is lost. What else differs is reported.

## Decision rules

* If 2, 3 or 4 fails, or a net is lost in 1, the change is not committed until that is understood.
* If 5 fails, the slack rule is reported as not doing what it is for.
* If 6 fails, 4 is reported as weaker than it reads.

## What this does not do

* The answer for these nets is still the weaker one: safe from this start and with these inputs.
* For a net with more choices than the limit of runs, only the short delays are gone through. A net whose only working choices have a long delay is not found, and before it might have been, by chance.
* Slack is room before a flip. It is not room between pulses, and on nets drawn at random it did not make the shaken runs better.
* A net laid out by the first run in which nothing collides keeps those delays, with whatever slack they have.

## Results, 24 December 2026

The section above is as it was frozen: its 6,260 bytes have SHA-256 `992d62ae53c5690286528f48589a1069560891868401c99c1400a1179145e75b`, taken before the nets of the test were written.

| | Prediction | Result |
|---|---|---|
| 1 | At least 5 opened; none lost | **Held.** 11 opened (S 8, V 1, Y 2). 3,396 laid out before, all laid out now. |
| 2 | Every net the tool of `2f95b8b` lays out is laid out now with the same line | **Held, and the test could not have failed it.** 3,019 of 3,019, every one of them laid out the first way, which this change does not touch. The check in 7 is the one that could tell. |
| 3 | Sound first runs; the guard silent | **Held.** 3,407 nets, none with a first run that is not sound, the guard silent. |
| 4 | With 1 or 2 wires, not laid out means every choice was run, and none works | **Held.** 63 nets, all saying every choice was run; the truth run, 108,864 runs with the tool of `b253f0a`, finds no choice that works for any. |
| 5 | Shaken runs with the flip not at rest at least a quarter fewer; no net with more; none wrong another way | **Held.** 377 nets both lay out the second way, all with other delays now. Of 7,540 shaken runs the flip is not at rest in 1,902 before and 922 now, 52% fewer. No net has more now. No run is wrong another way. |
| 6 | With the wrong version the truth run finds a choice that works | **Held.** For 22 of the 115 nets it does not lay out. |
| 7 | The earlier nets (a check) | See below. |

**The earlier nets.** Against the tool of `2f95b8b`: of the 2,500 nets of the fallback entry 2,180 are laid out by it, of the 3,500 of the flip entry 2,814, of the 3,600 with no flip 3,447; every one is laid out now with the same line. In the last two sets 2,227 of those were laid out the second way, so this is where prediction 2 is tested. Against the tool of `b253f0a`: none lost in any of the three; 3 more of the fallback entry's nets are laid out, the three its search was trapped on; the 255 that entry opened have other delays now. Nets not laid out keep their reason and say how far the delays were gone through. Of the 153 nets with no flip that are not laid out, 142 now say every choice was run and none works.

For the 30 nets of forms V and Y not laid out, the truth run varies one wire only and finds nothing; that does not say there is no choice.

`make check` exits 0 with the tool as it stands.

## What is kept

`search.py` and `search.sh` make the nets, the lines and the truth runs. `out-search-nets.txt` has the tool of `b253f0a` and the tool side by side with their shaken runs; `out-search-truth.txt` the truth run for the nets not laid out; `out-search-skips.txt` and `out-search-skips-truth.txt` the same two for the wrong version; `out-search-tally.txt` the counts of all of these and of the earlier nets.

## Limits

* **Half the shaken runs that went wrong still do.** 922 of 7,540. The delays are the best of a round for slack; the net itself may leave little room.
* **Slack did nothing for nets drawn at random.** That was seen in the exploration and is not tested here.
* **It costs time where nothing is found.** The 153 nets with no flip that are not laid out took 35.7 seconds before and 50.1 now, one after another: the search as it was runs to its limit and then the short delays are gone through.
* **With three wires or more, "not found" is still not "there is none".** Delays up to 58 are all run with three wires, up to 21 with four, up to 11 with five.
* **The collisions' own trap was not looked at.** Before the first run in which nothing collides, the search still gives a new delay only to the wire blamed. Going through the short delays afterwards covers nets of 1 or 2 wires in full, and no more than that.
* Not yet read by anyone else.

## Red team, 25 December 2026: findings, a search built again, and its predictions

**Written before any run of the tool on the nets of the test named below.** Nothing above this section is changed, and this section is not edited after the run; its results follow it.

The entry was read by a reviewer given the code and not its conclusions. The reviewer's nets and counts are the reviewer's; what is measured here says so.

### What held

"Every choice was run and none works" was not broken. A simulator of the reviewer's own, sharing no code with the tool, went through every choice for 347 nets the tool does not lay out, 972,437 choices: none works. Written onto the wires and run by the tool: 98,624 choices for 92 nets with counters, shares, governors and clocks, and 82,816 for 34 with resets, none laid out. A model of the search agreed with the tool on the delays kept, the runs and how far it got for 1,351 nets. No net stopped as fated has a choice that works. 2,300 nets run twice give the same lines. No laid-out net was refused by the runtime.

### What did not

1. **A choice was kept that cannot be cut, and the net turned away.** "Will do" meant nothing collides and every flip is at rest. Whether the run can be cut into programs was looked at afterwards, with no way back. The reviewer's net: delays 2 and 1 kept, `net cannot-cut`, exit 1; delays 2 and 2, of the same round and with the same slack, lay it out.
2. **A choice was kept that ends with a pulse inside a grid**, which the runtime keeps nothing of, where a later delay ends clean. 10 nets of the reviewer's draws; for 8 another choice ends at rest or with a wire's pulse past the end.
3. **Two wires were not always gone through in full**, as the Limits above say they are. The limit of runs shrinks with the length of the run: at 31,251 ticks it is 4,095, one short of the 4,096 choices, and a net whose one working choice is 64 and 64 was turned away saying `delays-up-to 63`.
4. **The first search could spend the whole limit on one wire.** It gave a new delay to the wire blamed and to no other: 200,000 runs over 64 choices at most. With three wires a net with a working choice at 58, 59, 59 was turned away after 395,112 runs, more than the 262,144 choices there are.
5. **"With N choices of delays" counted runs**, repeats and all: 8,064 "choices" of 4,096.
6. **"Found on run N" gave the last run made**, not the run the choice kept was made on: wrong for 47 of 59 nets of one draw.
7. **Time went where nothing could be found**: 200,064 runs for a net with 64 choices.

### What is built

The search is built again, smaller.

* **Graded.** A choice of delays is run from the start. It *will do* if nothing collides and every flip comes with nothing on its way, as before. It then does *well* if the run can be cut into programs and ends with no pulse inside a grid; less well if it can be cut and ends with one inside; least if it cannot be cut. A wire's pulse that falls past the end of the run is as it was, and no fault.
* **Every choice, where they are few enough.** The limit of runs is 262,144, which is every choice for three wires, less in proportion for a run longer than 640 ticks, and never under 4,096, which is every choice for two. Where every choice can be run within it, the rounds of the short delays are the whole search and the first search is not made: no run is made twice.
* **The walk, where they are not.** With more choices than the limit, the first search is made as it was, a new delay for the wire blamed, until a run in which nothing collides; if that does not do well, the rounds follow as far as the limit lets them.
* **The best is kept.** The rounds stop after the first in which a choice does well. Of all the choices run, the one that does best is kept, of those the one with the most slack, of those the first.
* **It says what it did.** "On run N of M" is the run the choice kept was made on, and how many were made. A net not laid out says how many runs and up to which delay every choice was run, and no longer calls runs choices. A net that cannot be cut says the same, so that it is seen that delays were gone through.

### Exploration, with no credit

Against the tool as committed (`a92f4b1`).

* 20,150 nets a reviewer made for the entry on every start, and 2,602 this reviewer made: no net laid out before is turned away now; 1 is opened. Of those laid out both ways with other lines, 60 that ended with a pulse inside now end clean, and 4 still end so. The third way's answer moves both ways with the delays: 50 nets `safe every-start` before are `safe from-this-start` now, and 19 the other way.
* A version with the rounds only and no walk lost 8 of the 20,150, nets with 5 to 10 wires to time. So the walk is kept for those.
* The three draws of `native_starts.md`, 10,600 nets, with the rounds-only version: none lost, none opened.
* `search2.py nets DIR 3`, 2,600 nets of the forms below: 1,960 laid out before and 2,281 now, 321 opened and none lost; 103 ended with a pulse inside before and none now; 141 said `cannot-cut` before and none now. Of the 600 nets with a train, each is laid out if and only if the train can pass.

### The test

`search2.py nets DIR 20270102` writes 2,600 nets. P and S are forms of the entry above: a wire, or two in a chain, into a column with a pulse of its own, and a flip. M is its chain of five or six, 4 or 5 wires. E is a short run in which a pulse a wire brings late can be inside a column at the end. L is a long run with a loop whose wire is the tool's to time. T is a chain of 2 or 3 wires into a site that takes a train of pulses of its own, one a tick, from the first tick the chain's pulse could come: the chain's pulse gets by only if the sum of its delays is past the train, so a train of 126 at most can be passed by 2 wires and of 189 by 3. W is T with 2 wires in a run of 20,000 to 65,536 ticks. E, L, T and W carry five lines that keep the first way out.

`search2.sh BEFORE NOW` gives a line for each net: the line of each build, and what 20 shaken runs of NOW gave. `search2.py truth` writes every choice of delays onto the wires of a net, so that the tool makes one run and does not search, for each net with 1 or 2 wires to time and 2,400 ticks at most that NOW does not lay out or lays out less than well. It is run with the tool of `a92f4b1`.

The wrong version is one substitution, passing over every choice with a delay of 2 on the first wire:

    sed 's/            if (longest == most) {/            if (longest == most \&\& d[0] != 2) {/' net.c

### Predictions

Before is the tool of `a92f4b1`.

1. **Opened, none lost.** Every net laid out before is laid out now. At least 100 are laid out now and not before.
2. **Well.** No net that did well before does less than well now. At least 100 do well now that did not before.
3. **Less than well means no choice does well.** For every net the truth run covers that is laid out less than well or says `cannot-cut`, no choice of delays does well.
4. **Every choice means every choice.** Every net with wires to time, all of whose choices can be run within the limit, that is not laid out says `delays-up-to 64`, unless it says `fated` or that its inputs clash. For every one the truth run covers, no choice of delays is laid out.
5. **The trains.** Every net of T and W whose train can pass is laid out, and no other is.
6. **No run twice.** No net all of whose choices can be run reports more runs than it has choices.
7. **Sound.** Every net laid out has both backends agreeing. No shaken run has the runtime differ, and no tool exits 3.
8. **The test can tell.** With the wrong version, the truth run finds a choice that is laid out for at least one net not laid out, or a net of T or W whose train can pass is not laid out.
9. **The earlier nets (a check).** For the 3,500 nets of `search.py nets DIR 20261228` and the 10,600 of the three draws of `native_starts.md`: none laid out before is turned away now, and every net laid out the first way has the same line. What else differs is reported.
10. **Cost (reported).** The time for one `--line` of each net of the test, before and now. No prediction of how much.
11. `make check` exits 0.

### Decision rules

* If a net is lost in 1 or 9, or 4, 5 or 7 fails, the change is not committed until that is understood.
* If 3 fails, the grading is reported as not doing what it is for.
* If 8 fails, 4 and 5 are reported as weaker than they read.

### What this does not do

* The answer for these nets is still the weaker one: safe from this start and with these inputs.
* With four wires or more to time, "not found" is still not "there is none", and the walk can still spend its runs on one wire.
* The delays are chosen for this start. They are not chosen for the third way, whose answer can go either way with them.
* The first way still chooses its delays without looking at where the run can be cut.

## Results of the red team, 25 December 2026

The file up to the end of the section above is as it was frozen: its 18,957 bytes have SHA-256 `f14a30ccdd8b74d7eda0c7791cf30cb1ae825616d49fcf6f6d0124f692ccc683`, taken before the nets of the test were written. The first 6,260 bytes are still those of the first freeze.

| | Prediction | Result |
|---|---|---|
| 1 | None lost; at least 100 opened | **Held.** 1,989 laid out before, all laid out now; 322 opened (L 138, T 106, W 78). |
| 2 | None does less well; at least 100 do well that did not | **Held.** 420: the 322 opened, and 98 that ended with a pulse inside a grid (E 56, L 42). None the other way. |
| 3 | Less than well means no choice does well | **Held, and the test could not have failed it.** No net of the test is laid out less than well, and none says `cannot-cut`: 98 and 138 before. See below for a check that could. |
| 4 | Not laid out means every choice was run, and none is laid out | **Held.** Of the 2,200 nets whose choices can all be run, 278 are not laid out and every one says `delays-up-to 64`. The truth run covers 91 of them, 332,416 runs with the tool of `a92f4b1`: no choice is laid out for any. |
| 5 | A train net is laid out if and only if its train can pass | **Held.** T: 226 can and 226 are laid out, no other. W: 112 and 112, no other. Before, 120 and 34. |
| 6 | No more runs than choices | **Held.** None of the 2,200. |
| 7 | Sound | **Held.** 2,311 nets laid out, both backends agreeing on each; 46,220 shaken runs, the runtime differing in none, none refused, none meeting; no exit 3. |
| 8 | The test can tell | **Held.** The wrong version loses 8 nets that were laid out before, and the truth run finds a choice that is laid out for 8 of the 99 it covers. |
| 9 | The earlier nets | **Held.** See below. |
| 10 | Cost | See below. |
| 11 | `make check` exits 0 | **Held.** |

**Prediction 3, after the fact.** With no credit: the 20,150 nets of the earlier reviewer have 43 that the tool lays out the second way ending with a pulse inside a grid. For the 16 of them with 1 or 2 wires to time, every choice was written onto the wires and run with the tool of `a92f4b1`, 17,152 runs: none does well.

**The earlier nets.** 14,100 nets, the tool of `a92f4b1` against the tool. None laid out before is turned away, none is opened, and no exit code moves. All 10,098 laid out the first way have the same line. Of the 682 laid out the second way by both with another line, 668 differ in the count of runs alone; the other 14, all of the draw with no flip, have other delays, and of those the count of good starts rose in 3 and fell in 4. The 672 not laid out by either differ in the count of runs alone, and in how far the delays went. The 3,200 nets of `native_cut.md`, run again as that entry ran them: 3,198 lines are the same, and the other 2 are nets not laid out that were run 65 times and are run 64 now.

**Cost.** One `--line` for each of the 2,600 nets, 10 at a time, processor seconds by form, before and now: P 0.9 and 0.9; S 1.3 and 1.3; E 25.1 and 25.8; L 333.6 and 327.5; M 7.6 and 7.6; T 313.2 and 299.7; W 83.0 and 162.1. W costs more because 78 more of its nets are laid out: a net of 38,329 ticks turned away in 0.01 seconds before is laid out in 3.1 now, and one laid out by both takes 1.9 and 1.8. A net with 64 choices that was run 200,064 times before being turned away is run 64 times.

**A departure, and the test run again.** The build that was tested made a whole run again each time a run of the rounds stopped at a flip, and graded choices that could not be kept. Form M took 42 seconds for it, not 7.6. Both were taken out; no answer depends on either. The test was run again with the build as it is now: its 2,600 lines are those of the first run, byte for byte. The kept files and the times above are of this build; the wrong version and the truth runs are of the build first tested.

### What is kept

`search2.py` draws the nets, makes the truth runs and counts; `search2.sh` makes the lines. `out-search2-nets.txt` has the tool of `a92f4b1` and the tool side by side with the shaken runs; `out-search2-truth.txt` the truth run; `out-search2-skips.txt` and `out-search2-skips-truth.txt` the same two for the wrong version; `out-search2-tally.txt` the counts. Four of the reviewer's nets are kept: `nets/delays-that-cut.net`, `nets/delays-that-end-clean.net`, `nets/two-wires-long-run.net` and `nets/three-wires-trapped.net`.

### Limits, after the red team

* **Four wires or more.** The walk is as it was and can still spend its runs on one wire; the rounds then go as far as 22 with four wires and 12 with five. "Not found" is not "there is none".
* **"On run N of M" is checked by nothing here.** The reviewer's model of the search found the fault; no kept test would.
* **The delays are for this start.** The 14 nets above show the third way's count moving both ways with them, and in the exploration 50 nets lost `safe every-start` and 19 gained it.
* **The first way does not look at cutting when it chooses delays.** A net it lays out and cannot cut may have delays that could be.
* **The truth run is the tool's own run**, of an earlier build, with the delays written on. What does not share its code is the reviewer's simulator, and the trains, whose answer is known from how they are made.
* The limits of the first section stand, but for three: two wires are now always gone through in full, three at 640 ticks or fewer, and the collisions' own trap is gone where every choice is run.

## Second red team, 25 December 2026: the fixes reviewed, and a witness kept

Post-hoc: nothing here was predicted. A reviewer was given the tool as of `a1f2ec4` and attacked what the two red-team commits
changed; a second agent wrote `experiments/native/witness.py` from the rule alone, without reading the tool. The reviewer's sanitizer
sweep and its check of searches with 3 to 5 free wires were not finished: the disk filled.

### Found

1. **The search did not count links in a run of 640 ticks or fewer.** A choice with more than 2,048 links in its one program was
   graded as doing well, the search stopped there, and the net was turned away; with all choices run the tool said none could be
   cut, which was false. `nets/one-link-too-many.net`: turned away before, laid out now with 2,048 links on its second run.
2. **A run that ends with a pulse inside a grid printed "cut, and ended, where this run has no pulse inside a grid"**, and two lines
   on that a pulse was still inside. `nets/own-run-ends-inside.net`. The sentences now say this start is not one of the good ones.
   The answer is still `net ok`, exit 0, `end running`: whether it should be turned away is not decided.
3. **Cutting cost.** Each tick a program could not start at was scanned again from the one before. `nets/busy-late.net`: 26.5 s
   before, 0.36 s now. The cutting is now made in one pass from the end of the run, with the reach of each start for its links
   found by two pointers.
4. **A maybe pulse written past the end of the run was counted as a choice**, doubling the starts. Found by the witness on 17 of
   340 nets; every count was the witness's times 2 for each such pulse. `nets/maybe-past-the-end.net`: 32,768 starts before,
   16,384 now, as the witness has it.

### Measured, with the tool as it now is

- The cutting against the reviewer's own (`cuttest.c`, kept outside the repo): 240,000 drawn cases, no mismatch, slowest call
  0.0014 s.
- `search2.py nets DIR 20270102` (2,600 nets) and `cut.py nets DIR 1` (3,200 nets): no `--line` output or exit code differs from
  `a1f2ec4`'s tool; on the 3,200, no `--starts` output differs. Wall time on 8 processes, 2,600 nets: 244.9 s before, 132.9 s now.
- `check.py` (the tool against the witness, 429 nets, 271 with every start run, 45 with their own start alone): none fails. With
  `a1f2ec4`'s tool: 1 fails, the maybe pulse. With the two wrong versions of the cut experiment, before the four nets above were
  added: 7 and 6 of 425 fail.
- Address and undefined-behaviour sanitizers, 66 runs over the kept nets and four of the reviewer's: no report. `make check`: exit 0.

### Limits

- `check.py` does not catch finding 1: the witness knows no limit of links, and a net wrongly turned away is passed over.
- On one drawn net the tool's `flip-not-at-rest` count (8) matched neither reading of the witness's (0 or 128). The tool's counts
  of what went wrong overlap and are not compared; only the count of good starts is. Not explained.
- The reviewer could not break: the proof of rest (933 nets shaken), agreement between modes (480 nets), the search with one free
  wire against all 64 delays (309 nets).
- `make check` does not run `check.py`.

## Red team of the second red team, 25 December 2026

Post-hoc. A reviewer was given `8ccf4ee` and attacked the cutting, the grading by links, the maybe pulses, the sentences, `check.py`,
`witness.py` and the section above.

### Not broken

- The cutting against the reviewer's own brute-force search over all cuttings: 2,500,000 cases with the limits shrunk to 7 ticks and
  5 links, 6,200 with the real limits and runs up to 65,536 ticks, 600,620 under the sanitizers: no mismatch, no report.
- Grading by links: of 829 runs of one program laid out, none has more than 2,048 links; on 70 nets with one free wire the answer
  was the best of all 64 delays.
- Maybe pulses: the counts of starts and pulses match the net's text on 1,008 nets with `--starts` and 389 with `--every`.
- `witness.py`: seven cases worked by hand agree.
- The tool against `a1f2ec4`'s on 2,800 drawn nets: every difference is a maybe pulse past the end or the grading by links.

### Found, and what was done

1. **`check.py` passed a tool that exits 3**: it was counted as not laid out. With a version in which a flip no longer forced a cut,
   153 nets exited 3 and none failed. Now exit 3 fails.
2. **`check.py` compared no count of good starts where the run had more than 2,048 links in all**, 15 of 271 nets. Now the tool's
   count must there be no more than the witness's, which knows no limit of links.
3. **The ticks the programs end on were compared only for proved nets.** Now, for every net: no pulse of the net's own run is
   inside at one, each program is 2 to 640 ticks, and every flip starts one.
4. **A wire line set in from the margin** passed the net over, and **a name with a hyphen** failed a net that was right. Both read now.
5. **The sentence for too many starts to run** still said only other switches might have no place to end, of a run that itself
   ended with a pulse inside; and a run of one program was said to be cut. `net.c` now says which of the four it is.
6. **`safe every-start` was compared on no net**: none of the 429 was one. `nets/every-start-by-running.net` is.
7. **Finding 1 of the section above was not caught by `check.py`.** A net with the line `# check: laid out` must now be laid out;
   `nets/one-link-too-many.net` has it.

The reviewer's wrong versions of the tool, with `check.py` as it now is, of 429 nets: maybe pulses past the end counted, 1 fails;
no rest asked where a program ends, 40; no limit of links in the cutting, 2; flips not cut, 153; the runtime always said to
differ, 308; an end with a pulse inside counted good, 50; cut ticks printed one early, 170; links not graded, 0 of 429 and, with the
net of finding 7, 1.

### Corrections to the section above

- "No `--line` output differs" is of the 5,800 drawn nets. On `nets/busy-late.net` the line was `cannot-cut tick 64001` and is
  `cannot-cut tick 64000`: the tick named when a run cannot be cut is now the one the longest programs get to and no further.
- The wall times 244.9 s and 132.9 s were of one run each, with other work on the machine, and were not reproduced: the reviewer
  measured 96.1 s before and 92.9 s now. Only the times of `nets/busy-late.net` were (26.1 s before; 0.28 to 0.32 s now).
- The `flip-not-at-rest` count that matched neither reading is explained: with `--starts` each start is run with the links laid
  out for the run shown, so a pulse with no link is not delivered and is counted under `unlinked`, never as good; the witness runs
  the net itself.
- "17 of 340 nets", the 240,000 cases and "7 and 6 of 425" rest on files kept outside the repo and cannot be made again from it.

### Measured, with the tool and `check.py` as they now are

- `check.py`: 430 nets, 272 with every start run, none fails.
- The 5,800 drawn nets: no `--line` output or exit code differs from `8ccf4ee`'s.
- Sanitizers, 147 runs over the kept nets and the reviewer's in three modes: no report. `make check`: exit 0.

### Limits

- Searches with three or more free wires near the limit of links were not checked against all choices.
- `check.py` reads none of the long form's sentences but the delays and the ticks the programs end on.
- `make check` does not run `check.py`.
