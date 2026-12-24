# Counters and shares that count

**Design, predictions and decision rules, written 24 December 2026 before any run of the tool on the nets named below.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The governor's interface as its contract](native_interface.md) ended with this limit: a pulse a wire brings is taken as one that may or may not come, each on its own. So a counter to 3 was read as if any pulse into it could bring a carry, and any two of its carries could both come. Neither is so. A counter counts: that is what it is for, and its contract already measures it. The tool did not use it, and nets that are safe were laid out only by running them.

The red team of that entry looked at how much this costs, on nets already used there (exploration, no credit): of 642 nets with a governor that were laid out only by running, 371 had no run that went wrong, over every choice of their maybe pulses and 50 shaken runs each.

## What is built

**What a counter's contract already says.** The tool measures each counter alone when it reads it: the carry comes on every Nth pulse in and on no other; pulses in must be a gap apart, the gap being one more than the longest any pulse takes; and the carry comes a fixed few ticks after its pulse. A share is measured the same way, and gives P outputs for every Q pulses in.

**Two things follow, and the tool now uses both.**

* *Rare.* From one carry to the next a counter takes N pulses in. From one output of a share to the next it takes some least number of pulses, which the tool now measures when it tries the share alone. Call that number R. The pulses in are a gap G apart at least. A carry or output comes one of a few ticks after its pulse; let the first and last of those be S ticks apart. Then two carries, or two outputs, are never both there closer than R x G - S ticks.
* *Lead.* The first carry needs N pulses in, less what the counter starts at; the first output of a share needs a number the tool measures. Call it L. A pulse into the part that comes sooner than (L - 1) x G ticks after the first tick any pulse could go in cannot be the one that brings the first carry or output, so it brings none.

**Where the tool uses them.** *Rare:* where two pulses that one wire could bring into one place are compared, in a counter or share that needs its pulses a gap apart, and in a governor, where the question is whether a pulse could reach the gate as a lap comes home. The governor's check keeps, for each tick the last output could have been on, which of the last 63 pulses could have been the last one taken; a pulse that can never come together with every one of those cannot follow. *Lead:* where the tool passes pulses on along wires. If a pulse that could go in is found later at an earlier tick than any before, every pulse is passed on again.

Nothing else changes. A net with a flip of a counter gets neither: a flip is done from outside and the count is not kept.

**The argument that it is sound** is by time: the first thing to go wrong in a run would have to come after a contract was already broken, and the tool turns away every net where a contract could be broken. It is an argument and not a proof. The test below is what is claimed.

## Exploration, with no credit

All on nets that are not in the test.

* The 2,000 N nets of the earlier entry: the tool as committed (`ca67333`) lays 1,127 out the first way; with *rare* alone 1,190; with both, 1,299. All 172 gained are clean over every choice and 50 shaken runs.
* A practice draw of the test's own nets, `count.py nets DIR 1`: 1,519 of 3,600 laid out the first way before and 2,212 now, none lost; 3,492,654 runs of every choice and 44,240 shaken runs of those, none wrong.
* Two wrong versions of the tool, on the same practice draw. One with *rare* a tick too generous (`<=` for `<`): 20 nets laid out the first way had a run that went wrong. One that does not pass pulses on again: 127, all in form F. In a first practice draw form F always wrote the early pulses first, and the second wrong version was not caught; the form now writes them in either order.
* Every earlier kept output, made again with this tool: 60,288 lines. 438 go from "found by running" to the first way. 2,194 differ only in having fewer links, since the tool writes a link only where a pulse could come. The other 57,656 are the same. None goes the other way.

## The test

`count.py nets DIR 20261225` writes 3,600 nets, 600 of each form. Governors are drawn from stores and periods (1, 10), (2, 14), (3, 20), (4, 20), (5, 24). Every net has at most 14 maybe pulses, so every choice of them can be run.

| Form | The net |
|---|---|
| A | a counter into a governor into a column |
| B | a share into a governor into a counter |
| C | a counter into a counter into a governor |
| D | a counter into a share into a counter, with no governor |
| E | as A, with some of the counter's pulses sure to come and some not |
| F | two counters and a governor, the second counter also with pulses of its own, later than the first one's or among them, written before or after |

`count.sh` gives a line for each net: what the tool as committed in `ca67333` says, what the tool now says, and, where the tool now lays it out the first way, a run for every choice of its maybe pulses and 20 shaken runs. A run is *wrong* if it is refused, two pulses meet, the runtime differs from the tool on either backend, a governor's output is not as its interface says, or a link that was needed is not there.

The two wrong versions are made from the tool by one substitution each and run the same way:

    sed 's/between < sooner(from, from->rare)/between <= sooner(from, from->rare)/' net.c
    sed 's/unsigned head = REDO ? 0 : \*from;/unsigned head = *from;/' net.c

## Predictions

1. **Sound.** No net the tool lays out the first way has a wrong run: not over every choice, not shaken. The runtime is asked about every one of those runs.
2. **Nothing lost.** Every net laid out the first way before is laid out the first way now, and every net laid out at all before is laid out now.
3. **Something gained.** At least 400 of the 3,600 are laid out the first way now and were not before, and at least one in each of the six forms.
4. **The test can tell.** The version a tick too generous lays out the first way at least one net with a wrong run. So does the version that does not pass pulses on again, and that one differs from the tool in form F only.
5. **The earlier outputs.** Made again with the tool as it will be committed, the 60,288 earlier lines are as in exploration: every line that is not the same either differs only in its number of links, or was found by running and is now laid out the first way; and no line laid out the first way has a wrong run in the runs that line carries. This was seen in exploration with this tool, so it is a check and earns no credit as a prediction.
6. **A second witness.** The first 300 gained nets, as programs, run in `layout.py` with the result the tool gives: 300 of 300.

## Decision rules

* If 1 fails, the rule is not sound as built. It is taken out of the tool, and the net that shows it is kept as an example.
* If 2 fails, the change does more than it says, and is not committed until that is understood.
* If 3 fails, the numbers are reported as they are, and the change is kept only if 1 and 2 hold.
* If 4 fails, the test could not have caught a wrong rule, and 1 is reported as weaker than it reads.
* If 6 fails, the tool and the second witness differ and nothing is claimed until that is resolved.

## What this does not do

* It does not count across parts. Each counter or share is taken alone: what is known is how rarely it gives, not which of its pulses will.
* A pulse a wire brings is still never sure to come, even when every pulse behind it is.
* A grid has no contract of this kind. A wire from the top of a bare grid is as before.
* The governor's check remembers the last 63 pulses. A pulse further back is taken as one that could come together with any other.

## Results, 24 December 2026

The section above is as it was frozen: its first 8,096 bytes have SHA-256 `df34e2961b4faec93cef4dfc734dbcae8561a8982543b55726064951bb5d09bc`, taken before the nets of the test were written.

| | Prediction | Result |
|---|---|---|
| 1 | No net laid out the first way has a wrong run | **Held.** 2,181 nets; 3,829,736 runs of every choice, up to 16,384 a net, and 43,620 shaken runs; none wrong. The runtime was asked about every one. |
| 2 | Nothing lost | **Held.** All 1,475 nets laid out the first way before are now; 3,447 laid out at all before and now. |
| 3 | At least 400 gained, some in each form | **Held.** 706: A 147, B 72, C 91, D 126, E 141, F 129. |
| 4 | The test can tell a wrong rule | **Held.** A tick too generous: 16 nets laid out the first way have a wrong run (A 2, D 4, F 10). Pulses not passed on again: 120, all in form F, and its lines for forms A to E are those of the tool. |
| 5 | The earlier outputs (a check, no credit) | As in exploration, line for line: of 60,288 lines, 57,656 the same, 2,194 with fewer links only, 438 found by running before and laid out the first way now, none the other way; no line laid out the first way carries a wrong run. |
| 6 | Second witness | **Held.** 300 of 300 in `layout.py`. |

By form, nets of 600 laid out the first way, before and now: A 240 and 387; B 341 and 413; C 178 and 269; D 381 and 507; E 68 and 209; F 267 and 396. In all, 1,475 and 2,181 of 3,600.

`make check` exits 0 with the tool as committed.

## What is kept

`count.py` and `count.sh` make the nets and the lines. `out-count-nets.txt` is the tool's 3,600 lines; `out-count-generous.txt` and `out-count-no-again.txt` those of the two wrong versions; `out-count-tally.txt` the counts of all three; `out-count-earlier.txt` the comparison with the earlier outputs; `out-count-python.txt` the second witness. "Before" is `net.c` of commit `ca67333`, built the same way.

The earlier entries' kept outputs are left as they were made. With this tool 2,632 of their lines come out differently, as counted above, so `again.sh` of the interface entry no longer says "same" for four of them; `count.py earlier` is the comparison that holds now.

## Limits

* Measured, not proved. The argument by time above is the reason to expect it; the 3.8 million runs are what is claimed.
* 1,266 of the 3,447 nets laid out are still laid out only by running. How many of those are safe on every choice was not measured here.
* The test's nets have one wire into each part that counts. Two wires into one counter were not drawn.
* The limits listed under "What this does not do" stand.

## Red team, 24 December 2026

Commit `cec040e` was read against its intent by me and by a second reader given the code and not my conclusions. Neither found a net that the change makes the tool call safe when it is not. What was found:

**1. A wrong run in the two wrong versions is always a missing link.** In `out-count-generous.txt` and `out-count-no-again.txt` every wrong run is one where a wire's source was active and the tool had written no link for it: 16 nets and 120. None is refused, none has two pulses meet. That is a real fault, a pulse the net should carry is dropped, but prediction 4 reads as if runs clashed, and they did not.

**2. One figure in the frozen exploration is of an earlier form of the rule.** "With *rare* alone 1,190" was measured when *rare* was (R - 1) x G ticks, before it became R x G - S. The figure for the rule as built was not taken. The 1,299 with both is of the rule as built.

**3. The S in R x G - S is caution that no net was found to need.** For a counter S is 0: the carry comes a fixed number of ticks after its pulse. Only some shares have more. The second reader ran a version without it on 2,307 nets with shares and found no wrong run. It is kept because the argument needs it, and nothing here measures what it costs. Their nets are not kept and earn no credit.

**4. How a share's R is measured, made firmer.** The trial runs 2 Q pulses; the distance from the last output round to the first is now counted as well, and a share that ever gave two outputs for one pulse would get no R. Neither changes any share tried: the second reader measured all 19,900 shares with Q to 200 over 6 Q pulses and the tool's R and L were right for every one.

**5. In the code.** The first tick a pulse could go in was kept for every grid and is now kept only where it is used. A comment said L was the number of pulses before the first carry; it is which pulse brings it. `count.py` now counts a net laid out the first way whose runs are not in its line, so a tool that failed without a word could not pass as clean: 0 in all three files.

**6. Found, and older than this entry: a flip in a net with maybe pulses.** The tool checks that a flip comes when nothing is on its way in the run where every pulse comes. With some pulses left out, something can be on its way at that tick, and the flip cannot be done as written. In 600 drawn nets of a bare grid with maybe pulses and a flip, 453 were laid out the first way and 74 of those had a choice like that. And the second reader's net with a flipped counter was laid out the first way by this tool and by the one before it, with a link missing in 2,730 of its 8,192 choices: a flipped counter is not the counter its contract measured. Neither is fixed here. The nets are not kept. Until it is fixed, "safe whichever pulses come" should not be read as covering a net with a flip.

After the changes of 4 and 5 the test was made again from the start, and all three kept outputs are the same byte for byte. The tool's line is also the same for the 3,600 practice nets and the 7,660 nets of the interface entry. The comparison with the earlier outputs above was made with the tool of `cec040e` and was not made again. `make check` exits 0.
