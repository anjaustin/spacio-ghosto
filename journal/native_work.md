# Doing business, ironed out: long runs, pulses that may not come, and four more words

**Design, predictions and decision rules, written 23 December 2026 before any of this was written into the tool or run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The net tool](native_net.md) lays out a net written in a few lines. Three things were left in the way: one program is 640 ticks; every input must be written down beforehand; and of the parts found so far only the counter and the clock are words in it. This takes the three in turn. What was learned there is used here: a design that sounds right is tried on a few nets first, and what had to change is put under departures.

## What is built

**1. Long runs.** `ticks` may be up to 65,536, and where no `ticks` line is given the tool makes the run long enough for its inputs. The tool runs the whole net by its own lines, cuts the run at ticks where no pulse is inside any grid, and gives the runtime one program for each piece of at most 640 ticks and 2,048 links. The switches the runtime ends one program with are what the next is started from. A wire's pulse that is on its way across a cut is put into the next program as a driven pulse. Nothing is changed in the runtime.

**2. Pulses that may not come.** `maybe TO at T every S times K` is an input whose pulses each may come or not. The timetable must then be the first kind, found without running anything, since that kind does not depend on which pulses come or on what the switches hold. `net --shake N FILE` lays the net out once and then runs it N more times, each with a drawn choice of the maybe pulses and drawn switches in every bare grid.

**3. Four words.**

* `share NAME P Q`: the even rule of [any share](native_anyshare.md). `NAME.in` takes pulses; `NAME.out` is the top site of its accumulator, active on P of every Q. It is started past its warm-up.
* `governor NAME H P`: the design rule of [the governor](native_governor.md), a store of H switches and a period P, even and at least 3H + 6. `NAME.in` is the intake; `NAME.out` is its output site.
* `reset NAME at T`: the rule of [the reset](native_reset.md) on a bare column or row: for each site but the far end, a pulse and one link from the site beyond it. Each step is given max(n - j, 4) ticks, one more than that rule's 3, so that no two of its pulses have one phase.
* `flip NAME at T`: every switch of a part turned over at tick T, from outside, between two programs. [The reversal](native_reverse.md) found that a pulse into the same port then undoes a pulse. It is the host's act, not the rule's, and the tool says so.

Share and governor are written out as grids and wires with their delays fixed. Neither is expected to pass the first kind of check, so each is laid out by running it and is safe from its start only.

## What is measured

Every program on scalar and NEON against the tool's own run, tick by tick, and the switches handed from program to program are the runtime's own. A sample through the Python simulator as one long program.

* **A. Counters in full.** N from 2 to 256, from 0, 2N + 3 pulses at the counter's own spacing. And N = 500, 1,000 and 2,000 with 2N + 3 pulses or as many as 65,000 ticks hold.
* **B. Chains in full.** Every ordered pair A, B from 2 to 12, 2AB + 1 pulses.
* **C. Shaken.** The 20,000 nets of the layout tool with every input a `maybe`, each run 3 more times shaken.
* **D. Shares.** Every P in Q with Q from 2 to 64: 2Q pulses. And each share with Q from 2 to 12 feeding a counter to 3.
* **E. Governors.** H from 1 to 5, P = 3H + 6 made even and that plus 4, as many pulses as the store holds up to 10, at one every 2, 4, 6 and 8 ticks from tick 0.
* **F. Resets.** Columns of 2 to 35 and rows of 2, 3 and 6, each from 20 drawn states.
* **G. Undo.** 2,000 drawn grids of the layout tool's shapes with drawn switches: 1 to 6 pulses at drawn ports 16 ticks apart, a flip, the same pulses in the opposite order, a flip.
* **H. As before.** Every output of native_net.md made again by the new tool.

## Predictions

1. **Every net the tool lays out runs with nothing refused and nothing meeting, in every program of every run**, shaken runs of the first kind included. *Firm.*
2. **A. Every counter carries exactly pulses / N times, rounded down**, all 258, each in more than one program where it is longer than 640 ticks. *Firm.*
3. **B. Every chain's second counter carries exactly pulses / (A x B) times**, all 121, and at 2AB + 1 pulses that is twice. *Firm.*
4. **C. The same nets get the first kind of timetable as before, 14,208, and none of their 42,624 shaken runs is refused or has a meeting.** *Firm.* This is the claim "safe whatever the switches hold" put to the test.
5. **D. Every share is laid out and `out` is active exactly 2P times in 2Q pulses**, all 2,016. *Tentative:* the even rule's delays were chosen for a program with nothing else in it, and the tool may find its phases clash.
6. **D. Feeding a counter to 3, the counter carries (2P) / 3 times rounded down.** *Tentative.*
7. **E. Every governor is laid out at spacing 2 and gives one pulse out for each in**, and the pulses out are P ticks apart where the intake is faster than that. *Tentative.* At the other spacings some will be refused, as that journal found; how many is not predicted.
8. **F. Every reset leaves every site but the far end at 0 in a column and 1 in a row**, 37 lines by 20 states, with the first kind of timetable. *Firm for the switches, tentative for the kind.*
9. **G. Every undo ends with every switch as it started**, 2,000 of 2,000. *Firm.*
10. **H. Every earlier output is the same, byte for byte.** *Firm.*
11. **The runtime agrees with the tool on every program, and Python on every one it runs.** *Firm.*

## What would change the conclusion

* If 1 or 4 fails, the first kind of safe is not what it says and nothing built on it stands.
* If 2 or 3 fails, handing switches from program to program is not sound as built.
* If 5 or 7 fails, those parts cannot yet be ordered by name, and the journal says which sizes work.

## Results

*Run 23 and 24 December 2026. The text above is as frozen: SHA-256 `8e9e0fe7358adea08216dafc33c39fc74a06d8a82bfced7422dcc4fc54663446`.*

All eleven predictions held. One part was run twice: see the departures.

| | Prediction | Result |
|---|---|---|
| 1 | Nothing refused and nothing meeting in any net laid out | **Held.** 22,446 nets laid out, 36,798 programs: refused 0, meeting 0. And 0 in the 42,624 shaken runs of the first kind. |
| 2 | A. Every counter carries pulses / N times | **Held.** 258 of 258, every one at least twice; 222 of them in more than one program, 1,647 programs in all. The counter to 2,000 took 4,003 pulses. |
| 3 | B. Every chain carries pulses / (A x B) times, twice | **Held.** 121 of 121, each twice. |
| 4 | C. The same 14,208 get the first kind of timetable, and none of 42,624 shaken runs is refused or has a meeting | **Held.** 14,208; 42,624 runs with 205,131 pulses: refused 0, meeting 0, runtime differs 0. |
| 5 | D. Every share is laid out and `out` is active 2P times in 2Q pulses | **Held.** 2,016 of 2,016, on the second run. |
| 6 | D. Feeding a counter to 3, it carries (2P) / 3 times | **Held.** 66 of 66. |
| 7 | E. Every governor is laid out at spacing 2 and gives one out for each in, a period apart where the intake is faster | **Held.** 10 of 10 at spacing 2, and also 10 of 10 at 4, 6 and 8. Where the intake is faster than the period, 32 of 32 have their pulses out exactly a period apart. None was refused. |
| 8 | F. Every reset leaves every site but the far end at 0, or 1 in a row | **Held.** 740 of 740, all with the first kind of timetable. |
| 9 | G. Every undo ends with every switch as it started | **Held.** 2,000 of 2,000. |
| 10 | H. Every earlier output is the same, byte for byte | **Held.** The counters, chains, counters started near the top, the 20,000 nets, the Python recount and the examples of native_net.md. |
| 11 | The runtime agrees on every program; Python on every one it runs | **Held.** 22,446 of 22,446 runs on scalar and on NEON, tick by tick. Python: 124 of 124. |

## What is now a line of text

    counter c 200                       # longer than one program: the tool cuts the run and carries the switches
    input c.in at 0 times 403

    share s 3 10                        # 3 pulses out of every 10
    counter c 3
    wire s.out -> c.in

    governor g 4 18                     # a burst in, one out every 18 ticks
    input g.in at 0 every 2 times 10

    column c 8 start a5                 # to 0, whatever it held
    reset c at 0

    maybe a.0 at 0 every 3 times 8      # pulses that may or may not come

The first of these says:

    Laid out: 1 parts, 3 wires, 1 inputs, 4258 ticks in 7 programs, 1209 links.
    Timetable found without running it, in 3 tries: safe whatever the switches hold.
    Ran on the runtime: nothing refused; at rest.
      c: counter to 200, 9 ticks between pulses. 403 pulses in, count 3, 2 carries.

Ten example nets are in `experiments/native/nets/`, and what the tool says of each in `out-work-examples.txt`.

## What each of the three things came to

**Long runs.** A run is cut where no pulse is inside any grid. Every one of the 22,446 runs here could be cut. The runtime's own closing switches start the next program, so the 36,798 programs are each checked on every tick and the hand-over is checked at the end of the run. A run is at most 65,536 ticks; that is the tool's own bound, set by the memory it uses, and nothing in the method.

**Pulses that may not come.** "Safe whatever the switches hold and whichever pulses come" is now tested and not only said: 42,624 runs with drawn switches and a drawn half of the pulses, nothing refused. The other kind of timetable was shaken too, for contrast: of 8,991 runs, 617 were refused and 119 had a meeting. So the two kinds really are two kinds, and the tool is right to say which it gives. What remains true: a pulse that may come still has to keep to a tick that was written down. An input on any tick at all is a `maybe` on every tick, and few nets with wires pass that.

**The words.** Counter, clock, share, governor and reset are parts the rule runs by itself. Flip is not: it is done from outside between two programs, and the tool says so each time.

* The share passes the first kind of check for only 126 of 2,082 nets; the rest are laid out by running. The governor never passes it. Both feed themselves, and the first kind of check has no way to know a part's own wires are safe except a measured contract, which only the counter has so far.
* The governor was refused nowhere here, at any spacing. The journal it comes from saw refusals when a pulse reaches the gate as a lap comes home; with at most 10 pulses from tick 0 that did not arise. The tool would say so if it did.

## Departures and additions

* **The length of a run with no `ticks` line.** The first build made it 640, or 640 past the last input where that input was at tick 640 or later. Part D's first run then had 14 shares whose last pulse was still on its way at tick 640, and 9 of those gave the wrong count for that reason. The rule was changed to "640 past the last input where that is after tick 576" and the listed nets and chains were run again. Every count of parts A, B, E, F and G was the same before and after.
* Seen before the measurements: seven nets by hand, one for each new thing, each of which worked. And the first run of the listed nets, above.
* A governor's period is at most 64 here, the longest delay the tool writes, and its store at most 20. A share's Q is at most 16,384. The searches are given fewer tries in a long run, in proportion; for a run of 640 ticks or less they are as before.
* A share is tried alone, a pulse at a time, for 2Q pulses when the tool reads it, and is refused there if it is ever a whole pulse out. None was.
* Python: every 25th of the listed nets but those with a flip, each as one long program. A net with a flip is more than one program and is not given to it.
* The comparison with one-at-a-time is not made for a net with a reset: its links are single and not standing wires.

## Limits

* **A cut needs a tick with no pulse inside a grid.** Every net here had one within 640 ticks. A net that never has one cannot be run in pieces, and the tool says from which tick.
* **A pulse on any tick is still not served.** A `maybe` is a slot. The governor's own journal found what it would take: a port where a pulse waits a tick, which is a change to the rule.
* **Share and governor are safe from their start only.** Giving them a measured contract, as the counter has, is what would make a net of them safe whatever comes.
* **The undo is the host's.** The reversal journal showed there is none the rule can do cheaply itself.
* The switches are carried by the tool, between programs. Nothing is yet written to disk between runs of the tool.
* Random and small nets, as before; nothing proved.

## Correction, 24 December 2026

Prediction 10 is marked held above. One line was not: see [the share's contract](native_contract.md#a-correction-to-native_workmd). The examples of native_net.md were compared before the default length of a run was changed and not again after; with the tool as committed then, `chain.net` runs 1,240 ticks in 2 programs where `out-net-examples.txt` has 640 in one. Its counts are the same.
