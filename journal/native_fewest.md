# How few wires: the fewest for a counter, and the fewest for a reset

**Exploration, the arithmetic, the rules, the held-out tests and the predictions, written 23 December 2026. The exploration had been run and read; nothing marked held-out had been run, except where said.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Two open items, both about how many wires a part truly needs.

[A counter to any number](native_modulus.md) wrote a counter for every N with one wire and one more for each 0 digit of the odd part of N, up to 9 wires for N up to 1,024. Its search for what two wires can do stopped at 12 sites and three delays, and left thirteen numbers up to 64 with no counter that carries: 19, 25, 33, 34, 35, 37, 39, 41, 43, 50, 51, 53, 57.

[Deliberate forgetting](native_reset.md) found that no standing wire or pair resets a line beyond two and three sites, and reset a line of n sites with n - 1 wires stood one at a time, 596 links for 35 sites.

The specification of a **counter to N** is that journal's: one grid, an entry port, a starting state, wires that stand; every pulse comes to rest with nothing refused and no two pulses arriving at one site on one tick; the start comes back after exactly N pulses and not before; and one exit lets out exactly one pulse in every N, the **carry**. A wire runs from any site to a port that is not its own source, not the entry port, and not another wire's destination: the runtime writes a standing wire as a link for every tick, and two links, or a link and a driven pulse, cannot hold one port on one tick.

## The arithmetic (argued here, tested below)

**What a turn of a counter must satisfy.** Take a design and suppose it counts to N. Over one turn every switch comes back, so every site is active an even number of times, and it sends exactly half of its pulses north and half east. Write u(j) for the pulses at site j in one turn. Then

> u(j) = N if j is the entry, plus half of u at the site south of j, plus half of u at the site west of j, plus u(s) for every wire from s to j.

A carry is an exit that lets out one pulse a turn, so its site has u = 2. These are linear equations. Solved for one pulse in, they give a rate r(j) at every site. So a design can be a counter with a carry only if: the equations have one solution; no rate is negative; the smallest rate r* that is not 0 belongs to a site with an exit; every rate is a whole multiple of r*; and then **N = 2 / r\***, which must be a whole number. This needs no state and no delay. It is **necessary**: if the equations have no such solution, there is no counter in that design at any delay and from any start.

*Why one solution is forced.* Keep only the sites a pulse can reach. If the equations there had a growth factor of 1 or more, a row of weights y, none negative, would satisfy y A = g y with g at least 1, and then y (I - A) u = (1 - g) y u is not positive while it must equal N times y at the entry, which is positive because every reached site is reached from the entry. So the growth factor is below 1 and the solution is unique and positive.

Whether it is also **sufficient**, that a design passing the arithmetic does count to N with a carry at some delays, is not argued. It is measured.

**Delay.** [A grid that feeds itself](native_loop.md) measured that delay never matters where nothing is refused and nothing meets. I use that in one direction only and check it: the tool runs a design **with no clock**, each site taking the pulses waiting at it in any order. If nothing is refused and nothing meets, the run by the clock must end the same, for every choice of delays. Every run by the clock in this work is compared with the run with no clock.

**Two lower bounds that follow, as proofs.**

* *No wire: only powers of two, in every shape.* The rate at a site is a number of routes over a power of two, so 2 / r* is a whole number only if it is a power of two.
* *One wire in a column: only N = 2^v (2^T - 1).* With a wire from site s down to site d, T = s - d, the equations give u(s) = N 2^(e-d) / (2^T - 1) for an entry e between them, and halving above; a wire upward gives a power of two.

**A reset needs n - 1 links, as a proof.** A program is drives and links. Fix which of its L links fire. Then the pulses that enter the line are fixed, and a bare line takes each state to a different state: pulses in a line never meet. So at most 2^L starting states can end in any one state. A reset of a line of n sites ends every one of 2^n states in one of 2, the far end being free. So 2^n is at most 2 x 2^L: **L is at least n - 1**, for every program, every timing and every choice of ports. It does not bound the wires that stand or the wires put up, since one standing wire is many links.

## Exploration (declared; it earns no credit)

The tool was written and run in drafts on what follows. I read all of it. For counters I read results for N from 2 to 128 only, with two lapses named below.

* **The arithmetic against running**, every design from every starting state with no clock: every shape of 2 to 10 sites with 0, 1 and 2 wires, and with 3 wires except the column of 10. In every one the design had a turn with a carry and every wire firing exactly when the arithmetic said so, and of the same length. Every such design had delays at which it ran by the clock, and every run by the clock that was not refused ended as the run with no clock.
* **The fewest wires for N from 2 to 128**: every design by the arithmetic, 0, 1 and 2 wires on every shape the runtime builds of at most 40 sites, 3 wires on every shape of at most 24 sites, 4 wires on every shape of at most 14 sites, about 2.7 thousand million designs; for each N and each shape the first design that passed was run, by the clock, at delays from 1 to w + h + 2. Seen: 7 numbers need no wire, 28 need one, 52 need two, 39 need three and one, 99, needs four. In columns alone: 7, 21, 48, 49 and 2 (67 and 99). Of the thirteen: 25, 37 and 57 have a counter of two wires in a rectangle larger than was searched before (3 by 6, 2 by 7, 3 by 7); the other ten have none of two wires in any shape of at most 40 sites and have one of three wires in a column of 6 to 8 sites. One design that passed the arithmetic was not confirmed by running: three wires on the 6 by 4, for 40.
* **The factor rule**, below, was written from the designs seen, and run for N from 2 to 128: 127 of 127 worked, from every switch at 0, with the delays the rule gives. It uses 291 wires in all for those numbers; the any-wire rule of native_modulus.md 321; the fewest found in columns 272; the fewest found in any shape 253.
* **Two lapses.** While mending the rule I printed its design for 135 and ran its design for 315 once (it worked). Both are held-out numbers. They are run again with the rest and reported, but I claim no credit for them: the held-out numbers for credit are the other 894.
* **By arithmetic on N alone**, with nothing run: for N from 129 to 1,024 the factor rule writes fewer wires than the any-wire rule for 238 numbers, the same for 658 and more for none; 3,334 wires in all against 3,776; at most 8 wires and 18 sites.
* **Standing wires on a column**, every set of k wires to different ports: by running from every state for columns of 2 to 7 sites (k up to 5), and by the arithmetic alone for 8, 9 and 10 sites (k of 3, 4 and 5). Seen: the states left, the far end dropped, are 2^(n-1) times the determinant of the wires' equations, in every set that rests from every state; a set rests from every state exactly when the arithmetic says its equations are sound. The fewest standing wires that reset a column of n = 2 to 10 sites: 1, 2, 3, 3, 4, 4, 5, 4, 5. So n - 1 at once works and is not needed.
* **Wires put up and taken down**, columns of 2 to 5 sites, every choice of wires for every pulse, with no clock. Seen: fewest wires put up 1, 2, 3, 3 with any wires; 1, 2, 3, 4 with one standing at a time; 1, 3, 7, 15 with one place only. Fewest pulses with one place only 1, 5, 13, 29.
* **The link rule**, below: columns of 5, 12, 100 and 320 sites, and 321, which the runtime cannot hold; a chosen state at 5 and 100; pulses one tick apart, the sequencer, the carry, the late start and the standing form at 5 sites only.
* **The fan**, below, at 2 to 10 sites; **the ladder**, below, at 2, 3, 5 and 9 sites. With the delays first tried the ladder was refused at 5 sites; the delays in the rule below are the mended ones. At 9 sites it did not run by the clock inside the runtime's ticks from every state; with no clock it reset.

Not run before this text: any counter for N above 128 other than the two lapses; four wires against running; any column of 11 or more sites for standing wires; the fan above 10 sites; the ladder above 9; the link rule at any other length.

## The design rules

### Counters: the factor rule

Write N = 2^v x M, M odd. Write M as a product of odd numbers greater than 1, in the way that makes the sum over the factors of (1 + the number of 0 digits of the factor) least; of equal ways, the one found first trying no split, then the smallest divisor first. That sum is the number of wires. Sort the factors, largest first: X0, X1, ..., Xr. If X0 has fewer than r + 1 - v binary digits, use the one factor M instead.

1. **M = 1.** A column of v sites, entry port site 0, no wire.
2. **The bottom stage** is for X0, with T binary digits. Sites 0 to T. One wire from site T to site 0, delay 1. One wire from site 0 to site j for each 0 digit j of X0, delay 1, or 2 if j = 1. The entry port is site e: the lowest position that is at least 1, at least r + 1 - v, and holds a 1 digit of X0; or site T if there is none.
3. **A stage for each other factor** X, with B binary digits, stacked above in the order X1, X2, ...: B + 1 sites. One wire from its top site to its site a, counted from its own bottom, for each 1 digit a of 2^B - X, delay 1.
4. **On top**, v + e - 1 - r bare sites.
5. **Start:** every switch at 0. **Carry:** a pulse leaving north from the top site.

With one factor this is the any-wire rule of native_modulus.md. *Why it should work:* the bottom stage passes 2^(e-1) pulses north for every X0 in; each stage above passes one for every 2X in; each bare site one for every two. The twos cancel against the raised entry.

### Counters: the arithmetic as the way to the fewest

For the fewest wires I know no rule that writes the design from N. The designs found read as chains: going down a column from the top the count at each site doubles, a wire into a site subtracts the count at its source, the entry subtracts N, and the bottom must come out at exactly nothing. The fewest wires is the shortest such chain, which is a search. So the second method is the search itself: every design by the arithmetic, fewest wires first, and the first that passes is run.

### Reset: the link rule

A column of n sites, site 0 at the bottom, the far end at the top.

> **For j from 0 to n - 2: drive one pulse into port j on tick 2j, and write one link, from site j + 1 on tick 2j + 1 to port j on tick 2j + 2.** The program is 2n - 1 ticks.

After it every site but the far end holds 0. It uses n - 1 driven pulses and n - 1 links, which is the least any program can use, by the proof above. *Why:* as in native_reset.md, the pulse into site j either finds 1, turns it to 0 and leaves, or finds 0 and goes north, where the link sees it and sends a second pulse that turns site j back to 0. A pulse set going on tick 2j is one site ahead of the next for ever, so they need not wait for one another.

**A chosen state.** After the reset, bare pulses and no link: the line reads as a number in which a site holding 0 is a 1 digit, and a pulse into port j adds 2^j. One pulse for each 1 digit of what must be added, highest port first, one tick apart from tick 2n - 1, then n ticks.

**From the machine's own parts.** (a) *A sequencer:* a second grid of one site; one driven pulse into it on tick 0; a link from it to port j of the line on tick 2j + 1 for every j, and the reset's links one tick later than above. One driven pulse and 2(n - 1) links. (b) *A counter's carry:* a counter to 5 by the factor rule beside the line, started one pulse past its start; five pulses into its entry; on the tick its top site is active on the fifth pulse, links from that site as in (a). (c) *What cannot be written.* A link names its tick. The carry's tick is known only by running the counter from the state it will start in, when the program is written. Two things are measured: the program of (b) started from each of the counter's other four states; and the same program with the links from the counter's top and the line's own links written for every tick, which asks for two links to one port on one tick.

### Reset: wires standing at once

**The fan:** n - 1 wires. One from the far end to site 0, delay n - 3, or 1 if that is less; one from site 0 to each site j from 1 to n - 2, delay 1, or 2 if j = 1. One pulse into port 0.

**The ladder:** k wires on a column of n = 2^(k-1) + 1 sites. One from the far end to site 0, delay 1; one from site 2^i - 1 to site 2^(i+1) - 1 for each i from 0 to k - 2, delay 2^(i+1). One pulse into every port, lowest first.

## What is measured

**Counters.**

1. *The arithmetic against running, held out:* every design of exactly four wires on every shape of 5 to 8 sites, from every starting state with no clock, and every such design that carries at every delay from 1 to 4.
2. *The fewest wires for N from 129 to 1,024:* the same sweep as in the exploration (0, 1, 2 wires to 40 sites; 3 wires to 24; 4 wires to 14), with the table for 2 to 128 made again by the tool as finally written. For each N: the fewest wires with a design confirmed by running, the smallest grid, the same for columns alone.
3. *The factor rule, held out:* its design for every N from 129 to 1,024, run from every switch at 0 for N pulses by the clock. It **works** if no pulse is refused, no two arrive together, every pulse rests, the start comes back first at pulse N and the carry leaves exactly once. No design is changed after it is run.

**Reset.**

4. *The link rule, held out:* every column of 6 to 319 sites except 12 and 100: from every state up to 11 sites, from 500 drawn states above. A chosen state, drawn for each start: columns of 6 to 160 sites except 100, 200 drawn starts each above 11 sites. Pulses one tick apart: 6 to 12 sites. The sequencer and the carry: 6 to 12 sites from every state of the line, and the sequencer at 50, 200 and 319 sites from 500 drawn. The late start and the standing form: 6 to 12 sites.
5. *Standing wires:* the exploration's sweeps made again; and by the arithmetic alone, every set of 4 wires on columns of 11 to 17 sites, and of 5 wires on a column of 11.
6. *The fan* at 11 to 14 sites from every state. *The ladder* with 5 wires on 17 sites from every state, and with 6 wires on 33 sites from 100,000 drawn states, with no clock.
7. *Wires put up and taken down:* the exploration's sweep for 2 to 5 sites made again.

**Witnesses.** Every design of the table and of the factor rule, for every N from 2 to 1,024, through the runtime on NEON and scalar, cut into programs that start and end at rest: every tick's active sites and switches against the tool's. Every program of the reset parts through both the same way. Through Python: 300 drawn programs of table designs, 300 of rule designs, and 20 drawn programs of each mode of the link rule at each of 7, 40 and 150 sites where the mode runs there.

## Predictions

1. **For four wires the arithmetic and the run agree on every design**, and every run by the clock that is not refused and does not meet ends as the run with no clock. *Firm.*
2. **Every design the factor rule writes for the 894 held-out numbers works first time.** *Firm.* (135 and 315 are reported apart.)
3. **In the sweep for 129 to 1,024, every column design that is run because it passed the arithmetic is confirmed.** *Firm.* **In rectangles too.** *Tentative*: one was not, in the exploration.
4. **No N from 129 to 1,024 has a counter without a wire except 256, 512 and 1,024, in any shape; none has a counter of one wire in a column unless it is 2^v (2^T - 1).** *Firm*, as proofs.
5. **Every N from 129 to 1,024 has a counter of at most four wires in the shapes searched.** *Tentative.*
6. **The link rule resets every held-out column from every state run, with n - 1 links in 2n - 1 ticks; and reaches every chosen state run.** *Firm.*
7. **With the pulses one tick apart the reset is refused from every state**, at 6 to 12 sites. *Tentative*: seen at 5 sites.
8. **The sequencer and the carry reset the line from every state run.** *Firm.*
9. **The standing form cannot be built**: the runtime refuses it when it is written, at every length. *Firm.*
10. **The fan resets a column of 11 to 14 sites from every state, with no clock; and by the clock wherever the pulse rests within 640 ticks it ends the same.** *Firm.*
11. **The ladder with 5 wires resets a column of 17 sites from every state, with no clock.** *Tentative.* **With 6 wires, 33 sites, from every state drawn.** *Tentative.*
12. **No set of four standing wires resets a column of 11 to 17 sites.** *Tentative*: the pattern seen is that k wires forget at most 2^(k-1) sites.
13. **The runtime agrees with the tool** on every program, NEON and scalar. *Firm.*
14. **Python agrees** on every program it runs. *Firm.*

Not predicted, and reported: the table for 129 to 1,024; how often the factor rule uses the fewest wires found; what the late start does; the fewest standing wires for 11 sites.

## What would change the conclusion

* If prediction 1 or 3 fails, the arithmetic is not a way to design, only a way to rule out; which designs and how is reported.
* If prediction 2 fails for any N, the factor rule is not a rule; the numbers are reported and the rule is not mended to fit.
* If prediction 4 fails, the argument for the arithmetic is wrong and no bound in this work stands.
* If prediction 6 fails, the reset needs more than the proof's floor, or the pulses do need to wait for one another.
* If prediction 9 fails, a reset can be set off at a time not known when the program is written, and the part is the machine's own.
* If prediction 11 or 12 fails, the fewest standing wires do not follow the pattern seen, and only the table stands.

## Results

Run 23 December 2026. Tool: experiments/native/fewest.c and fewest.py. Outputs: experiments/native/out-fewest-*.txt. The frozen text above has SHA-256 761ecb749fa6cac3fa7a2c0a782f390b077e307885d22c59fe4e3851dc29bc7f.

| # | Prediction | Result | Counts |
|---|---|---|---|
| 1 | Four wires: arithmetic and run agree; a run by the clock not refused ends as with no clock | **Held** | 859,145 designs on the 8 shapes of 5 to 8 sites: agree on a number 24,476, agree on none 834,669, disagree 0. 6,265,856 choices of delay, 4,901,017 with nothing refused or met, 4,901,017 the same as with no clock |
| 2 | The factor rule works first time on the 894 held-out numbers | **Held** | 894 of 894. With 135 and 315: 896 of 896 |
| 3 | Every column design run for 129 to 1,024 is confirmed; in rectangles too | **Held** for columns; **Failed** for rectangles | Columns 41,956 of 41,956. Rectangles 2,830 of 2,834 |
| 4 | No counter without a wire but powers of two; one wire in a column only for 2^v (2^T - 1) | **Held** | 129 to 1,024: without a wire 256, 512, 1,024 and no other; 24 numbers of the form, 24 with a one-wire column, 0 others |
| 5 | Every N from 129 to 1,024 has a counter of at most four wires | **Held** | 896 of 896: 3 with none, 33 with one, 190 with two, 452 with three, 218 with four |
| 6 | The link rule resets every held-out column, n - 1 links, 2n - 1 ticks; reaches every chosen state | **Held** | 312 columns of 6 to 319 sites, 157,032 starts, 157,032 reset. Chosen: 154 columns, 37,528 starts, 37,528 reached |
| 7 | Pulses one tick apart are refused from every state | **Held** | 6 to 12 sites: 8,128 of 8,128 refused |
| 8 | The sequencer and the carry reset the line | **Held** | Sequencer: 10 columns, 9,628 of 9,628. Carry: 7 columns, 8,128 of 8,128 |
| 9 | The standing form cannot be built | **Held** | 6 to 12 sites: 8,128 of 8,128 refused when written, by the runtime on both paths |
| 10 | The fan resets 11 to 14 sites with no clock; by the clock the same where it rests | **Held** | 2,048, 4,096, 8,192 and 16,384 of as many states. At rest within 640 ticks: 84, 74, 66 and 60, each the same as with no clock |
| 11 | The ladder: 5 wires reset 17 sites; 6 wires reset 33 | **Held** for 5; **not measured** for 6 | 5 wires: 131,072 of 131,072 states, with no clock. 6 wires: 200 states drawn, every run cut short at 2^26 pulses |
| 12 | No four standing wires reset a column of 11 to 17 sites | **Held** for 11 to 16; 17 **not run** | States left at best, of 2^(n-1): 4, 8, 16, 32, 64, 128. Sets tried: 198,538,436 |
| 13 | The runtime agrees | **Held** | 275,324 programs, NEON 275,324, scalar 275,324 |
| 14 | Python agrees | **Held** | 1,060 of 1,060 programs |

## Findings

### Counters

**1. The fewest wires found, N from 2 to 128.** Bounds: every design with 0, 1 or 2 wires on every shape of at most 40 sites; 3 wires to 24 sites; 4 wires to 14 sites; shapes 1, 2, 3 or 6 wide, which are all the runtime builds. A number is listed under k wires when a design of k wires was confirmed by running and no design of fewer wires passed the arithmetic in those bounds. Numbers with no bracket have that design in a column. A bracket gives the smallest grid, and what a column needs.

* **No wire (7):** 2, 4, 8, 16, 32, 64, 128.
* **One wire (28):** 3, 5 (2 by 3; column 2), 6, 7, 10 (3 by 3; column 2), 12, 14, 15, 20 (2 by 3; column 2), 24, 28, 30, 31, 40 (2 by 4; column 2), 48, 56, 60, 62, 63, 80 (2 by 5; column 2), 84 (3 by 7; column 2), 88 (3 by 4; column 2), 96, 112, 120, 124, 126, 127.
* **Two wires (52):** 9, 11, 13, 17 (2 by 6; column 3), 18, 21, 22, 23, 25 (3 by 6; column 3), 26, 27, 29, 36, 37 (2 by 7; column 3), 38 (3 by 3; column 3), 42, 44, 45, 46, 47, 49, 52, 54, 55, 57 (3 by 7; column 3), 58, 59, 61, 66 (2 by 4; column 3), 68 (3 by 5; column 3), 72, 76 (3 by 5; column 3), 77 (2 by 8; column 3), 85 (2 by 9; column 3), 90, 92, 93, 94, 95, 98, 104, 105, 108, 110, 111, 116, 118, 119, 121 (3 by 8; column 3), 122, 123, 125.
* **Three wires (39):** 19, 33, 34, 35, 39, 41, 43, 50, 51, 53, 65, 67 (2 by 11; column 4), 69, 70, 71, 73, 74, 75, 78, 79, 81, 82, 83, 86, 87, 89, 91, 97, 100, 101, 102, 103, 106, 107, 109, 113, 114, 115, 117.
* **Four wires (1):** 99.

The whole table, 2 to 1,024, with the grid, the sites, the smallest grid for each number of wires and the design, is out-fewest-table.txt. Every one of its 1,023 designs was run again by the clock for N pulses: 1,023 work.

**2. The thirteen numbers.** A larger grid reaches three of them with two wires: **25** on a 3 by 6, **37** on a 2 by 7, **57** on a 3 by 7. The earlier search stopped at 12 sites; these need 18, 14 and 21. The other ten, **19, 33, 34, 35, 39, 41, 43, 50, 51, 53**, have no design of two wires that passes the arithmetic on any shape of at most 40 sites, and each has a counter of three wires in a column of 6, 7 or 8 sites. So a third wire reaches all thirteen, and a larger grid alone reaches three. For the ten this is a bounded search: a two-wire counter on more than 40 sites is not ruled out.

**3. From 129 to 1,024**, in the same bounds: 3 numbers need no wire, 33 one, 190 two, 452 three, 218 four. None needs more than four. In columns alone: 3, 24, 126, 478, 265. 125 of the 896 have their fewest only in a rectangle. The any-wire rule uses 3,776 wires for these numbers; the fewest found use 2,641. The largest grid a fewest design uses is 33 sites. For three and four wires the bounds bite: a number listed at four wires may have a three-wire counter on more than 24 sites.

**4. The arithmetic is exact with no clock and nearly exact by the clock.** In every design run from every state, 1,394,764 designs with the exploration's, the arithmetic and the run agree: 0 disagreements. In the sweep, 59,929 designs were run because they passed. None failed to rest, none had a turn of another length, none lacked the carry. 38 had no delays up to w + h + 2 at which nothing is refused or met: 2 in columns, both for N = 2, and 36 in rectangles. For each of those numbers but one a later design was confirmed; the one is 40 on the 6 by 4 with three wires, where the only passing design was not. Run from every state, 14 of 71,008 designs that carry had no delays that serve up to the most tried. So the arithmetic says what a design counts to; it does not say that delays exist.

**5. The lower bounds hold on everything found.** No wire: only the ten powers of two, in every shape. One wire in a column: exactly the 45 numbers 2^v (2^T - 1) up to 1,024, and every one of them has it. The column bound does not carry to rectangles: 16 numbers not of that form have a one-wire counter in a rectangle: 5, 10, 20, 40, 80, 84, 88, 160, 176, 320, 340, 352, 432, 640, 704, 864.

**6. The factor rule works, and is not the fewest.** 1,023 of 1,023 numbers from 2 to 1,024 work from every switch at 0, with the carry on the first pulse out of the top. Against the any-wire rule on 129 to 1,024: fewer wires for 238 numbers, the same for 658, more for none; 3,334 wires against 3,776; at most 8 wires and 18 sites. Against the fewest found: the same for 429 numbers, one more for 295, two more for 128, three more for 36, four more for 6, five more for 2 (257 and 577: the rule 8, the search 3). Against columns alone: the same for 506. The rule is better than one wire per 0 digit only where N has factors with few 0 digits; for a prime it is the any-wire rule. I found no rule that writes the fewest design from N. What the table shows is that the fewest is a search for the shortest chain, and that four wires were always enough up to 1,024.

### Reset

**7. Links: n - 1, and no fewer.** The link rule resets a column of n sites with n - 1 links and n - 1 driven pulses in 2n - 1 ticks, for every n run from 5 to 320, which is as long as the runtime's 640 ticks hold. By the proof no program does it with fewer links. native_reset.md used 596 links for 35 sites; this uses 34. A chosen state costs bare pulses only.

**8. Wires standing all at once.** Fewest that reset a column, every set of wires tried:

| sites | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 to 16 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| fewest standing wires | 1 | 2 | 3 | 3 | 4 | 4 | 5 | 4 | 5 | 5 | more than 4 |

So n - 1 standing at once does work (the fan, to 14 sites, and every set counted at 2 to 7), and is not needed from 5 sites on. The count is not steady: 9 sites need 4 and 8 sites need 5. The ladder gives k wires for 2^(k-1) + 1 sites: 2, 3, 5, 9 and 17 sites with 1 to 5 wires, each from every state, with one pulse into every port. Whether 6 wires do 33 sites is not measured. For 2 to 7 sites this is by running every set from every state; for 8 to 16 by the arithmetic, with the first set found then run from every state. In every set that rests from every state, the states left were what the arithmetic says: 2 to 7 sites, 89,476 sets.

By the clock the standing sets are slow or do not fit: the fan runs through the runtime to 6 sites, the ladder to 5; beyond that the pulses do not rest in 640 ticks from every state.

**9. Wires switched on and off between pulses**, columns of 2 to 5 sites, every choice:

| sites | 2 | 3 | 4 | 5 |
|---|---|---|---|---|
| fewest wires put up, any wires at once | 1 | 2 | 3 | 3 |
| fewest wires put up, one standing at a time | 1 | 2 | 3 | 4 |
| fewest put up, one wire in one place only | 1 | 3 | 7 | 15 |
| fewest pulses, one place only | 1 | 5 | 13 | 29 |
| fewest pulses, one standing at a time | 1 | 2 | 3 | 4 |

With bare pulses alone no sequence resets any of them. One wire moved from place to place needs n - 1 placings, the same as the links. One wire in one place, switched, can reset the line, at 2^(n-1) - 1 switchings in these four. Every example was run through the runtime: 588 programs.

**10. A reset from the machine's own parts: what is and is not expressible.**

* *Expressible:* one driven pulse into a one-site grid, and links from that site to the ports on the ticks the rule names. 319 sites, 636 links, one driven pulse. The reset is then one pulse to the machine.
* *Expressible:* links from a counter's top site on the tick it carries. The carry of a counter to 5 sets the reset off, 8,128 of 8,128.
* *Not expressible:* a reset set off whenever the carry comes. A link names its tick. Written for the tick of the fifth pulse and started from the counter's other four states, the same program was refused in 16,256 of 32,512 starts and came to rest in 16,256, with the line reset in 28: the links fired on other pulses or on none. Written for every tick, the program asks for two links to one port on one tick and the runtime refuses to build it, 8,128 of 8,128.

So the choice of tick must be known when the program is written. A counter can time a reset only if the writer has already run the counter.

## Departures and additions

* **The tool was changed after the first held-out run, and the sweep run again.** The first run showed two things the tool did not report: why a design that passed the arithmetic was not confirmed, and that the ladder's run was being cut short at 2^20 pulses and counted as not reset. Added: the four counts of why on each solved line; the two range lines of the table with the factor rule against the fewest and the lower bounds; the ladder's counts of runs at rest and cut short, its cap of 2^26 pulses, and drawn starts for it. No design, rule or search was changed. Every output file of every other mode is byte for byte the same in the first run and the last, the solved lines but for the added counts.
* **The ladder with 6 wires:** 200 drawn states, not 100,000. Each run is cut short, so more would say no more.
* **The ladder with 5 wires from every state** made the sweep 27 minutes, beyond the 10 it is meant to take. Everything else was done in about 10.
* **Four standing wires on 17 sites was not run:** the tool holds 16.
* **A sentence of the exploration was wrong.** It says every design that carries had delays at which it ran by the clock. Made again by the final tool, 12 of 46,532 had none up to the most tried.
* **Prediction 3 is counted from the tool's need lines**, by N and by shape; the tool's own totals cover 2 to 1,024 together. Those lines, 59,892 of them, are not saved; out-fewest-solve.txt keeps the solved line of each job.
* **Python did not run the carry and the late start at 150 sites:** those modes hold the line and the counter in one word of 64 switches. They ran at 7 and 40.
* A command to stop a sweep I had started was refused by the session's permission check. I did not try again; the sweep was left to finish.

## Limits

* The fewest wires are the fewest **in the bounds searched**: 40 sites for two wires, 24 for three, 14 for four, widths 1, 2, 3 and 6, wires only to ports. "Needs three" means no two-wire design passes the arithmetic on at most 40 sites, and the arithmetic is proved necessary. It is not a proof that none exists on a larger grid.
* A design is confirmed from the state reached from every switch at 0, at delays up to w + h + 2. The 38 not confirmed may work at longer delays.
* The factor rule is tested to 1,024. Its argument is a sketch, not a proof.
* Standing wires: columns only, wires to different ports, to 7 sites by running and 16 by arithmetic; 5 wires only to 11 sites. The arithmetic's count of states left is measured to agree with running, not proved.
* Wires switched between pulses: to 5 sites, with no clock; the examples by the clock.
* The link rule is run to 320 sites, the runtime's limit of ticks; above 11 sites from drawn states.
* Rectangles are not reset here: lines only.

## Commands

    cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o fewest experiments/native/fewest.c build/libsg.a -ldl -lpthread
    ./fewest brute W H K 128                      # W by H of 2 to 10 sites, K 0 to 3; 5 to 8 sites, K 4
    ./fewest solve W H K 1024 [E]                 # K 0 to 2 to 40 sites, K 3 to 24, K 4 to 14
    cat solve outputs | ./fewest table 1024 128 > out-fewest-table.txt
    grep "^design" out-fewest-table.txt | ./fewest run
    ./fewest rule 129 1024 | ./fewest run
    ./fewest rule 2 1024 | ./fewest witness
    ./fewest rule 2 1024 | ./fewest dump 300 | python3 -B -S experiments/native/fewest.py
    ./fewest stand N K ; ./fewest plan N ; ./fewest fan N ; ./fewest ladder K each
    ./fewest links N reset|chosen|close|sequencer|carry|late|standing [C]
    FEWEST_DUMP=20 ./fewest links 40 reset | python3 -B -S experiments/native/fewest.py
