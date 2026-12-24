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
