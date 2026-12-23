# Deliberate forgetting: a reset

**Design, predictions and decision rules, written 23 December 2026 after the exploration declared below and before the tool was run on anything else.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[What a bare grid does](native_grid.md) found that every pulse into a bare grid can be undone. [A grid that feeds itself](native_loop.md) found that with one wire more than half of the tame wires are no longer one-to-one: some states are left and never returned to. Nobody has built a reset.

A **reset**, as asked for: a grid with at most two wires, and a fixed sequence of pulses into named ports, after which the grid is in one known state from every starting state. The sequence is the same whatever the grid holds. Each pulse is left to come to rest before the next. Nothing is refused and no two pulses arrive at one site on one tick.

A **wire** is as in the loop experiment: whenever a pulse is at its source site, a pulse is put in at its destination port a fixed delay later. The runtime has no standing wire; it is one link for every tick. A wire is **tame** if a pulse into every port, from every state, comes to rest with nothing refused and no two pulses arriving together.

## Exploration, declared

Before this text was written the tool was written and run, in drafts and then as it stands, on these: the sweeps of standing wires, one and two, on all the shapes named below; the lifted and the moved wire on the same shapes; the rule below on columns of 2, 3, 5 and 8 sites and rows of 2 and 3; the one-pulse witness on three shapes and the Python recount on two. **None of that earns credit.** It is how the argument and the rule below were found, and it is why most of what follows about small shapes is marked *Seen*. A *Seen* line says what the exploration showed; the run only measures it again with the tool as frozen. Credit comes from the lines marked *Firm* or *Tentative*, on things not run before: bare grids other than 1 by 3 and 2 by 2, the rule on the held-out sizes, and the witnesses.

## Three arguments, to be tested

**A bare grid.** Every pulse into a bare grid is a one-to-one map of its states onto themselves. So is any sequence of them. No sequence can bring two states to one.

**The corner.** The site in the north-east corner sends its pulse out of the grid whichever way it points. A wire fires on a pulse being at its source, whatever the source holds. So what the corner holds changes nothing else in the grid, for ever, with any number of wires. The corner itself ends flipped or not by how many pulses reached it, and that count does not depend on it. Two states that differ only in the corner stay two. **No grid has a reset, whatever its wires.** The most that can be asked is a **reset up to the corner**: every site but the corner in one known state.

**The dead state.** Where every two pulses give the same state in either order, a sequence that brings every state to one state x commutes with a pulse into any port. So a pulse into any port leaves x where it is. With standing wires, a reset state is one that no pulse can change. A grid reset that way cannot count afterwards. To be used again, the wire has to come off.

## What is measured

**1. Bare grids.** Every grid the runtime builds of at most 12 sites, 24 shapes. For every port: how many states a pulse into it leaves of the whole set.

**2. Standing wires.** The 17 shapes of at most 9 sites with one wire: every source, every destination port, every delay from 1 to w + h. The 11 shapes of 2 to 6 sites with two wires at once, to different destinations: two links to one port on one tick cannot be built, so two standing wires to one port cannot. For every tame wire or pair: every set of states that some sequence of pulses, into any ports, takes the whole set of states to, found breadth first; the smallest such set and a shortest sequence to it. The same with the corner dropped: states that differ only in the corner counted once. Whether every two pulses commute. Whether the corner ever matters. Whether the state a reset up to the corner leads to is moved by any pulse.

Driving a pulse into a wire's destination needs that port free on that tick. A wire is written with its links only where the delivery falls before the next pulse goes in; by then the grid is at rest, which is measured, so the links left out could not have fired.

**3. One wire, lifted.** For shapes of at most 6 sites and every tame wire: the wire stands or is lifted for each pulse. Whether some sequence resets up to the corner, by whether every pair of states can be brought together, and by building a sequence and running it; the shortest, where the search reaches it.

**4. One wire at a time, moved.** For the 17 shapes: each pulse may have any one wire standing while it comes to rest, or none. The same questions. Also the most states any one pulse brings to one state, which bounds how few pulses can do.

**5. The design rule**, below, on lines.

**6. One pulse that forgets.** For every shape of at most 9 sites, every tame wire and every port: whether that one pulse sets some sites to fixed values from every state and leaves every other site but the corner as it was.

**Witnesses.** Every sequence the sweeps settle on is run again as a program of drives and links, by the tool's tick-by-tick lines, from every state, and from two drawn states through the runtime, scalar and NEON. The moved-wire sequences from every state through the runtime for shapes of at most 6 sites and 64 drawn states otherwise. One pulse with one standing wire through the runtime: every case for shapes of at most 6 sites, 20,000 drawn for each larger; with two wires 20,000 drawn for each shape of 2 to 9 sites. The rule's programs through the runtime as said below. 300 drawn cases a shape through the Python simulator, and 200 programs of the rule at each of 10, 16, 24 and 35 sites.

## The design rule

A line of n sites, numbered from its first port: site 0 is the bottom of a column or the west end of a row. The far end, site n - 1, is the corner.

> **For j from 0 to n - 2, in order: stand one wire from site j + 1 to port j with delay 1, put one pulse into port j, and give it max(n - j, 3) ticks. Then take the wire away.**

After that every site but the far end holds 0 in a column and 1 in a row. It takes n - 1 pulses and n(n + 1)/2 ticks.

Why: in a column a pulse into site j that finds 1 turns it to 0 and leaves. One that finds 0 turns it to 1 and goes on to site j + 1; the wire sees it there and sends a second pulse into site j, which now finds 1, turns it to 0 and leaves. Either way site j ends at 0. The first pulse may go on up the column, so sites above j are disturbed; they are reset after. Sites below j are never reached.

**A chosen state.** Straight after the pulse for site j, if the other value is wanted there, one bare pulse into port j, given n - j ticks. It goes on up the line and disturbs only sites not yet reset. At most 2(n - 1) pulses and n(n + 1) - 1 ticks.

**Part of the line.** Start at j = k instead of 0. Sites k to n - 2 are reset. Sites below k are left as they were.

**Counting after.** The wires are gone when the reset ends, so the line counts as a bare line does. After the reset and m pulses into port 0, the sites below the far end read (2^(n-1) - 1 + m) mod 2^(n-1), as a number in a row and with every bit turned over in a column.

**Held out.** The rule was explored on columns of 2, 3, 5 and 8 and rows of 2 and 3. It is frozen here and must work first time on columns of 10 to 35 sites and on the row of 6, the only other row the runtime builds. For columns of 10 to 16: from every starting state, in the tool; through the runtime from every state up to 12 sites and from 2,000 above. For 17 to 35: 20,000 drawn states in the tool, 2,000 of them through the runtime. A column of 35 takes 630 ticks. A column of 36 would take 666, more than the runtime's 640; it is run in the tool only.

For a chosen state: 16 targets a size, the one farthest from the reset state, alternating bits, and 14 drawn. For part of the line: every k from 1 to n - 2. For counting: m from 0 to 40, or to 2^(n-1) + 2 where that is less. And a second reset after a reset and 5 pulses, then 0 to 8 pulses. Each from every state up to 12 sites and 4,096 drawn states above; through the runtime from the first 100 or 20 states of each, where the program fits in 640 ticks.

## Predictions

1. **No bare grid has a reset.** In all 24 shapes a pulse into every port takes the whole set of states onto itself. *Firm.*
2. **No grid with one or two standing wires has a reset.** Of every tame wire and pair, none brings the states to one. The corner never matters, in every one. *Seen* for these shapes; *Firm* as an argument for all.
3. **Up to the corner, one standing wire resets only the column and the row of two sites**, 3 wires each. In every other shape the fewest states left, the corner dropped, is exactly half of them. *Seen.*
4. **Up to the corner, two standing wires reset only the column and the row of three sites**, 35 pairs each. Elsewhere the fewest left is 2 in the column of four and the 2 by 2, 4 in the column of five, 8 in the column and the row of six, 2 in the 2 by 3 and the 3 by 2. *Seen.*
5. **Every two pulses commute for every tame standing wire and pair, and every reset up to the corner leads to a state no pulse moves.** *Seen*; *Firm* as an argument.
6. **One wire, lifted at will, resets a line up to the corner, and the cost doubles with each site**: shortest sequences of 1, 5, 13 and 29 pulses for lines of 2, 3, 4 and 5. It resets no rectangle of at most 6 sites. *Seen.*
7. **One wire at a time, moved, resets every one of the 17 shapes up to the corner.** In a line no pulse brings more than 2 states to one, so no sequence is shorter than n - 1 pulses. *Seen.*
8. **The rule resets every held-out line**: columns of 10 to 36 and the row of 6, from every state run, with nothing refused, nothing arriving together, n - 1 pulses and n(n + 1)/2 ticks. *Firm.*
9. **The rule reaches every chosen state run**, on every held-out line, and the farthest takes 2(n - 1) pulses and n(n + 1) - 1 ticks. *Firm.*
10. **The rule resets part of a line and leaves the sites below as they were**, in every case run on every held-out line. *Firm.*
11. **After the reset the line counts as a bare line**: every case reads as the formula says; and after a reset, 5 pulses and a second reset it reads as after one. *Firm.*
12. **A single pulse forgets exactly one site, next to the corner, and only in shapes where that site is a port**: in a column the site under the top with the wire from the top; none in the 3 by 3. *Seen.*
13. **The runtime agrees with the tool** on every program run, scalar and NEON. The only programs it does not build are longer than 640 ticks. *Firm.*
14. **Python agrees** on every case it runs. *Firm.*

Not predicted, and reported: the shortest moved-wire sequence for rectangles; how long the lifted-wire sequence is at 6 sites.

## What would change the conclusion

* If prediction 2 fails, the corner argument is wrong and a full reset exists; which wire is reported.
* If prediction 8 fails on any held-out size, the rule is not a rule, and the size and the starting states are reported.
* If prediction 11 fails, resetting spoils the part as a counter and a reset is only an ending.
* If prediction 13 or 14 fails, nothing above stands until the tool is mended.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `566aac40ea49cba7c3727e60ccc595e47444b7e4504196d17f7f73c4373f90a7`.*

**A reset as asked for does not exist, in any grid, with any wires.** The corner blocks it. What does exist is a reset of every site but the corner, and for a line a rule that builds one of any length. It needs n - 1 wires, one at a time, not two. All fourteen predictions held, one with a gap in its wording.

| | Prediction | Result |
|---|---|---|
| 1 | No bare grid has a reset | **Held.** 24 shapes, 136 ports, 182,994 pulses: a pulse into every one of the 136 ports takes the whole set of states onto itself. The smallest set one pulse leaves is all of them, in every shape. |
| 2 | No grid with one or two standing wires has a reset; the corner never matters | **Held.** 0 of 2,737 tame wires and 0 of 37,511 tame pairs. The corner never matters in 2,737 of 2,737 and 37,511 of 37,511. Every search ran to its end. |
| 3 | Up to the corner, one standing wire resets only the two lines of two sites; elsewhere exactly half the states are left | **Held**, with a gap: the 1 by 1 has no tame wire, so nothing is left to say of it. 6 wires reset, 3 in each line of two. In the other 14 shapes the fewest left, the corner dropped, is half: 2 of 4 up to 128 of 256. |
| 4 | Up to the corner, two standing wires reset only the two lines of three sites | **Held.** 70 pairs, 35 in each. Fewest left elsewhere: 2 in the column of four and the 2 by 2, 4 in the column of five, 8 in the two lines of six, 2 in the 2 by 3 and the 3 by 2. The lines of two have no tame pair. |
| 5 | Every two pulses commute; every reset up to the corner leads to a state no pulse moves | **Held.** 2,737 of 2,737 and 37,511 of 37,511 commute. All 6 and all 70 reset states are unmoved by a pulse into any port. |
| 6 | One wire, lifted at will, resets a line; the cost doubles with each site; no rectangle | **Held.** Shortest sequences of 1, 5, 13 and 29 pulses for lines of 2, 3, 4 and 5 sites, 3, 4, 5 and 6 wires in each column, the same in the rows of 2 and 3. 0 of 224 tame wires in the three rectangles. |
| 7 | One wire at a time, moved, resets all 17 shapes up to the corner; a line needs at least n - 1 pulses | **Held.** In all 17 every pair of states can be brought together, and a sequence built from that leaves one state from every state. In every line no pulse brings more than 2 states to one. |
| 8 | The rule resets every held-out line | **Held, first time.** 28 lines, 530,112 starting states: all at rest with nothing refused and nothing arriving together, all with every site but the far end at the reset value. n - 1 pulses and n(n + 1)/2 ticks in all 28. |
| 9 | The rule reaches every chosen state | **Held.** 1,688,576 of 1,688,576. The farthest takes 2(n - 1) pulses and n(n + 1) - 1 ticks in all 28. |
| 10 | The rule resets part of a line and leaves the sites below as they were | **Held.** 2,279,680 of 2,279,680. |
| 11 | After the reset the line counts as a bare line | **Held.** 4,326,592 of 4,326,592 read as the formula says. After a reset, 5 pulses and a second reset, 949,824 of 949,824 read as after one. |
| 12 | A single pulse forgets one site next to the corner, only where that site is a port | **Held.** 156 pulses over all delays, 27 once the delay is left out. Every one sets exactly one site, a neighbour of the corner, with the wire from the corner. None in the 3 by 3, where neither neighbour is a port. |
| 13 | The runtime agrees with the tool | **Held.** 942,831 of 942,831 programs, each on scalar and on NEON. 29,787 more were longer than 640 ticks and not run. None failed to build for any other reason. |
| 14 | Python agrees | **Held.** 8,600 of 8,600. |

## What blocks a reset

**A bare grid** cannot lose a state: each pulse is one-to-one, so every sequence is.

**The corner** blocks every wired grid. In all 40,248 tame wires and pairs, turning the corner over before a pulse turned it over after and changed nothing else. So every set of states a sequence can reach comes in pairs that differ in the corner. The count of states left was even every time, and the fewest was 2.

**Commuting** blocks standing wires from doing more than a little. One standing wire leaves at least half the states, the corner dropped, in every shape of three or more sites. Two leave at least a quarter in a line of four or more. And where they do reset, in lines of two and three sites, the state they lead to is one no pulse moves: the part is reset and dead.

| Shape | Tame wires | Fewest states left by one standing wire, corner dropped | Tame pairs | Fewest left by two |
|---|---:|---:|---:|---:|
| 1 by 2 | 5 | **1** of 2 | 0 | |
| 1 by 3 | 21 | 2 of 4 | 82 | **1** of 4 |
| 1 by 4 | 54 | 4 of 8 | 833 | 2 of 8 |
| 1 by 5 | 110 | 8 of 16 | 4,096 | 4 of 16 |
| 1 by 6 | 195 | 16 of 32 | 14,090 | 8 of 32 |
| 1 by 9 | 684 | 128 of 256 | | |
| 2 by 2 | 34 | 4 of 8 | 112 | 2 of 8 |
| 2 by 3 | 95 | 16 of 32 | 2,063 | 2 of 32 |
| 3 by 3 | 232 | 128 of 256 | | |

Rows are as columns of the same length, and the 3 by 2 as the 2 by 3. The column of two resets with the wire from its top to its bottom and one pulse into the bottom. The column of three resets with a wire from the top to the bottom and a second from the top to the middle, among others, and one pulse.

## The nearest things that work

**One wire, lifted for some pulses.** A pulse with the wire standing and a pulse without do not commute, and that is enough. In a column the wire from the top site to the bottom port resets every site but the top. The price doubles with each site: 1, 5, 13, 29 pulses for 2, 3, 4, 5 sites. At 6 sites the search did not reach the shortest; sequences built pair by pair, 177 pulses in the column and 113 in the row for the wire at delay 1, left one state from every state in the tool for all 14 wires. They were too long for the runtime. No rectangle of at most 6 sites resets this way with any wire.

**One wire at a time, moved.** Every shape of at most 9 sites resets up to the corner.

| Shape | Pulses that differ | Most states one pulse joins | Shortest reset |
|---|---:|---:|---|
| lines of n = 2 to 9 | 5 to 369 | 2 | n - 1: none shorter by the bound, and the rule does it |
| 2 by 2 | 21 | 3 | 3, by search |
| 2 by 3, 3 by 2 | 54 | 3 | 6 or 7: none of at most 5 by search; one of 7 built |
| 2 by 4 | 110 | 3 | 5 to 15: bound, and one built |
| 3 by 3 | 125 | 3 | 6 to 19: bound, and one built |

For rectangles no rule was found. The sequences built are in the output and were run through the runtime; nothing more is claimed for them.

## The rule on lines

Held out: columns of 10 to 36 and the row of 6. It worked first time on all 28. Columns of 10 to 16 from every one of their 130,048 states; columns of 17 to 36 from 20,000 drawn states each.

| Sites | Pulses | Ticks | Links | Starting states | All but the far end reset | Through the runtime |
|---:|---:|---:|---:|---:|---:|---|
| 6 (row) | 5 | 21 | 16 | 64, every | 64 | 64 of 64 |
| 10 | 9 | 55 | 46 | 1,024, every | 1,024 | 1,024 of 1,024 |
| 12 | 11 | 78 | 67 | 4,096, every | 4,096 | 4,096 of 4,096 |
| 16 | 15 | 136 | 121 | 65,536, every | 65,536 | 2,000 of 2,000 |
| 24 | 23 | 300 | 277 | 20,000 drawn | 20,000 | 2,000 of 2,000 |
| 35 | 34 | 630 | 596 | 20,000 drawn | 20,000 | 2,000 of 2,000 |
| 36 | 35 | 666 | 631 | 20,000 drawn | 20,000 | too long: 0 run |

**The longest line the runtime resets by this rule is 35 sites**, in 630 of its 640 ticks. Through the runtime the reset ran on 53,232 programs of the held-out lines, all in agreement.

* **Cost.** One pulse a site, n - 1 in all, and no sequence in this class is shorter. The ticks grow as the square, n(n + 1)/2, because each pulse is given time to run the length of the line before the next. The links are the ticks less the pulses.
* **A chosen state** costs at most one more pulse a site. The farthest state, every site at the other value, took 2(n - 1) pulses and n(n + 1) - 1 ticks at every size. Through the runtime that fits up to 24 sites, 599 ticks. From 25 sites some chosen-state programs were too long, and from 32 all of them: 13,000 not run, 31,224 run and in agreement.
* **Part of a line.** Starting at site k resets sites k to n - 2 and leaves sites 0 to k - 1 exactly as they were, in all 2,279,680 cases; 56,956 through the runtime. It is the upper sites that can be forgotten alone. Forgetting a lower site alone was not built: the pulse that resets it carries on upward.
* **A digit.** One pulse resets the site next to the corner and nothing else: in a column, the wire from the top to the site under it and a pulse into that site. That is the whole of what a single pulse can forget, in every shape of at most 9 sites.
* **Counting after.** The reset leaves no wire, and the line then counts exactly as a bare line from the reset state, at every count from 0 to 40 pulses: 4,326,592 cases, 10,980 through the runtime. Reset, 5 pulses, reset again, then 0 to 8 pulses reads the same as after one reset in all 949,824 cases: the part can be reset and used as often as wanted. The count programs too long for the runtime, 11,860 and 2,800, were run in the tool only.

A column's reset state is every site at 0, which a bare column reads as its highest number; one more pulse into the bottom takes it to the state it counts up from.

## What this shows

* **Forgetting has a floor.** One site of every grid, the north-east corner, cannot be forgotten by anything the machine does to itself. A part that must be reset needs a spare site at its far end: a column of n sites holds n - 1 that can be cleared.
* **A standing wire forgets by dying.** Because pulses still commute with a wire standing, any state a sequence drives everything to is a state nothing moves. To forget and go on, the wire has to change: stand for some pulses and not others.
* **That is what a program is.** The runtime has no standing wire, only links at ticks. A reset is n - 1 short wires in turn, 596 links for 35 sites. Each stands for one pulse and is gone before the part is used.
* **The two-wire limit in the specification is not met.** With two standing wires only lines of three sites reset. With one wire switched on and off any line of up to 5 sites does, at a price that doubled with each site. The rule that scales moves the wire.

## Departures and additions

* **The specification could not be met.** A reset of every site does not exist; a reset by at most two wires exists only for lines of two and three sites, up to the corner. What was built is the nearest thing: a reset of every site but the far end, by one wire at a time.
* **The tool was changed after the first full run.** The first run counted programs the runtime did not build as one number. Two-wire witness programs showed 99 not built, and prediction 13 needed to know why. The count was split into "longer than 640 ticks" and "otherwise", and everything was run again; all outputs are from that second run. The lines that apply the rule, the wires and the design rule were not changed. The held-out lines were therefore run twice. The first run's line output was not read before the change. After the results were written, a counter that nothing read was taken out of the tool and everything run a third time; the outputs are the same, byte for byte, as the second.
* **Prediction 3** said "every other shape". The 1 by 1 has no tame wire and no site but the corner.
* **Prediction 7's bound for lines** is closed by the rule, not by the search: the search reached the shortest only up to 5 sites. For 6 to 9 sites, n - 1 pulses is at least what any sequence needs, by the most one pulse joins, and it is what the rule takes on those lines, run from every state.
* In exploration a draft also ran two wires each lifted at will. It was slow and its search did not finish at 6 sites, and it is not in the tool. Nothing is claimed from it.

## Limits

* Standing wires: one for shapes of at most 9 sites, two for at most 6, delays from 1 to w + h. Three or more standing wires were not run. The corner argument says they cannot reset either; that is argued, not measured.
* The three arguments are arguments. Each was found to hold in every case run, and none is proved here.
* The rule is for lines. The longest through the runtime is 35 sites, because every pulse is left to come to rest. Sending the pulses closer together was not built.
* Columns of 17 or more sites were run from drawn states, not all.
* For rectangles there is no rule, and the shortest reset is known only for the 2 by 2.
* Counting after a reset was checked to 40 pulses, not round the whole count, for lines of 7 or more sites.
* "Known state" leaves out the far end. What the far end holds after a reset depends on where the line started.
