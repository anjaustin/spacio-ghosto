# The governor's interface as its contract

**Design, predictions and decision rules, written 24 December 2026 before any run of the tool on the nets named below.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[A contract for the share](native_contract.md) ended with the governor outside the tool's stronger answer: "The governor has no contract, and what would give it one is not known." The contracts the tool had are measured one pulse at a time, each pulse over before the next goes in. A governor is for taking pulses faster than it lets them out, so that kind of contract cannot be measured for it.

The direction for this entry was given in one sentence: the governor's interface should be the contract.

[The governor's own journal](native_governor.md) already states that interface, as a model, and found the runtime keeps to it: what the governor takes, and what it then gives. This entry makes that the contract the tool works from.

## What is built

**The interface.** For a governor with a store of H and a period P:

* *What it takes.* Pulses at its `.in`, on ticks that are all even or all odd. Never a pulse that would reach its gate on the tick a lap comes home: that is a pulse going in exactly P ticks after an output that nothing has followed. Never more than it holds: when a pulse goes in, the pulses that went in before it and are not yet out are at most 2^H - 1.
* *What it gives.* Every pulse out once. The first is out H + 1 ticks after it went in. Each later one is out P ticks after the one before, or H + 1 ticks after it went in, whichever is later.

**When the tool reads a governor** it runs it alone, twice: filled with 2^H pulses 2 ticks apart from rest, and the same after one pulse has been through. For H of 10 or more it uses 1,024 pulses and the contract holds 1,023. If both runs are as the interface says, nothing is refused, and the sources of its own wires are active only where the contract says they can be, the governor is under contract. If not, it is built without one, as before.

**When the tool lays a net out** it has, for each governor under contract, the ticks on which a pulse could go in. A pulse of an `input` line is sure to come. A pulse of a `maybe` line, or one a wire brings, may come or not. The tool goes through the ticks in order, keeping the set of ticks on which the last output could have been, over every choice of the pulses that are not sure. If on any choice a pulse would reach the gate as a lap comes home, the net is not laid out this way, and the tool says which pulse. It checks the store with every pulse coming. It checks that the ticks are of one parity. If all three hold, every tick an output could come on is known, and links are written for the governor's own wires on those ticks and for the wires that leave its `.out`.

So the tool's first kind of answer, "safe whatever the switches hold and whichever of the maybe pulses come", now covers a governor. Where the interface is not kept the tool falls back to running the net, as before, and says so.

**When a net is run** the tool now also says, of each governor, whether its outputs came on the ticks the interface gives for the pulses that went in. And it counts every time a wire's source was active with no link written for it; in a net laid out the first way that must be none.

**When a net is turned away by a governor's contract** and has no delay left for the tool to choose, the tool runs it as it is written and says whether the runtime refuses it.

## Exploration, declared

Run before this section was written. It earns no credit.

* **The governor alone, in a throwaway script with its own few lines for the rule**, at (H, P) = (1, 10), (2, 12), (2, 14), (3, 16), (3, 20), (3, 22), (4, 18), (5, 22) and (6, 24). Filled 2 ticks apart from tick 0 and again from tick 1, the first number of pulses at which it was not as the model: 4, 6, 6, 11, 10, -, 19, 37, and none up to 70 at (6, 24); the same from tick 1 as from tick 0. (3, 22) was not filled this way.
* **About 2,700 drawn streams on even ticks at each of six of those sizes**: every stream in which no pulse went in with more than 2^H - 1 before it not yet out, and in which the model's two times were never equal, was as the model. With one more than that, some were and some were not. So the limit the contract uses is safe in these and is not the largest that works.
* **Where the sources of the governor's wires were active**, in about 3,000 such streams at each of seven sizes: the output only on its own ticks; the top of the column of two only 1 and 3 ticks after an output; the intake only on a pulse in or b + 2 ticks after an output.
* **The tool as built, on 3,000 drawn streams** into a governor alone at (3, 16), (2, 12), (4, 18) and (1, 10), each pulse sure or not, against the script trying every choice: 1,698 with no choice that breaks the interface, and the tool gave all 1,698 the first kind of answer; 1,302 with one, and it gave none of them that. The 1,698 were each run 20 more times shaken: nothing refused, nothing off the interface.
* **600 drawn nets of the four forms of part N below**, at the five sizes of the earlier journals: 267 laid out the first way, 271 by running, 62 not. The 267 were each shaken 10 times: nothing refused, no meeting, nothing off the interface.
* **About twenty nets by hand**, among them `governor g 4 18` with pulses at ticks 0 and 18 only, which the tool turned away and the runtime refused on tick 22.
* The tool was changed during this: at first the run as written did not show the runtime the link that is refused, and it was confined to one program. Both were mended before this section was written.
* **The nets of the test were written before this section**, by `work.py`, which does not run the tool. Its counts of what trying every choice says were seen: in H, 2,528 safe, 812 at the gate, 471 over, 189 of both parities; in K, 523 safe and 25 over. No net of the test was given to the tool.

## What is measured

Sizes **held out**: (H, P) = (1, 12), (2, 18), (3, 18), (4, 24), (5, 28), (6, 26), (7, 28) and (8, 30). None was run in exploration, in any form.

* **H. Streams into a governor alone.** 4,000 drawn at the first five sizes: 1 to 12 pulses, each sure or not at even odds, on even ticks, half with gaps of 2 to 6 and half with gaps up to 2P; one stream in ten may have pulses moved to odd ticks. `work.py` tries every choice of the pulses that are not sure, with its own lines for the interface, and writes down whether any breaks it. Each net is then run 20 more times shaken.
* **W. Witnesses.** For each of the 812 nets of H in which some choice ends at the gate, that choice alone as a net of sure pulses, ending with the pulse that reaches the gate.
* **K. Filling.** At all eight sizes, pulses sure to come at spacings 2, 4, 6 and 8, for 1 to 16 pulses and for half the store, one short of 2^H, and 2^H to 2^H + 4: 548 nets, the longest 7,864 ticks.
* **N. A governor among other parts.** 2,000 drawn nets at the first five sizes, every input a maybe, of four forms: a column or grid into a governor into a counter; a share into a governor into a counter; a governor into a governor; a counter's carry into a governor into a column. Each run 10 more times shaken.
* **E and V again.** The 40 governor nets of native_work.md and the 10 of native_contract.md, the latter shaken 20 times.
* **V as it was.** The same 10 with a copy of the tool in which the governor's contract is switched off by one changed line, shaken 500 times, to see what the 5,000 added runs of native_contract.md were runs of.
* **Everything else again.** Every other output of native_net.md, native_work.md and native_contract.md by the changed tool.
* **Python.** The first 300 nets of N that lay out, as programs for `layout.py`.

## Predictions

1. **Every governor of the test is under contract when read**, at all eight sizes. *Tentative* for stores of 6, 7 and 8; *firm* for the rest.
2. **H: the tool gives the first kind of answer exactly when no choice breaks the interface**: to 2,528 nets and to no other. *Firm.*
3. **H: no shaken run of those is refused, has a meeting, has a wire active with no link, or is off the interface.** 50,560 runs. *Firm.*
4. **W: every one of the 812 is turned away for the gate, is refused when run as written, and the runtime refuses it too**, scalar and NEON. *Firm.*
5. **K: the tool gives the first kind of answer exactly to the 523**, and in all 523 every pulse is out on the tick the interface gives. *Firm* for stores up to 5, *tentative* above.
6. **N: no shaken run of a net laid out the first way is refused, has a meeting, has a wire active with no link, or is off the interface.** *Firm.* **At least 35 in 100 of the 2,000 are laid out the first way.** *Tentative.*
7. **E: all 40 are now laid out the first way, with every count as before. V: 9 of the 10 are; the tenth, (4, 18), is turned away for the gate** and laid out by running as before. *Firm.*
8. **V as it was: nothing is refused, and in at least a quarter of the shaken runs the governor is not out as its interface says.** *Tentative.* If so, the 5,000 clean runs of native_contract.md were in good part runs with links missing, and what that journal said of them needs correcting.
9. **Every other earlier output is the same, byte for byte**, but for the governor's own lines in E, V and the examples. *Firm.*
10. **The runtime agrees with the tool on every program**, scalar and NEON. *Firm.*
11. **Python agrees on all 300.** *Firm.*

Not predicted, and reported: how the nets not laid out the first way divide; how many of K's 25 turned away are out as the interface says anyway; the links.

## What would change the conclusion

* If 2 fails with the tool giving the first kind of answer to a net some choice breaks, the tool is unsound and nothing it says of a governor stands until that is understood.
* If 2 fails only the other way, the tool is too cautious, and by how much is reported.
* If 3 or 6 fails, the interface is not a contract: something the tool does not look at matters. The run that fails is printed.
* If 4 fails, the tool turns away what the runtime would run, and "exactly" in this entry's claim is wrong.
* If 1 or 5 fails at stores of 6 to 8, the design rule or the interface does not reach those sizes, and the contract is claimed only where it was seen to hold.
* If 10 fails anywhere, nothing here stands until it is understood.

## Results

*Run 24 December 2026. The text above is as frozen: SHA-256 `1a09841d5769e61071220cadad7d17276d1800cf90c83332f12e69adcf1e64e1` over its 10,500 bytes.*

All eleven predictions held as the tool was frozen. One change was made after the run, for nets where a governor feeds a counter; it is set out below with the numbers before and after.

| | Prediction | Result |
|---|---|---|
| 1 | Every governor of the test is under contract when read | **Held.** All eight sizes. Of the 7,360 lines, the 5,465 for nets laid out say so, and the other 1,895 give the contract's reason for turning the net away, which the tool gives only for a governor under contract. |
| 2 | H: the first kind of answer exactly when no choice breaks the interface | **Held.** 2,528 nets with no breaking choice, and the tool gave the first kind of answer to those 2,528 and to none of the other 1,472. |
| 3 | H: no shaken run of those goes wrong | **Held.** 50,560 runs, 200,786 pulses: refused 0, meeting 0, a wire active with no link 0, off the interface 0. |
| 4 | W: every witness is turned away for the gate, refused as written, and refused by the runtime | **Held.** 812 of 812, scalar and NEON. |
| 5 | K: the first kind of answer exactly to the 523, each out as the interface says | **Held.** 523 of 523, the 276 at stores of 6, 7 and 8 among them; none of the other 25. |
| 6 | N: no shaken run of a net laid out the first way goes wrong; at least 35 in 100 laid out so | **Held.** 875 of 2,000 laid out the first way, 43.75 in 100. Their 8,750 shaken runs: refused 0, meeting 0, no link 0, off the interface 0. |
| 7 | E: all 40 the first way, counts as before. V: 9 of 10, the tenth turned away for the gate | **Held.** E: 40 of 40, every line the same but for the kind of timetable, the tries, runs and links, and the two new fields. V: 9 the first way; (4, 18) by running. |
| 8 | V as it was: nothing refused, and at least a quarter of the shaken runs not as the interface | **Held.** 5,000 runs, refused 0. In 1,578, 31.6 in 100, the governor was not out as its interface says. |
| 9 | Every other earlier output the same, byte for byte | **Held.** 46,328 lines of nine outputs. |
| 10 | The runtime agrees with the tool on every program | **Held.** Every run above, scalar and NEON. |
| 11 | Python agrees on all 300 | **Held.** 300 of 300. |

## What the contract is worth

**The tool's answer is exact against the interface.** In 4,000 drawn streams it said "safe whichever pulses come" for every stream in which no choice of the maybe pulses breaks the interface, and for no stream in which one does. `work.py` tried every choice with its own lines, 1 to 1,024 choices a net; the tool goes through the ticks once.

**What it turns away, the runtime refuses.** For each of the 812 streams with a choice that ends at the gate, that choice was written out as a net of its own. The tool turned every one away, ran it as written, and the runtime refused it on the tick the tool named. Of the 1,472 streams not given the first kind of answer, 864 could not be laid out by running either, and all 864 are refused by the runtime as written, with every maybe pulse coming.

**What it lets through, held.** 59,310 shaken runs of nets laid out under the contract in the frozen run, 61,830 after the change below. None was refused, none had two pulses meet, none had a wire's source active where no link was written, and in none did a governor's output come on a tick other than the one its interface gives.

**It reaches sizes it was never tried at.** Stores of 6, 7 and 8 were run for the first time in this test: 276 nets of up to 260 pulses and 10,004 ticks, in up to 16 programs of the runtime. All were out as the interface says.

**The limit on the store is safe and not tight.** Of the 25 filling streams turned away for holding too much, 12 are refused by the runtime as written, 10 run but are not out as the interface says, and 3 run and are out as it says. The contract allows 2^H - 1 held when a pulse goes in; in those 3 the governor took one more.

## The change after the run

A governor's output could come on many ticks, depending on which pulses came. Where its output fed a counter, the check held every pair of those ticks apart by the counter's own spacing, and called two that were closer a clash. But by its interface no two outputs of a governor are less than a period apart: two possible ticks closer than that are one output or the other, never both.

The check now takes them so, for a wire that leaves a governor's output. That is the whole change. It was made after seeing that the example `burst.net`, written for this entry, was being laid out by running.

| N, 2,000 nets | As frozen | After the change |
|---|---:|---:|
| Laid out the first way | 875 | 1,127 |
| ... a column or grid into a governor into a counter | 206 | 354 |
| ... a share into a governor into a counter | 242 | 346 |
| ... a governor into a governor | 207 | 207 |
| ... a counter into a governor into a column | 220 | 220 |
| Laid out by running | 918 | 666 |
| Not laid out | 207 | 207 |
| Shaken runs of those laid out the first way | 8,750 | 11,270 |
| ... refused, meeting, no link, or off the interface | 0 | 0 |

H, K, W, E and V came out the same line for line after the change. The frozen run's N is in `out-interface-first.txt`. The numbers after the change were not predicted.

Of the 207 nets of N not laid out at all, 188 were turned away for the gate and 19 for pulses on ticks of both parities. Of the nets laid out by running and then shaken, 5 of 6,660 runs were refused: those nets are safe from their start only, and the tool says so.

## A correction to native_contract.md

That journal said of the governor: "5,200 runs with a drawn half of the pulses left out were all clean." None was refused, and that is all "clean" meant. A net laid out by running has links only on the ticks its wires fired in that one run. Leave a pulse out and the governor's own wires fire on other ticks, where no link was written, and their pulses are not delivered. So in many of those runs the thing being shaken was not a working governor.

Measured here, with the contract switched off in a copy of the tool by one changed line so that the ten nets are laid out by running as they were then: 5,000 runs, none refused, and in 1,578 the governor's outputs were not on the ticks its interface gives. The 5,000 runs of that journal were of the same ten nets, and the draws here put in the same number of pulses for each net as they did there.

The same ten nets under the contract: nine are laid out the first way, and in their 180 shaken runs every output is on its tick. The tenth, (4, 18) with ten maybe pulses 2 ticks apart, the tool turns away: its first and last pulses are 18 ticks apart, and if only those two come the second reaches the gate as the first one's lap comes home. That net of two pulses is refused by the runtime on tick 22. In 520 shaken runs of ten maybe pulses native_contract.md never drew that choice; it is 1 in 1,024.

So that journal's fourth prediction, that some shaken run of a governor is refused, was marked failed on runs that did not find the one choice that is, and a third of which were not runs of a working governor. As a statement about the governor it is right at (4, 18): there is a choice the runtime refuses. The tool now finds it without running anything.

## What this shows

* **An interface can be a contract.** The governor has no contract of the one-pulse-at-a-time kind and cannot have one. What it has is a statement of what it takes and what it gives, and the tool can decide from that statement alone, for every choice of the pulses that may or may not come, whether a net keeps to it.
* **The contract is in the part's own terms.** A user is told "a pulse into g on tick 18 could reach its gate just as a lap comes home from an output on tick 5", and what to move. Nothing is said of phases or links.
* **A part under contract passes its guarantee on.** Because a governor's outputs are a period apart, a counter after it can be laid out without running; that is what the change after the run uses.
* **A stronger answer exposed a weaker one.** The count of wires active with no link, added here, is what showed the earlier shaken runs for what they were.

## Departures and additions

* **A number in the frozen text is wrong.** It says of K "the longest 7,864 ticks". I wrote that without working it out. The longest net of K is 10,004 ticks.
* The change after the run, above.
* After the run the tool was also made to say, when a governor's contract keeps a net from the first way and it is laid out by running, which pulse and why. This changes only what is printed for a person.
* Every comparison with the earlier outputs was made with the tool as frozen, after the change, and with the tool as committed. All were the same. `again.sh` makes the comparison and `out-interface-same.txt` is what it says.
* The copy of the tool with the contract switched off is made by `sed 's/    if (kept) {/    if (0 \&\& kept) {/' net.c`. It is not kept.
* `out-interface-again.txt` has one line more than E and V: the net of two pulses at (4, 18), which is what shows that the tenth net of V is turned away for the gate. The tool's one line for a net laid out by running does not say why the first way was closed.
* The examples `burst.net` and `gate.net` were added. `governor.net` is now laid out the first way; `out-interface-examples.txt` has what the tool says of every example now.

## Limits

* The interface is the model of native_governor.md. It was measured there on streams and here on nets; it is not proved.
* A pulse a wire brings is taken as one that may or may not come, each on its own. Where two such pulses cannot both come, or one is sure, the tool does not know it and may turn away a net that is safe. The change after the run removes one case of this and no other.
* The store's limit is one short of what the governor was seen to take.
* A governor still takes its pulses on ticks of one parity, and the one tick in each period on which a lap comes home is still closed. The contract says so exactly; it does not remove either. A port that waits would.
* Pulses go into a governor only at its `.in` and its switches are as built. The contract says nothing of a governor started any other way.
* For a store of 10 or more the contract holds 1,023, not 2^H - 1.

## Red team, 24 December 2026

The commit of this entry was then read against its own intent: by me, and by a second reader given the code and not my conclusions. Neither found a net the tool calls safe that is not. What was found, and what was done about each:

**1. The trial of a governor alone did not reach the limit it then granted.** It put in 2^H pulses 2 ticks apart, and by the time the last went in some had come out: at (3, 16) the most held was 6, and the contract then allowed 7. The limit rested on the K runs of this entry, not on the trial. *Now* the trial puts pulses in 2 ticks apart until one more would pass the limit, so the store is at its limit when the last pulse goes in; from rest, and again one output on. Every governor of the test is still under contract, and all 7,360 lines are the same.

**2. "The runtime refused it on the tick the tool named" was not what the code tested.** It ran the net up to that tick and saw the runtime refuse, which shows a refusal on that tick or before. *Now* the net is run twice: to the tick before, where the runtime must give the tool's own trace tick for tick, and one tick further, where it must refuse. All 1,688 nets turned away and run as written agree, scalar and NEON: the 812 of W, 864 of H and 12 of K.

**3. The shaken runs were drawn, not every choice.** 20 or 10 draws a net leaves most choices of the maybe pulses untried. *Now* `net --every` runs a net once for each choice. Every net laid out the first way was run so:

| | Nets laid out the first way | Runs, one for each choice | Refused, meeting, no link, or off the interface |
|---|---:|---:|---:|
| H | 2,528 | 46,267 | 0 |
| N | 1,127 | 64,472 | 0 |
| T, below | 258 | 8,666 | 0 |

For H this closes the claim both ways with the runtime and not only the model: every choice of every net the tool lets through runs clean, 1 to 1,024 choices a net; and in every net with a choice that ends at the gate, that choice is refused by the runtime.

**4. A wire that leaves a governor's `.in` had its own lines in the check and no net in the test.** *Now* part T: 300 drawn nets with a wire from the intake into a column and one from the output into a counter. 258 are laid out the first way; their 2,580 shaken runs and 8,666 runs of every choice are clean.

**5. In the code.** A branch that could not be reached was removed. The governor's sites and timings were written out in two places and are now named in one. Running out of the governor's working budget printed the message of a different limit, and has its own. The run as written was three flags and a change to the length of the run in the middle of `main`, and is one function that puts the length back. The comment on the check did not mention governors. The parser's limits on a governor did not match the real ones, which are now the only ones. None of this changed a line of output.

**6. In `work.py`.** A line with a share and a governor was tallied as a governor only; shares and governors are now counted each on its own. The earlier tallies come out the same.

**7. In this entry's text**, corrected in place: the choices tried were 1 to 1,024 a net, not 4,096; the store-of-6-to-8 runs were in up to 16 programs; prediction 1 is shown by 5,465 lines directly and 1,895 by the reason given; and the correction to native_contract.md said its runs "could not have shown" a refusal, which was more than was known. What is known is that none of them drew the one choice that is refused.

**8. Two claims had nothing kept behind them.** That the earlier outputs are the same is now `again.sh` and `out-interface-same.txt`. The copy of the tool with the contract off is now one `sed` line, given above.

After all of it, every output of this entry and every earlier output was made again with the tool as it stands: 46,328 earlier lines and the 7,360 of this entry the same, byte for byte.

The second reader also ran throwaway nets of its own: 2,700 drawn in ten forms, feedback from a governor's output to its own intake and two governors into one counter among them, 1,226 laid out the first way and shaken 40 to 60 times, with nothing refused. They are not kept and earn no credit.

Not done, and still true: the limits above.
