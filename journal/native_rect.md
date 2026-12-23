# Rectangles: the number system of a bare grid, and wired grids designed by arithmetic

**Exploration, the rules, the held-out tests and the predictions, written 23 December 2026. The exploration had been run and read; nothing in the held-out tests had been run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[What a bare grid does](native_grid.md) found by listing every state which counters each bare shape of at most 12 sites holds: a 2 by 2 is two counters to 4, a 3 by 3 is counters to 16, 16 and 2, a 3 by 4 is 32, 16 and 8. It gave no formula. [A counter to any number](native_modulus.md) wrote a rule for columns, and found that rectangles count to 17 and 38 where a two-wire column does not, with no rule; thirteen numbers up to 64 had no two-wire counter at all in the 20 shapes it tried. [An exact divider](native_share.md) found fifths in a 2 by 3 with one wire and seventeenths in a 2 by 6 with two, by trying every net.

Every design rule so far is for a line. This is about rectangles. The related published objects are the sandpile and rotor-router groups of a directed graph. What is borrowed from them is where to look. Every claim below is measured here.

A site is named by x, its place east of the west column, and y, its place north of the south row. Sites are numbered from the south-west, east along each row.

## Exploration (declared; it earns no credit)

* `rect bare` on six shapes of at most 12 sites (1 by 5, 2 by 3, 2 by 5, 3 by 3, 3 by 4, 6 by 2): the matrix rule below against every state. It agreed on every state and pulse, and gave the counters that the earlier journal lists.
* The matrix rule's own values were worked out, with no grid stepped, for widths 2 to 6 and heights 1 to 34. The closed forms for widths 2 and 3 below were read off those values. Width 6 showed no short pattern.
* `rect explore` on 21 shapes: columns of 1 to 9 sites, 2 by 1 to 2 by 6, 3 by 1 to 3 by 4, 6 by 1 and 6 by 2. Every design of at most two wires, every entry port, every state. A first version also ran columns of 10, 11 and 12. What it showed: the law below gave the length of every cycle and the pulses at every site in every cycle of every design; a design rests from every state exactly when the law's determinant is above zero. The start all at 0 is often not on a cycle. Two earlier rules for the start and three for the delays were tried and dropped. With the start and delays below, every design the rule calls safe was on a cycle and ran a clean turn; of the others most did and some did not.
* `rect scan`, which steps nothing, on every shape below, for numbers up to 1,024. Its merged output, the catalogue, was read: which numbers have a design, and the designs for 17, 25, 37, 38 and 57.
* `rect run`, `rect witness`, `rect dump`, `rect bare-witness` and `rect bare-dump` were tried only on shapes of at most 12 sites, to see that they ran. Of the 84 catalogue designs on rectangles of at most 12 sites, 80 worked; the 4 that did not are not safe.
* The law was worked out by hand for one family of two-wire designs in 2 by h grids, h from 4 to 30, and gave 17, 37, 77, 157, 317, 637: the closed family below. Only the 2 by 6 member was stepped.

No bare grid of more than 12 sites, no design on a rectangle of more than 12 sites and no design on a column of more than 12 sites has been stepped.

## Rule one: the number system of a bare W by H grid

**The counters.** Take whole-number polynomials in one letter x and throw away x^W and every higher power. Write the H-th power of (2 - x) that way: its coefficient of x^k is C(H, k) times 2^(H - k), with a minus sign when k is odd. Make the W by W matrix whose row i is that list moved i places right. Put the matrix in diagonal form by whole-number row and column steps (its Smith form). The diagonal entries are the counter sizes. All are powers of two and their product is 2^(W x H).

In closed form, as powers of two:

* Width 1: one counter, 2^H.
* Width 2: 2^H and 2^H when H is even; 2^(H + 1) and 2^(H - 1) when H is odd.
* Width 3: 8 times the whole part of H / 8 is added to each of three numbers that depend on the remainder of H by 8: remainder 0 gives 0, 0, 0; 1 gives 3, 0, 0; 2 gives 4, 2, 0; 3 gives 4, 4, 1; 4 gives 5, 4, 3; 5 gives 7, 4, 4; 6 gives 8, 6, 4; 7 gives 8, 8, 5.
* Width 6: no closed form is offered. The matrix rule gives the sizes.

**What a pulse adds.** A pulse at the site (x, y) adds the polynomial x^x times (2 - x)^y. For a port in the south row that is a power of x; in the west column a power of (2 - x). The column steps that made the matrix diagonal, applied to the polynomial's coefficients, give its digits, one in each counter.

**Reading.** The number a state holds is the sum, over the sites holding 1, of the site's weight: what a pulse at that site adds, less what a pulse at the site north of it adds (nothing, off the top). An empty grid holds zero.

**Writing.** To get the state from the digits: undo the column steps, which turns the digits into a number of pulses waiting at each south port of an empty grid. Then settle them in one pass from the south-west, a row at a time: a site that n pulses reach sends the larger half north if it holds 0, the larger half east if it holds 1, the rest the other way, and flips if n is odd. No pulse is stepped. The same pass, from any state and with pulses waiting at any ports, gives the state after and the count through every exit.

So the state after any pulses is: read the state, add the count at each port times that port's digits, write the sum.

## Rule two: the law of a wired grid

A design is a grid, an entry port, and at most two wires. A wire's destination is a port, not its own source and not the entry port, and two wires do not share a destination, as in the earlier journals.

The part of a pulse at site a that reaches site b through the bare grid is p(a, b) = C(dx + dy, dx) / 2^(dx + dy), where b is dx east and dy north of a, and 0 if b is west or south of a. Let f_i be the pulses at the source of wire i for each pulse put in at the entry port e. Then

f_i = p(e, s_i) + the sum over wires j of p(d_j, s_i) x f_j.

That is one equation for one wire and two for two. If its determinant is not above zero the design does not come to rest. Otherwise the pulses at any site v for each pulse in are p(e, v) + the sum over j of p(d_j, v) x f_j, and half of that is how often v sends each way. **The turn N is the smallest number of pulses for which every site sends a whole number of times each way. The grid is back after N pulses, each exit of a site on the edge sends exactly that site's whole number, and there is a carry when that number is 1 at some edge site.** A wire that no pulse can reach is left out of the equations.

## Rule three: the design

**The start.** Every site holds 1, except a site whose northern neighbour is a wire's source, which holds 0.

**The delays.** Wire k (0 or 1), from source s to destination d, has delay W + H + k + (x + y of d) - (x + y of s).

**Safe.** A design is *safe* if a pulse from each wire's destination cannot reach the other wire's source in both directions at once (the wires are not *crossed*), and no site has one source to its north and the other to its east. For safe designs the start is claimed to be on a cycle and every pulse clean. For the others nothing is claimed beforehand.

**The catalogue.** `rect scan` applies the law, and steps nothing, to every design on every shape the runtime builds with at most 64 sites and W + H at most 34: columns of 1 to 33, 2 by 1 to 2 by 32, 3 by 1 to 3 by 21, 6 by 1 to 6 by 10. 98 shapes. For each N from 2 to 1,024 it keeps, for lines (W or H is 1) and for rectangles apart, the first design with turn N and a carry, and the first with turn N whose exit counts add up to every p from 1 to N - 1 (a design that gives every share p in N). First means: fewest wires; then safe before not safe; then fewest sites; then the narrower; then in the order the tool tries them. The merged list is the catalogue, 788 lines, SHA-256 `37d640f30a8d7890215e2494eaea56cebc3cc1b035888f80385c7efcb504fb38`. It is fixed here.

This is a search, but over arithmetic. No design in it was chosen by stepping it. It is not a rule that writes the wires from the digits of N; I found none.

**One closed family.** For K from 2 up, a 2 by (K + 4) grid counts to 5 x 2^K - 3 with a carry: entry port at (0, K + 2); a wire from (1, K + 1) to (1, 0); a wire from (1, K + 3) to (0, K + 1). K = 2 is the 17 of the earlier journals. These designs are crossed, so not safe.

## What the catalogue says before anything is run

By the law alone, within the 98 shapes and two wires:

* Lines count with a carry to 229 of the numbers from 2 to 1,024: the 225 the two-wire column rule claims, and 204, 408, 680 and 816.
* Rectangles count with a carry to 217 of them. 84 of those no line has, among them 17, 25, 37, 38 and 57.
* Of the thirteen numbers the earlier journal found no counter for, three have a rectangle design, none of them safe: 25 in a 3 by 6, 37 in a 2 by 7, 57 in a 3 by 7. Ten have none: 19, 33, 34, 35, 39, 41, 43, 50, 51, 53.
* Every share: lines give 229 numbers, rectangles 113, of which 28 no line has, among them 17, 25, 37 and 57.

## What is measured

The tool has its own few lines for the rule of the grid and the wires. They are checked against the runtime and the Python simulator.

**1. The number system on held-out shapes.** Every shape the runtime builds of 13 to 64 sites: columns of 13 to 64, 2 by 7 to 2 by 32, 3 by 5 to 3 by 21, 6 by 3 to 6 by 10. 103 shapes. None was run in exploration. For the 15 of at most 20 sites, every state: whether every state reads as a different number, whether writing gives the state back, and whether a pulse at every port adds that port's digits. For all 103: 2,000 drawn states each, read and written back; 200 drawn pulses at drawn ports stepped, against the digits and against the one pass with its exit counts; drawn counts too large to step, the digits against the one pass (arithmetic against arithmetic, not a measurement of the machine); and for every port whose pulses come round in at most 2^22, stepped from three states until the state returns.

**2. Reading.** For the 15 shapes with every state: for each site, whether its switch is the sum mod 2 of fixed binary digits of the number, or of minus the number, in the counters as the tool lays them out.

**3. The catalogue and the family on held-out shapes.** Every catalogue design and the family for K from 3 to 7, built with the start and delays of the rule and stepped for 2N pulses. It **works** if nothing is refused, no two pulses arrive at one site on one tick, every pulse rests, the start comes back first at pulse N and next at 2N, every site has the law's count over the first N, every exit sends the law's count in every window of N consecutive pulses, and (a counter) some exit sends once a turn or (shares) the exit counts add up to every p. Held out: designs on rectangles of more than 12 sites and on lines of more than 9. No design is changed after it is run.

**Witnesses.** Bare: 200 drawn runs of 24 pulses on each of the 103 shapes through the runtime, scalar and NEON, every tick against the tool and the end against the digits; 20 a shape through Python. Wired: every design of part 3 that the tool can cut into programs, 2N pulses, every tick, scalar and NEON; one drawn program from each through Python.

## Predictions

1. **On the 15 held-out shapes with every state: every state reads as a different number, writing gives every state back, and every pulse adds as the rule says.** *Firm.*
2. **On all 103 held-out shapes, every drawn case agrees**: written back, 200 pulses by the digits, 200 pulses by the one pass with every exit count. *Firm.*
3. **Every port that can be stepped comes round exactly when the rule says**, and the product of the counters is 2^sites in all 103. *Firm.*
4. **The closed forms give the matrix rule's counters** for every held-out shape of width 1, 2 and 3: 95 shapes. *Firm* for widths 1 and 2, *tentative* for 3, whose table was read off heights up to 34.
5. **A rectangle has no reading by digits.** In each of the 7 held-out rectangles with every state, at most 3 sites are sums mod 2 of binary digits, of the number or of minus it; in each of the 8 columns every site is, of minus the number. *Tentative.*
6. **Every safe catalogue design on a held-out shape works first time.** *Firm.*
7. **In every design run, safe or not, if nothing is refused, no two arrive together and the start comes back at all, it comes back first at pulse N and every count is the law's.** *Firm.*
8. **More than four in five of the not-safe catalogue designs on held-out shapes work.** *Tentative.*
9. **The rectangle designs for 25, 37 and 57 work first time**, as counters and as dividers that give every share. *Tentative*: none is safe.
10. **The family works for K = 3 to 7**: 37, 77, 157, 317, 637. *Tentative.*
11. **The runtime agrees with the tool** on every program, bare and wired, scalar and NEON, and every bare run ends as the digits say. *Firm.*
12. **Python agrees** on every program it runs. *Firm.*

Not predicted, and reported: how long the longest pulse takes; how many designs have a pulse too long for one runtime program.

## What would change the conclusion

* If prediction 1 or 2 fails on any shape, the matrix rule is not the number system of the grid and is withdrawn for that shape; it is not mended to fit.
* If prediction 6 fails, the rule for the start or the delays is wrong, and "safe" does not mean what it says.
* If prediction 7 fails, the law is wrong, and so is everything the catalogue says, including that ten numbers have no design.
* If 8, 9 or 10 fail, those designs count as the law says only from another start or with other delays, or not at all; which is reported.
* Whatever happens, that ten numbers have no design is a statement about 98 shapes and two wires under the law, not that none exists.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `243dd201e3b6c4254cc54ad6df956333f21760b5cf338ed744841082c23561be` (its first 14,051 bytes).*

Eleven predictions held and one failed in part. Every held-out test was run once, on the tool as it stood at the freeze; see Departures for what was printed differently afterwards.

| | Prediction | Result |
|---|---|---|
| 1 | On the 15 held-out shapes with every state: every state a different number, written back, every pulse adds as the rule says | **Held.** 4,038,656 states: 4,038,656 different numbers, 4,038,656 written back. 59,056,128 pulses, one at every port of every state: 59,056,128 add as the rule says. |
| 2 | On all 103 held-out shapes every drawn case agrees | **Held.** 206,000 drawn states written back, of 206,000. 206,000 runs of 200 pulses: the end by the digits is the stepped end in 206,000; by the one pass, with every exit count, in 206,000. |
| 3 | Every port that can be stepped comes round exactly when the rule says; the counters multiply to 2^sites | **Held.** 1,913 ports stepped from three states each: 5,739 of 5,739 first back exactly when the rule says. 969 ports come round in more than 2^22 and were not stepped. The product is 2^sites in 103 of 103. |
| 4 | The closed forms give the matrix rule's counters for widths 1, 2, 3 | **Held.** 52 of 52, 26 of 26 and 17 of 17. This is arithmetic against arithmetic. |
| 5 | In each of the 7 held-out rectangles at most 3 sites are read by binary digits; in each column every site is, of minus the number | **Failed in part.** Columns: every site, of minus the number, in 8 of 8. Rectangles: at most 3 in only 2 of 7 (2 by 7 and 2 by 9). 3 by 5, 3 by 6 and 6 by 3 have 4. 2 by 8 has 9 of 16 and 2 by 10 has 11 of 20, of minus the number. |
| 6 | Every safe catalogue design on a held-out shape works first time | **Held.** 200 of 200: counters 107 of 107 (45 lines, 62 rectangles), every share 93 of 93 (45 and 48). |
| 7 | If clean and the start comes back at all, it comes back first at N with every count the law's | **Held.** 782 of 782, over all 793 designs run. The other 11 never came back to the start. |
| 8 | More than four in five not-safe catalogue designs on held-out shapes work | **Held.** 227 of 234: counters 134 of 141 (lines 49 of 49, rectangles 85 of 92), every share 93 of 93. |
| 9 | The rectangle designs for 25, 37 and 57 work first time, as counters and for every share | **Held.** 6 of 6. |
| 10 | The family works for K = 3 to 7 | **Held.** 5 of 5: 37, 77, 157, 317, 637, each back first at N, every share. |
| 11 | The runtime agrees with the tool | **Held.** Bare: 20,600 of 20,600 programs on NEON and the same on scalar, 1,523,679 ticks each; every run ends as the digits say, 20,600 of 20,600 on each. Wired: 4,451 of 4,451 programs on each, 2,555,797 ticks and 4,697,768 links each; 793 of 793 designs agree throughout, and the tool could cut every one into programs. |
| 12 | Python agrees | **Held.** Bare: 2,060 of 2,060 programs. Wired: 793 of 793, one from each design. |

The longest any single pulse took was 52 ticks.

## The number system of a bare rectangle

**There is a formula, for the counters and for what every port adds, and it was right on every held-out shape.** A pulse at (x, y) adds x^x (2 - x)^y, where x^W and (2 - x)^H count as nothing. A 2 by 3:

| | Counters to 16 and to 4 |
|---|---|
| A pulse at port 0, the corner, adds | 1, 0 |
| at port 1, east of it | 6, 1 |
| at port 2, north of the corner | 12, 3 |
| at port 4, the top of the west column | 12, 0 |
| The six sites weigh | 5,1 and 10,3; 0,3 and 4,2; 12,0 and 8,0 |

The state holding 1 at sites 0 and 3 is the number (5 + 4, 1 + 2) = (9, 3). `out-rect-group.txt` has this for the 2 by 3, 3 by 3 and 2 by 6.

Counters of the held-out shapes, a few of the 103:

| Shape | Counters | | Shape | Counters |
|---|---|---|---|---|
| 2 by 7 | 2^8, 2^6 | | 3 by 21 | 2^23, 2^20, 2^20 |
| 2 by 32 | 2^32, 2^32 | | 6 by 3 | 2^8, 2^6, 2^4 |
| 3 by 5 | 2^7, 2^4, 2^4 | | 6 by 10 | 2^14, 2^14, 2^9, 2^9, 2^7, 2^7 |

**Which part has a closed formula.** Widths 1 and 2: yes, and for width 2 it follows by hand from the matrix, whose three entries are 2^H, H x 2^(H-1) and 2^H. Width 3: a table with period 8 in H, which matched the matrix rule for every height from 1 to 34 worked in exploration and the 17 tested; it is not proved. Width 6: the counters come from the 6 by 6 matrix; I have no closed form. What each port adds comes from the matrix's column steps at every width; I have no closed form for the digits beyond the polynomial itself.

**Why it should be so** (an argument, not a result). A site that has had two pulses is back as it was and has sent one north and one east. So two pulses at a site count the same as one at each neighbour: twice (x, y) is (x, y + 1) plus (x + 1, y), and a neighbour off the edge counts nothing. With the east step called x, the north step must be 2 - x.

## Reading

**From state to number: a sum of fixed weights**, one for each site holding 1. It held on all 4,038,656 states.

**From number to state: one pass of halving from the south-west.** It held on the same states and on 206,000 drawn.

**There is no reading one switch at a time by binary digits, except in a column.** In a column every switch is one binary digit of minus the number: the column shows how many pulses are still to come before it is empty. In the 7 rectangles checked, between 3 and 11 sites can be read that way and the rest cannot, in the counters as the tool lays them out. Another choice of counters of the same sizes might read more sites; that was not tried. So: reading is a weighted sum, writing is a pass with carries, and neither is a lookup of digits.

## Design in rectangles

**The law is a rule for what any wired design does.** In exploration it gave the length of all 8,534,217 cycles of the 75,735 designs that rest, and the pulses at every site in each. Held out, it gave the turn and every count for all 782 designs whose start came back.

**Design is then a search over the law, not over the machine.** 571,941,596 designs on 96 shapes were tried against the law with no pulse stepped; 2,654,011 have a turn of at most 1,024. Of the 434 catalogue designs on held-out shapes, 427 worked the first time they were stepped; all 200 safe ones did.

**What rectangles count to that lines do not.** Lines: 229 numbers up to 1,024. Rectangles: 217, of which 84 have no line design. 78 of those 84 worked; 6 did not (272, 300, 324, 456, 544, 648). With lines and rectangles together 313 of the 1,023 numbers have a design and 307 a working one.

| N | Design by the law | Result |
|---:|---|---|
| 17 | 2 by 6, entry 8, wires 7 to 1 and 11 to 6 | works (explored shape) |
| 25 | 3 by 6, entry 15, wires 5 to 9 and 17 to 2 | works, first time |
| 37 | 2 by 7, entry 10, wires 9 to 1 and 13 to 8 | works, first time |
| 38 | 3 by 3, entry 2, wires 7 to 0 and 8 to 1 | works (explored shape) |
| 57 | 3 by 7, entry 18, wires 8 to 12 and 20 to 2 | works, first time |
| 77, 157, 317, 637 | the family, 2 by 8 to 2 by 11 | work, first time |
| 204, 408, 680, 816 | columns of 10, 11, 11, 12 sites, safe | work, first time |

**Of the thirteen numbers with no two-wire counter before, three now have one: 25, 37 and 57.** Each also gives every share: twenty-fifths, thirty-sevenths, fifty-sevenths.

**Ten have none within these bounds: 19, 33, 34, 35, 39, 41, 43, 50, 51, 53.** No design of at most two wires, on any of the 96 shapes (columns to 33 sites, 2 wide to 32 high, 3 wide to 21, 6 wide to 10), has turn N with an exit that sends once a turn, by the law. This is a bounded search under a measured law. It is not a proof that none exists. The count of designs with a turn of at most 1,024 stops growing with height: 49,510 in every column from 31 to 33 sites, 31,385 in 2 by 21 to 2 by 32, 27,659 in 3 by 14 to 3 by 21. That suggests taller grids add nothing, and does not show it. Doubling is not free in a rectangle: 17 has a design and 34 has none, 25 has one and 50 has none.

**Of the 783 numbers from 65 to 1,024 that the two-wire column rule does not claim, 83 have a design by the law and 77 a working one.** The other 700 have none within these bounds.

**Every share.** Fifths: 2 by 3, entry 4, one wire 5 to 0, the design the earlier journal found by trying every net; the law puts it first. Seventeenths: the 2 by 6 above. Rectangles give every share of 113 numbers up to 1,024, of which 28 have no line design; all 28 worked. 257 numbers have a design for every share, in a line or a rectangle.

**One closed family, and no general rule.** A 2 by (K + 4) grid with the two wires given counts to 5 x 2^K - 3: 17, 37, 77, 157, 317, 637 all work. I found no rule that writes a rectangle's wires from the digits of N. What a wire puts back is a number of paths over a power of two, a binomial number and not a free one, as the earlier journal supposed; the law makes that exact, and the search over it is what there is.

## What did not work

Eleven catalogue designs failed, 7 on held-out shapes and 4 on explored ones. All eleven are two-wire rectangle counters that are not safe. In every one nothing was refused, no two pulses arrived together, and every pulse rested; the start by rule was not on a cycle, so the grid never came back to it. The numbers: 52, 104, 208, 272, 300, 324, 416, 456, 544, 648, 832. Five of them (52, 104, 208, 416, 832) have a line design that works. Whether these eleven count as the law says from another start was not run.

No design failed by counting to another number, and no safe design failed.

## Departures and additions

* **The frozen text says 98 shapes for the catalogue. It is 96**: 33 + 32 + 21 + 10. The list of shapes in the same sentence is right.
* **Prediction 5 failed in part**, as the table says. The frozen claim "a rectangle has no reading by digits" is too strong for 2 by 8 and 2 by 10, where more than half the sites read as digits of minus the number.
* After the held-out run, `rect run` was changed to print "held-out" or "explored" on each line and to print its summary split that way, with the count for prediction 7 and the longest pulse. The lines that apply the rule, the law, the start, the delays and the test were not changed. Every output was then made again with the tool as it now is. The counts are the same as in the first run: 440 of 451 counters and 342 of 342 share designs.
* The catalogue made again by the final tool has the frozen SHA-256.
* The exploration output kept, `out-rect-explore.txt`, covers the 21 shapes named. The earlier run on columns of 10 to 12 is not kept.
* The counts in rows 1 to 4, 11 and 12 for bare grids are sums over the lines of `out-rect-bare.txt`, `out-rect-bare-witness.txt` and `out-rect-bare-recount.txt`, one line a shape. The split of rows 6 and 8 into lines and rectangles, and the counts of numbers with a design, are counts of lines of `out-rect-run.txt` and `out-rect-catalog.txt`.
* The witness runs every design, the 198 counters and 156 share designs on explored shapes included; the 793 are the 788 catalogue lines and 5 family lines. Where a counter and a share design for one N are the same design, it is run for each.

## Limits

* **No rule writes the design from N.** The law tells what a design does; the designs come from trying every design against it. One family has a closed form.
* **Ten numbers up to 64, and 700 from 65 to 1,024, have no two-wire design within 96 shapes of at most 64 sites.** Nothing shows a larger grid, a column of more than 33 sites, or a third wire in a rectangle would not reach them; the any-wire column rule of the earlier journal reaches every number with more wires.
* The law is measured, not proved: on every cycle of every design in 21 small shapes, and on 782 held-out designs. It was tested for at most two wires.
* "Safe" is a sufficient condition found by exploration. 227 of 234 not-safe held-out designs worked too. No rule says beforehand which.
* Each design was run from the start the rule names, one pulse at a time, each left to rest. Other starts, warm-up from an arbitrary state, and trains were not run. A share design here is exact over every window of N pulses from that start; evenness inside the window was not measured.
* Bare shapes of at most 64 sites, one grid. Every state only up to 20 sites; above that, 2,000 drawn states a shape. Ports whose pulses come round in more than 2^22 were checked by drawn runs only.
* The reading result is for the counters as the tool lays them out.
* The width-3 closed form is a fitted table. The width-6 counters have no closed form here.

## To rebuild and re-run

From the repo root, with T a scratch directory. Each job is one small script; they are run eight at a time.

```
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o $T/rect experiments/native/rect.c build/libsg.a -ldl -lpthread

# exploration, 21 shapes: one job each, "$T/rect explore W H", joined in shape order into out-rect-explore.txt
# the catalogue, 96 shapes: one job each, "$T/rect scan W H 1024 > $T/scan/WxHH.txt", then
cat $T/scan/*.txt | grep '^scanned' > experiments/native/out-rect-scan.txt
cat $T/scan/*.txt | grep '^cand' | sort -k2,2 -k3,3 -k4,4n -k5,5n -k6,6n -k7,7n -k8,8n -k9,9n | awk '!seen[$2" "$3" "$4]++' > experiments/native/out-rect-catalog.txt
# bare, 103 shapes: one job each
$T/rect bare W H 2000;  $T/rect bare-witness W H 200;  RECT_BACKEND=scalar $T/rect bare-witness W H 200
$T/rect bare-dump W H 20 | python3 -B -S experiments/native/rect.py
# the designs
(cat experiments/native/out-rect-catalog.txt; $T/rect family 3 7) > $T/designs.txt
$T/rect run < $T/designs.txt > experiments/native/out-rect-run.txt
($T/rect witness < $T/designs.txt; RECT_BACKEND=scalar $T/rect witness < $T/designs.txt) > experiments/native/out-rect-witness.txt
$T/rect dump 100000 < $T/designs.txt | python3 -B -S experiments/native/rect.py > experiments/native/out-rect-recount.txt
($T/rect group 2 3; $T/rect group 3 3; $T/rect group 2 6) > experiments/native/out-rect-group.txt
```

The whole sweep took under four minutes on eight cores: exploration 90 seconds, the scan 60, the bare shapes and both design witnesses under 30.
