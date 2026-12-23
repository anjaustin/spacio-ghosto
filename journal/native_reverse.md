# Running the machine backwards: the inverse step, three ways to undo, an adder that takes back its sum, and which wires forget

**Design, predictions and decision rules, written 23 December 2026 before the tool was written or anything run**, apart from the exploration declared below. Results follow in a later section; this section is not edited after the run.

## Where this starts

[What a bare grid does](native_grid.md) found that a pulse into a port is a one-to-one map on states, for every shape of at most 18 sites. So every pulse can in principle be undone. [A grid that feeds itself](native_loop.md) found that 1,486 of 2,737 tame wires lose that. [One adder, three ways](three_adders.md) built a column of switches that adds. Nobody has built an undo.

The rule: a site holds one bit. A pulse at a site holding 0 goes north, at a site holding 1 goes east, and the bit flips. Off the north or east edge it leaves. All sites move together, one step a tick.

## Exploration, declared

One thing was looked at before this was written, and it earns no credit. The list of tame wires that `LOOP_WIRES=1 loop machine W H` prints was made for the 12 shapes of at most 6 sites (830 tame wires) and two rules, written down from an argument, were tried on it with a throwaway script. Both fitted 830 of 830. They are frozen below as rules A and B. The lists for the shapes of 7 to 9 sites (1 by 7, 1 by 8, 1 by 9, 2 by 4, 3 by 3) were not made or seen. Their totals are in the table of native_loop.md, which was read; no rule was tried against those totals.

Nothing in parts 1 to 3 was run before this was written. Their predictions come from argument.

## What is measured

**Shapes.** The 36 grids the runtime builds of at most 18 sites. A port is a site of the west column or the south row. The corner is site 0, the south-west one.

The tool has its own few lines for the rule forwards and for the rule backwards. They are checked against the runtime and the Python simulator, below.

**1. The inverse step.** The rule backwards, as the tool will have it: start at the port. At each site, if the bit after is 1 the site held 0 and the pulse went north; if it is 0 the site held 1 and the pulse went east. Flip the bit and go that way, until off the edge. That gives the state before, the exit and the ticks, with no search. For every shape, state and port: the forward rule then the backward rule, compared with the start, the exit and the ticks; and the backward rule then the forward rule.

**2. Undo by the machine itself.**

*(a) The same port.* For every shape, state and port: how many more pulses into the same port bring the state back, and how many ticks they take in all, one after another.

*(b) The other ports.* For every shape and port, from every state for shapes of at most 12 sites and from 16 drawn states for larger shapes: the shortest sequence of pulses into ports other than that one that brings the state back after one pulse into it, found by searching every state such pulses reach; and the least ticks among the shortest sequences. Where there is none: how many states were reached, and which sites held the same bit in all of them.

*(c) A mirror.* Sixteen transformations: the eight ways to lay a rectangle on a rectangle (as it is, reflected west to east, reflected south to north, both, and each of those four transposed), each with and without every bit complemented. A transformation **turns backward into forward** in a shape if, for every state and port, one forward pulse in the transformed grid at the image of the port, from the image of the state after, gives the image of the state before. The tool applies its rule at the image of the port whether or not that site is a port of the transformed grid, and counts in how many cases it is one. Also counted: whether the pulse leaves from the image of the site it left from in the direction the transformation turns that direction into; and whether the transformation carries forward to forward.

Which of the three is cheapest, in pulses and in ticks, is counted case by case where (a) and (b) both exist.

**3. Undo of a whole computation.** The column adder of three_adders.md, w + 1 sites, switches starting as the complement of a with the top site 1. One runtime program of 2(w + 3) ticks: a pulse into site i at tick 0 for each 1 bit of b and into site 0 at tick 1 for the carry in, as before; then at tick w + 3 a pulse into site i for each 1 bit of 2^(w+1) - b - carry, the amount that, added, comes round to nothing. Subtraction is the undo, and it is more pulses into the same column. Read from the runtime's trace: the switches after tick w + 2, which must be the complement of a + b + carry; the switches at the end, which must be the start; the exits; the visits (a pulse at a site on a tick) in each half. Every a, b and carry for w = 1 to 10; for every w from 11 to the widest the runtime builds, 1,000 drawn cases and the eight with a and b all zeros or all ones. Also, for w = 1 to 6 and every case: the undo started at every tick from 1 to w + 3 after the add, to see how soon it can follow.

**4. Wires.** For every tame wire in the list that the loop tool prints for the five held-out shapes: whether rule A says what the list says.

**Witnesses.** The runtime, scalar and NEON: the forward pulse, the mirror by complement, and the mirror by transposing where the runtime builds the transposed shape, for every state and port of every shape; the same-port undo where it fits in 640 ticks and the other-port undo where there is one, each as one program with the first pulse and its undo, for every state and port of shapes of at most 8 sites and drawn cases for larger shapes. Part 3 is run in the runtime itself, on both. A drawn sample of every kind through the Python simulator, which shares no code with the tool.

## The design rule for wires, frozen

**Rule A.** A tame wire keeps every port one-to-one exactly when a pulse put in at its destination can never reach its source: that is, unless the destination is both at or west of the source and at or south of it.

**Rule B.** When rule A says a wire loses it, the ports that are no longer one-to-one are exactly those at or west of the source and at or south of it; the tool compares their number with the list's.

**Held-out test.** The tame wires of 1 by 7, 1 by 8, 1 by 9, 2 by 4 and 3 by 3. The rule must be right on every one, first time.

## Predictions

1. **The backward rule undoes the forward rule** in every one of the 16,771,794 cases, state, exit and ticks; and the forward rule undoes the backward. *Firm.*
2. **Complementing every bit turns backward into forward**, in the same grid at the same port, in all 36 shapes and every case; the pulse leaves by the same exit after the same ticks. *Firm.*
3. **Transposing turns backward into forward**, with no bit complemented, in all 36 shapes and every case; the exit is the transposed one. *Firm.*
4. **No other of the sixteen does**, except in a shape where it is the same map on sites, with the same complementing, as one of those two (in a column, reflecting west to east moves nothing). *Tentative.*
5. **Transposing and complementing together carries forward to forward** in all 36 shapes. *Firm.*
6. **By the same port, the corner of a column of H sites takes 2^H - 1 more pulses from every state.** *Firm.*
7. **By the other ports, whether there is an undo and how long the shortest is do not depend on the state**: for every shape and port, every state tried gives the same answer. *Firm.*
8. **The corner can never be undone from the other ports**, in any shape, and site 0 holds the same bit in every state they reach. *Firm.*
9. **In a column of H sites, port i above the corner (the corner is 0) is undone by exactly H - i + 1 pulses into other ports; in a row of W sites, W - i + 1.** *Firm.*
10. **In a grid at least two wide and two tall, every port but the corner can be undone from the others.** *Tentative.*
11. **In a column the other ports are cheaper in pulses than the same port exactly when the port is three or more sites below the top** (H - i at least 3); equal when it is two below; dearer at the top port. *Firm.*
12. **The adder takes back its sum.** In every case, on both backends: the switches after the add are the complement of a + b + carry, the switches at the end are the start, and no run fails. For w = 1 to 10 that is 2,796,200 cases on each. *Firm.*
13. **The one program builds to w = 317** and is refused at 318 by `sg_program_new`, for want of ticks. *Firm.*
14. **Pulses.** Over every case at width w, the adds use (w + 1) 2^w 2^w pulses and the undos ((w + 2) 2^w - 1) 2^w: the undo costs more, by one pulse in about w + 1. *Firm.*
15. **Exactly one pulse leaves off the top of the column, in the undo, in every case where something was added (b + carry more than 0)**; none in the add, and none at all where nothing was added. *Firm.*
16. **The undo makes more visits than the add** in total at every width from 1 to 10. *Tentative.*
17. **Started early, the undo still restores every switch in every case the runtime does not refuse.** *Firm.* How many it refuses at each start is not predicted.
18. **Rule A is right on every tame wire of the held-out shapes.** *Firm.* **Rule B is too.** *Tentative.*
19. **The runtime agrees with the tool** on every case run, scalar and NEON. *Firm.*
20. **Python agrees** on every case it runs. *Firm.*

Not predicted, and reported: what each way to undo costs in rectangles; the least ticks; how many visits the add and the undo make.

## What would change the conclusion

* If prediction 1 fails, the rule is not its own inverse read backwards and undoing needs search.
* If predictions 2 and 3 both fail, backward is not forward in any dress, and a machine that runs backwards needs a second rule.
* If prediction 7 fails, the states of a grid are not a number system in which a pulse is a fixed amount, and an undo has to be found state by state.
* If prediction 12 fails, a column cannot take back what it added by more pulses, and subtraction needs something else.
* If rule A fails on a held-out wire, what makes a wire forget is not the loop from destination to source, and the list is all there is.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `d7706a7b41313f8d183958914454830452e99bace9404e36d997893e118b4b2d` (its first 10,225 bytes).*

Nineteen predictions held and one failed.

| | Prediction | Result |
|---|---|---|
| 1 | The backward rule undoes the forward rule, and the forward the backward | **Held.** 16,771,794 of 16,771,794 cases over the 36 shapes, each way: state, exit and ticks. |
| 2 | Complementing every bit turns backward into forward | **Held.** 36 of 36 shapes, 16,771,794 of 16,771,794 cases, the same exit in every one. |
| 3 | Transposing turns backward into forward | **Held.** 36 of 36 shapes, 16,771,794 of 16,771,794 cases, the transposed exit in every one. |
| 4 | No other of the sixteen does, except where it is the same map | **Held.** The other 14 over 36 shapes are 504 pairs. 54 turn backward into forward in every case; in all 54 the transformation is, in that shape, the same map on sites with the same complementing as one of the two. The other 450 fail on some case. |
| 5 | Transposing and complementing together carries forward to forward | **Held.** 36 of 36 shapes, 16,771,794 of 16,771,794 cases, with the exit. |
| 6 | By the same port, the corner of a column of H sites takes 2^H - 1 pulses from every state | **Held.** 18 of 18 columns, the least and the most both 2^H - 1, from 1 at one site to 262,143 at 18. |
| 7 | By the other ports, whether there is an undo and how long do not depend on the state | **Held.** 279 ports, 185,282 states tried: no port undone from some states and not others; the shortest length the same from every state at all 243 ports that have one. |
| 8 | The corner can never be undone from the other ports, and site 0 never changes | **Held.** 36 of 36 shapes, 0 of 22,682 states tried. In every shape the other ports reach exactly half the states, and the one site that holds the same bit in all of them is site 0. |
| 9 | In a column port i is undone by exactly H - i + 1 pulses into other ports; in a row W - i + 1 | **Held.** 161 of 161 ports above the corner in the columns and rows, 83,656 of 83,656 states. |
| 10 | In a rectangle every port but the corner can be undone from the others | **Held.** 82 of 82 ports in 15 rectangles, 78,944 of 78,944 states tried. |
| 11 | In a column the other ports are cheaper in pulses exactly when the port is three or more below the top; equal at two; dearer at the top | **Held.** 153 of 153 ports, 83,316 states. |
| 12 | The adder takes back its sum | **Held.** Every case for w = 1 to 10: 2,796,200 on NEON and 2,796,200 on scalar, the sum right after the add in all, every switch restored in all, none failed. Drawn, w = 11 to 317: 309,456 of 309,456 on each. |
| 13 | The one program builds to w = 317, refused at 318 by `sg_program_new` | **Held.** 642 ticks asked. |
| 14 | Pulses: adds (w + 1) 2^w 2^w, undos ((w + 2) 2^w - 1) 2^w | **Held.** Both counts as said at 10 of 10 widths. In all, 14,913,080 pulses to add and 16,309,134 to undo. |
| 15 | Exactly one pulse leaves off the top, in the undo, where something was added; none otherwise | **Held.** 2,796,200 of 2,796,200, and 309,456 of 309,456 drawn. |
| 16 | The undo makes more visits than the add at every width from 1 to 10 | **Failed.** It makes exactly as many at every width: 28,428,060 visits to add and 28,428,060 to undo over the ten widths, equal at each of the ten. |
| 17 | Started early, the undo restores every switch wherever the runtime does not refuse | **Held.** 94,656 cases over six widths and every start: 16,800 refused, 77,856 ran, 77,856 restored. |
| 18 | Rule A is right on every tame wire of the held-out shapes; rule B too | **Held, both, first time.** 1,907 of 1,907 tame wires in the five shapes. |
| 19 | The runtime agrees with the tool | **Held.** 41,233,045 programs on NEON and the same 41,233,045 on scalar, all agreeing. |
| 20 | Python agrees | **Held.** 33,087 of 33,087 programs. |

## The inverse step

The rule backwards is the rule forwards with one word changed. Start at the port. A site that holds 1 now held 0 and sent the pulse north; a site that holds 0 now held 1 and sent it east. Flip it and follow. In all 16,771,794 cases that gives the state before, the same exit and the same ticks, with nothing searched.

## A mirror: backward is forward, twice over

Of the sixteen transformations, exactly two turn a backward pulse into a forward one in every shape.

* **Complement every bit.** In the same grid, at the same port, one forward pulse from the complement of the state after gives the complement of the state before. It leaves by the same exit after the same ticks.
* **Transpose the grid.** With no bit changed, one forward pulse in the transposed grid, at the transposed port, from the transposed state after gives the transposed state before. North and east change places, so the exit is the transposed one.

Doing both carries forward to forward: a grid transposed and complemented is the same machine.

| Transformation | Shapes of 36 where backward is forward in every case | Cases of 16,771,794 | Shapes where forward is forward in every case |
|---|---:|---:|---:|
| As it is | 1 | 524,362 | 36 |
| As it is, complemented | **36** | 16,771,794 | 1 |
| Reflected west to east | 1 | 982,034 | 18 |
| Reflected west to east, complemented | 18 | 9,969,074 | 1 |
| Reflected south to north | 1 | 982,034 | 4 |
| Reflected south to north, complemented | 4 | 6,103,298 | 1 |
| Reflected both ways | 1 | 1,439,706 | 1 |
| Reflected both ways, complemented | 1 | 4,456,658 | 1 |
| Transposed | **36** | 16,771,794 | 1 |
| Transposed, complemented | 1 | 524,362 | 36 |
| Reflected west to east, then transposed | 18 | 9,969,074 | 1 |
| The same, complemented | 1 | 982,034 | 18 |
| Reflected south to north, then transposed | 4 | 6,103,298 | 1 |
| The same, complemented | 1 | 982,034 | 4 |
| Reflected both ways, then transposed | 1 | 1,439,706 | 1 |
| The same, complemented | 1 | 4,456,658 | 1 |

The 18 are the columns, where reflecting west to east moves no site; the 4 are the rows, 1 by 1 among them; the 1 is the 1 by 1, where every map is the same. Outside those no reflection works in any shape. For the two that work, the image of the port is a port in every case. For each of the reflections it is a port in every case in only 21 of the 36 shapes.

Neither is something a pulse does. Complementing every switch is done from outside, and so is moving a state into a second, transposed grid; the runtime builds the transposed shape for 15 of the 36. So the mirror is an undo by a mirrored machine, not by the machine itself. It is the cheapest there is: one pulse, and the ticks the first pulse took.

## Undo by the machine itself

**The same port always works, and costs what is left of the cycle.** From every state of a given shape and port the count is the same: the least and the most agree at all 279 ports. It is one less than the port's cycle, a power of two. Over all 16,771,794 cases that is 184,203,823,266 pulses, 10983.0 a case, and 262,143 at the corner of a column of 18.

**The other ports work for every port but the corner, and cost at most 18 pulses.** At 243 of 279 ports there is a sequence into other ports that undoes the pulse, the same length from every state tried; over the 162,600 states tried at those ports, 1,021,712 pulses, 6.28 a case. The longest is 18, for the port above the corner of a column of 18.

**The corner cannot be undone from the other ports. What blocks it is site 0.** Only a pulse into the corner ever visits site 0, so no other pulse can flip it back. In all 36 shapes the other ports reach exactly half the states from where the pulse left the grid, and in every one of them site 0 holds what the pulse left there. 0 of 22,682 undone.

| Shape | The same port: more pulses, at each port | The other ports: shortest, at each port |
|---|---|---|
| 1 by 4 | 15, 7, 3, 1 | none, 4, 3, 2 |
| 2 by 2 | 3, 3, 3 | none, 3, 3 |
| 2 by 3 | 15, 7, 3, 3 | none, 4, 4, 4 |
| 3 by 3 | 15, 15, 7, 15, 7 | none, 5, 5, 5, 5 |
| 3 by 4 | 31, 15, 15, 15, 15, 7 | none, 6, 6, 6, 6, 6 |
| 6 by 2 | 63, 63, 15, 15, 3, 3, 63 | none, 7, 7, 6, 5, 4, 7 |
| 6 by 3 | 255, 127, 31, 15, 15, 7, 63, 63 | none, 8, 8, 8, 8, 8, 8, 8 |
| 2 by 9 | 1023, 511, 255, 255, 63, 63, 15, 15, 3, 3 | none, 10, 10, 10, 9, 8, 7, 6, 5, 4 |
| 1 by 18 | 262143, 131071, 65535, ... 15, 7, 3, 1 | none, 18, 17, 16, ... 4, 3, 2 |

Ports are in order of site number. For 6 by 3, 2 by 9 and 1 by 18 the other-port figures are from 16 drawn states.

**Which is cheaper.** Case by case, where both exist:

| | Cases | Other ports fewer pulses | Equal | More | Other ports fewer ticks | Equal | More |
|---|---:|---:|---:|---:|---:|---:|---:|
| Columns and rows | 83,656 | 66,944 | 8,352 | 8,360 | 66,944 | 8,352 | 8,360 |
| Rectangles | 78,944 | 59,568 | 48 | 19,328 | 54,448 | 0 | 24,496 |

The same port wins only where its cycle is short: the top port of a column is undone by one more pulse into itself or two into the port below. Everywhere else the other ports win, and by more the larger the grid: at the second port of a column of 18, 18 pulses against 131,071.

So, cheapest first: the mirror, one pulse, but it needs a hand from outside; then the other ports, a handful of pulses, for every port but the corner; then the same port, always there, and for the corner the only way the machine has.

## An adder that takes back its sum

One program, w + 1 sites, 2(w + 3) ticks, no links. The first half adds b and the carry to a, as before. The second half puts in the pulses of 2^(w+1) - b - carry. The column counts round to where it started, and one pulse leaves off the top to say it has gone all the way round.

In every one of 2,796,200 cases at 1 to 10 bits, on each backend, the sum stood in the switches after the first half and every switch was back after the second. The same in 309,456 drawn cases at 11 to 317 bits. At 317 bits the program is 640 ticks, the most the runtime gives; 318 is refused.

| Bits | Cases | Pulses to add | Pulses to undo | Visits to add | Visits to undo | Busiest add, ticks | Busiest undo, ticks |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 8 | 8 | 10 | 12 | 12 | 3 | 2 |
| 2 | 32 | 48 | 60 | 80 | 80 | 4 | 3 |
| 3 | 128 | 256 | 312 | 448 | 448 | 5 | 4 |
| 4 | 512 | 1,280 | 1,520 | 2,304 | 2,304 | 6 | 5 |
| 5 | 2,048 | 6,144 | 7,136 | 11,264 | 11,264 | 7 | 6 |
| 6 | 8,192 | 28,672 | 32,704 | 53,248 | 53,248 | 8 | 7 |
| 7 | 32,768 | 131,072 | 147,328 | 245,760 | 245,760 | 9 | 8 |
| 8 | 131,072 | 589,824 | 655,104 | 1,114,112 | 1,114,112 | 10 | 9 |
| 9 | 524,288 | 2,621,440 | 2,883,072 | 4,980,736 | 4,980,736 | 11 | 10 |
| 10 | 2,097,152 | 11,534,336 | 12,581,888 | 22,020,096 | 22,020,096 | 12 | 11 |

**What the undo costs against the add.**

* **Pulses: a little more.** 16,309,134 against 14,913,080 over the ten widths, as predicted exactly: the amount that takes a sum back is a number of w + 1 bits, where b is one of w.
* **Visits: exactly the same.** 28,428,060 each, and equal at every width. This was predicted wrong. Summed over every case, undoing flips as many switches as adding did. Case by case they differ: in the drawn cases at 11 to 317 bits the adds made 50,909,052 visits and the undos 50,701,000.
* **Ticks: the same again.** The add is busy for at most w + 2 ticks and the undo for w + 1. The whole program is twice the add.
* **It can start one tick sooner and no sooner.** For w = 1 to 6, started at tick w + 2 the undo is never refused; started at any earlier tick some case is refused, 16,800 of 94,656 in all (2,730 when the program is built, a second pulse driven into the bottom site on the carry's tick; 14,070 when run, a pulse driven onto a site a carry is arriving at). Every one of the 77,856 not refused restored every switch.

The undo is not the add played backwards. It is more adding, to the same column, of a different amount. The amount is worked out outside the machine: the pulses that go in are those of the two's complement of what was added.

## Which wires forget

**A wire forgets exactly when it closes a loop.** If a pulse put in at the destination can reach the source (the destination is at or west of the source and at or south of it), some port is no longer one-to-one. If it cannot, every port still is. And the ports spoiled are exactly those from which a pulse can reach the source.

| Shape | Tame wires | Keep every port one-to-one, by the list | By rule A | Rule A right | Rule B right |
|---|---:|---:|---:|---:|---:|
| 1 by 7 | 315 | 147 | 147 | 315 | 315 |
| 1 by 8 | 476 | 224 | 224 | 476 | 476 |
| 1 by 9 | 684 | 324 | 324 | 684 | 684 |
| 2 by 4 | 200 | 86 | 86 | 200 | 200 |
| 3 by 3 | 232 | 100 | 100 | 232 | 232 |

These are the held-out shapes: 1,907 tame wires, 881 that keep and 1,026 that lose, and the rules were right on all of them the first time they met them. With the 830 of the exploration (which earn nothing), that is all 2,737 tame wires of native_loop.md, 1,486 of them losing.

What blocks the undo, by argument and not by measurement: without a loop the wire fires once or not at all, according to whether the first pulse passes the source, and the pulse it sends cannot disturb the path that decided that, so the state after still says which happened. With a loop the pulse the wire sends can come round to the source and fire it again, how often depending on the state, and two different states can be brought to one.

## What this shows

* **The machine runs backwards by its own rule.** The inverse step is the forward step read with 0 and 1 changed over. A complemented grid, or a transposed one, is the same grid running the other way in time.
* **Every pulse can be undone by pulses**, with no state read and no search at run time: by going on round the cycle, or far more cheaply by a few pulses into other ports. The lengths do not depend on the state, so an undo is a fixed sequence for each port.
* **The corner is the one place that cannot be undone sideways.** It is the only way into site 0.
* **A column that adds also subtracts, in the same program**, and taking a sum back flips exactly as many switches in all as making it did.
* **Feedback forgets only through a loop.** A wire that sends its pulse where it cannot come back keeps the machine reversible; one that can come back does not.

## Departures and additions

* **A trial before the whole run.** The tool was first run on 1 by 2 and 2 by 2 in every mode, on the adder at 1, 2 and 12 bits, `adder-limit`, `adder-gap 2`, `adder-dump 3 3`, and `rule` on the exploration's list, to see that it ran. Those outputs were seen, the limit of 317 among them. No fault was found and no line of the tool was changed afterwards.
* **The whole run was made twice, the tool unchanged.** The first took 13 seconds, with the two undos witnessed on every state and port for shapes of at most 8 sites, 2,000 drawn for 9 to 12 sites and 200 for larger (26,242 cases a backend, all agreeing), and 200 or 50 cases a shape through Python. Since there was time, the witness was widened to every state and port for shapes of at most 12 sites and 2,000 drawn for larger, and 200 a shape through Python, and everything was run again in 65 seconds. The outputs kept are the second run's. The totals of every other output were the same in both.
* **How the witnesses divide.** Per backend: 16,771,794 forward pulses, 16,771,794 undone in the complemented grid, 4,255,602 undone in the transposed grid (the 15 shapes whose transposed shape the runtime builds); of 206,994 cases, 145,962 same-port undos (the rest do not fit in 640 ticks) and 182,237 other-port undos (the rest have none); 3,105,656 adder programs. Python: 7,200 each of the three one-pulse kinds, 5,467 same-port, 5,820 other-port, 200 adder programs at 1 to 317 bits.
* **Transposing was tested by the tool for all 36 shapes**, though the runtime does not build a grid 4, 5 or 7 to 18 wide. For 21 shapes it rests on the tool's lines alone.
* **The rule tool was also run on the exploration's 12 shapes** and that output kept (`out-reverse-wires-explored.txt`). It earns nothing. The 1 by 1 has no tame wire and no line.
* **Part 3's early start is run in the runtime only**, on both backends, whose lines are the same; the tool's rule has no part in it beyond saying what the start was.
* **The reason given for rule A is an argument.** Only the rule's fit is measured.

## Limits

* Shapes of at most 18 sites. For the other-ports undo, every state for shapes of at most 12 sites and 16 drawn states for the twelve larger ones; that the answer does not depend on the state is measured only that far.
* The shortest other-port sequence is the fewest pulses, then the fewest ticks among those, each pulse let out before the next goes in. Pulses inside together were not tried for an undo.
* The mirror needs the host. No way was found, or looked for, to complement a grid or transpose it with pulses.
* The adder's undo is the two's complement worked out by the host. A column was not made to work out what to take back from what it had been given.
* Wires: one wire, tame wires only, shapes of at most 9 sites, and the truth about each wire is the loop tool's list, which this tool reads and does not remake. No undo was built for a grid with a wire, kept or not.
* Nothing is proved. Every count is of cases run.

## To run it again

```
bash run.sh REPO SCRATCH
```

where `run.sh` is the script kept beside the tool's build in the scratch directory; it does exactly this, eight jobs at a time:

```
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o reverse experiments/native/reverse.c build/libsg.a -ldl -lpthread
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o loop experiments/native/loop.c build/libsg.a -ldl -lpthread
for each of the 36 shapes W H:
    reverse inverse W H;  reverse mirror W H;  reverse undo W H
    reverse witness-mirror W H                 (and with REVERSE_BACKEND=scalar)
    reverse witness-undo W H N                 (N = 0 to 12 sites, 2000 above; and scalar)
    reverse dump W H 200 | python3 -B -S experiments/native/reverse.py
for W = 1 to 317:  reverse adder W all (to 10) or 1000 (above)   (and scalar)
for W = 1 to 6:    reverse adder-gap W                           (and scalar)
reverse adder-limit
for W in 1 2 3 8 21 31 63 64 100 317:  reverse adder-dump W 20 | python3 -B -S experiments/native/reverse.py
for 1 7, 1 8, 1 9, 2 4, 3 3:  LOOP_WIRES=1 loop machine W H | grep '^wire' | reverse rule
```
