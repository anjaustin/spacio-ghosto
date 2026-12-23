# A grid that feeds itself: one wire from a site back to a port

**Design, predictions and decision rules, written 23 December 2026 before the tool was written or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[What a bare grid does](native_grid.md) found that a bare grid is a reversible counter that divides exactly, that order never matters for pulses one after another, and that timing matters only when two pulses arrive at one site on one tick. It had no links.

The question here came from outside: can what a computation gives off regulate what it takes in? In this machine the smallest form of that is one **wire**: whenever a pulse is at a chosen site, the **source**, a new pulse is put in at a chosen port, the **destination**, a fixed number of ticks later, the **delay**. The first pulse goes on as it would have. The runtime has no standing wire; it is written as one link for every tick.

Two things about the runtime shape the design. A pulse put on a site that a pulse is arriving at is refused. And a link reserves its destination on its tick whether it fires or not, so a pulse cannot be driven into the wire's destination once the wire is standing; pulse trains here go into the other ports.

## What is measured

**Shapes.** The 17 grids the runtime builds of at most 9 sites. **Wires:** every source site, every destination port, every delay from 1 to w + h.

The tool has its own few lines for the rule and the wire. They are checked against the runtime and the Python simulator, below.

**1. One pulse.** For every shape, state, entry port and wire: whether a delivery is refused; whether two pulses arrive at one site on one tick; whether the grid comes to rest or runs for ever, found by the whole condition of the grid (switches, pulses, deliveries on the way) repeating; the final state and the exits if it rests; the period if it does not.

**2. Delay.** For every shape, state, entry port, source and destination: whether every delay that is neither refused nor has two pulses arrive together gives the same result.

**3. The looped grid as a machine.** A wire is **tame** if, with that delay, every state and entry port comes to rest with nothing refused and no two pulses arriving together. For every tame wire: whether a pulse into each port is still one-to-one on states; the lengths of the cycles among the states that recur; whether two pulses one after another give the same state and exits in either order.

**4. A train.** For shapes of at most 6 sites, every state, every wire and none, every entry port other than the wire's destination: 8 pulses at every spacing from 1 to w + h + 2 ticks. Against the same 8 one after another, each left to come to rest, where all 8 do so with nothing refused and nothing arriving together. How many pulses leave, at each spacing.

**Witnesses.** The runtime, scalar and NEON, on every one-pulse case for shapes of at most 6 sites and 20,000 drawn cases for each larger shape, and on 20,000 drawn trains for each shape of at most 6 sites: each as a program of fixed length, where the tool says beforehand whether the runtime will refuse it, end with a pulse still inside, or finish, and with what state and exits. 400 drawn cases a shape the same way through Python.

## Predictions

1. **A column or a row with a wire runs for ever exactly when the wire's source is its destination and the pulse reaches it**; otherwise it comes to rest. Nothing is refused and no two pulses arrive together. *Firm.*
2. **Some rectangle runs for ever on a wire whose source is not its destination.** *Tentative.*
3. **Delay does not matter.** In every group of part 2, all delays that are neither refused nor have two pulses arrive together agree: rest or not, and if rest, the same state and exits. *Firm*, on the argument that a site with a wire still gives out what depends only on how many pulses it has had.
4. **A wire can cost reversibility.** Some tame wire has a port whose map on states is not one-to-one; the column of two sites with a wire from its upper site to its lower is one. *Firm.*
5. **For tame wires, one after another, order does not matter**: every case, state and exits. *Firm.*
6. **Some tame wire has a cycle whose length is not a power of two.** *Tentative.*
7. **A train into one port of a bare grid is never refused, never has two pulses arrive together, and ends as one after another does, at every spacing.** *Firm.*
8. **With a wire, a train ends as one after another does at every spacing where nothing is refused and no two pulses arrive together.** *Firm.*
9. **The runtime agrees with the tool** on every case, scalar and NEON. *Firm.*
10. **Python agrees** on every case it runs. *Firm.*

Not predicted, and reported: how often a wire makes a grid run for ever and with what periods; how often trains with a wire are refused or lose pulses; whether the number of pulses that leave depends on the spacing.

## What would change the conclusion

* If predictions 3, 7 and 8 hold, a wire cannot regulate by rate: without two pulses meeting, a grid cannot tell a fast train from a slow one, and the only thing in the machine that responds to how fast pulses come is their meeting.
* If prediction 3 or 8 fails, a wire makes timing matter on its own, and where is reported.
* If prediction 4 fails, feedback keeps the grid reversible and the looped grid is still a counter.
* If nothing runs for ever but self-wires, a standing loop needs more than one wire.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `502cc9feed1ed44c21e01e5996424bbde282698fecab15705c0b982fc5e06246`.*

Eight predictions held, one held in part and one failed.

| | Prediction | Result |
|---|---|---|
| 1 | A line runs for ever exactly when the wire's source is its destination and the pulse reaches it; nothing refused, nothing arriving together | **Held in part.** Over 5,487,940 cases in 12 lines: for ever with any other wire, 0; at rest though a self-wire fired, 0; two arriving together, 0. But 10,816 were refused, which the prediction said would not happen: a wire to a port north or east of its source can deliver onto the pulse that set it off. |
| 2 | Some rectangle runs for ever on a wire whose source is not its destination | **Failed.** 0 of 1,062,144 cases in 5 rectangles. In every shape the only wire that runs for ever is a site wired to itself. |
| 3 | Delay does not matter | **Held.** 760,658 groups, each with two or more delays to compare: 0 disagree. |
| 4 | A wire can cost reversibility | **Held.** 1,486 of 2,737 tame wires have a port that is not one-to-one, the named one among them at each of its three tame delays. |
| 5 | For tame wires order does not matter | **Held.** 19,056,440 cases: state differs in 0, exits in 0. |
| 6 | Some tame wire has a cycle that is not a power of two | **Held.** 50,804 of 566,247 cycles. Lengths 3, 5, 6, 7, 10, 12, 14, 15, 31, 63 and others appear. |
| 7 | A train into one port of a bare grid is never refused, never meets, and ends as one after another | **Held.** 12,888 cases: refused 0, arriving together 0, same 12,888. |
| 8 | With a wire, a train ends as one after another wherever nothing is refused and nothing arrives together | **Held.** 1,629,110 of 1,629,110; every such case had a reference. |
| 9 | The runtime agrees with the tool | **Held.** 1,085,520 of 1,085,520 programs, half on NEON and half on scalar: 993,452 that finish, 10,544 that end with a pulse inside, 81,524 refused. |
| 10 | Python agrees | **Held.** 5,981 of 5,981. |

## One pulse into a grid with a wire

Of 6,550,084 cases over the 17 shapes: 6,360,028 come to rest, 176,568 run for ever, 13,488 are refused. Two pulses arrive together in 1,472, all in rectangles.

**The only standing loop is a site wired to itself.** Once a pulse reaches it, it puts a pulse in at itself every delay ticks for ever, and the grid goes round a cycle. The periods found run from 2 ticks to more than 64. No wire between two different sites ran for ever in any shape: every one comes to rest, the longest after 29 ticks.

## The looped grid as a machine

| Shape | Wires | Tame | Of them, still one-to-one at every port | States that recur, of all states at tame ports | Cycle lengths found |
|---|---:|---:|---:|---:|---|
| 1 by 2 | 12 | 5 | 2 | 70.0% | 1 2 4 |
| 1 by 3 | 36 | 21 | 9 | 79.4% | 1 2 3 4 6 8 |
| 1 by 4 | 80 | 54 | 24 | 84.4% | 1 2 3 4 6 7 8 12 14 16 |
| 1 by 6 | 252 | 195 | 90 | 89.7% | 1 2 3 4 6 7 8 12 14 15 16 24 28 30 31 32 48 56 60 62 |
| 1 by 9 | 810 | 684 | 324 | 93.3% | 1 2 3 4 6 7 8 12 14 15 16 24 28 30 31 32 48 56 60 62 63 |
| 2 by 2 | 48 | 34 | 14 | 74.5% | 2 4 8 |
| 2 by 3 | 120 | 95 | 40 | 79.9% | 2 4 5 6 8 10 12 16 20 24 32 |
| 2 by 4 | 240 | 200 | 86 | 83.5% | 2 4 5 6 8 10 12 14 16 20 24 28 32 40 48 56 |
| 3 by 3 | 270 | 232 | 100 | 83.4% | 4 6 8 10 12 16 20 24 32 40 48 |

* **Order still does not matter.** A grid with a tame wire is still a machine where only how many pulses went in where decides the end.
* **More than half of tame wires are no longer reversible.** Some states are left and never returned to: the grid forgets where it started.
* **A wire changes what the grid counts to.** A bare grid counts only in powers of two. With one wire, a column of three counts to 3 and to 6, a column of four to 7, of five to 15, of six to 31, of seven to 63; rectangles count to 5 and 10. The example the tool prints: a column of three with a wire from the top site to the bottom goes round 6 states on pulses into the bottom port, and 3 on pulses into the middle.

## Trains: can a wire regulate by rate

**Without two pulses meeting, no.** In all 1,629,110 wired trains that came to rest with no two pulses arriving together, the end was the same as the 8 pulses one after another, at every spacing. In lines, where pulses never meet, the number of pulses leaving did not depend on the spacing in any of 185,568 groups.

**Too fast is refused, not slowed.** 255,642 of 1,971,168 wired trains were refused because a delivery landed on an arriving pulse, more at close spacing. The runtime treats that as an error; it does not drop the pulse.

**Meeting is the only thing that responds to rate, and it only ever loses pulses.** In rectangles two pulses arrived together in 16,032 trains that came to rest; fewer pulses left than one after another in 15,136 of them and more in none. The number leaving depended on the spacing in 10,968 of 47,616 groups in rectangles, and since every train without a meeting matched one-after-another, only through meetings.

| Shape | Spacing | Groups | Came to rest | Pulses leaving per train at rest | Trains with a meeting |
|---|---:|---:|---:|---:|---:|
| 1 by 6 | 1 | 80,640 | 61,608 | 9.55 | 0 |
| 1 by 6 | 2 | 80,640 | 63,900 | 9.76 | 0 |
| 1 by 6 | 3 | 80,640 | 67,264 | 10.11 | 0 |
| 1 by 6 | 4 | 80,640 | 68,200 | 10.13 | 0 |
| 1 by 6 | 5 | 80,640 | 69,760 | 10.31 | 0 |
| 1 by 6 | 6 | 80,640 | 70,470 | 10.32 | 0 |
| 1 by 6 | 7 | 80,640 | 71,330 | 10.43 | 0 |
| 1 by 6 | 8 | 80,640 | 71,330 | 10.43 | 0 |
| 1 by 6 | 9 | 80,640 | 71,650 | 10.49 | 0 |
| 2 by 2 | 1 | 1,536 | 868 | 10.26 | 188 |
| 2 by 2 | 2 | 1,536 | 1,056 | 11.33 | 136 |
| 2 by 2 | 3 | 1,536 | 1,096 | 12.17 | 24 |
| 2 by 2 | 4 | 1,536 | 1,176 | 12.31 | 56 |
| 2 by 2 | 5 | 1,536 | 1,280 | 12.82 | 0 |
| 2 by 2 | 6 | 1,536 | 1,280 | 12.98 | 16 |
| 2 by 3 | 1 | 23,040 | 15,504 | 10.11 | 2,574 |
| 2 by 3 | 2 | 23,040 | 17,194 | 10.64 | 1,976 |
| 2 by 3 | 3 | 23,040 | 18,360 | 11.10 | 1,074 |
| 2 by 3 | 4 | 23,040 | 18,880 | 11.22 | 1,014 |
| 2 by 3 | 5 | 23,040 | 19,890 | 11.55 | 510 |
| 2 by 3 | 6 | 23,040 | 19,834 | 11.58 | 506 |
| 2 by 3 | 7 | 23,040 | 20,802 | 11.84 | 152 |

The rise in pulses leaving with spacing is mostly which trains are refused at each spacing, not a change within a train: the trains at rest at one spacing are not the same set as at another.

## What this shows

* **A wire is feedback of count, not of rate.** What comes back down the wire changes what the grid holds and so where the next pulse goes; it cannot tell a fast stream from a slow one. This is the abelian property surviving the wire: delay never mattered in 760,658 comparisons.
* **Feedback buys three things a bare grid does not have**: counting to numbers that are not powers of two; forgetting, where many states lead to one; and, with a site wired to itself, a clock that runs for ever.
* **Regulation by rate needs pulses to meet**, and meeting only removes pulses. It exists only in grids at least two wide and two tall, and the runtime's refusal stands in the way of using it at a port.
* **For the question that started this**: the exhaust can steer the intake, exactly and repeatably, and the loop stays a machine whose end depends only on counts. It cannot by itself slow, speed or hold a rate. A regulator in the usual sense would have to be built from meetings, or from a clock and a counter, and neither was built here.

## Departures and additions

* The tool was first tried on the 1 by 2 and 2 by 2 shapes before the whole run, and those results were seen. That trial found a fault in the witness, not in the rule: a refused train was given a program too short to hold its last driven pulse, so the runtime could not build it. The witness was mended and the whole run made after. The lines of the tool that apply the rule and the wire were not changed.
* After the run, a list of each tame wire was added to the tool (`LOOP_WIRES=1`) to check the wire named in prediction 4. All outputs were made again with the tool as committed and are the same, byte for byte, as the first.

## Limits

* One wire, shapes of at most 9 sites, trains of 8 pulses into one port in shapes of at most 6 sites. Two wires, larger grids and trains into two ports were not run.
* "For ever" means the whole condition of the grid repeated; the runtime cannot run for ever, and was checked on programs of fixed length.
* Nothing is proved. That delay does not matter follows from a published theorem about such networks where pulses do not meet; here it is only found to hold in every case.
* No regulator was built. The result is what one wire can and cannot do, not a design.
