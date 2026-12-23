# A counter to any number: a column, wires, and a rule that writes the design

**Exploration, the design rule, the held-out test and the predictions, written 23 December 2026. The exploration had been run and read; the held-out test had not been run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[What a bare grid does](native_grid.md) found that a bare grid counts only in powers of two. [A grid that feeds itself](native_loop.md) found that one wire from a site back to a port gives cycles of 3, 5, 6, 7, 10, 12, 14, 15, 31, 63 and other lengths. Nobody knew how to choose the wire for a wanted number.

The specification of a **counter to N**: one grid of a shape the runtime builds, at most two wires, a named starting state and a named entry port, such that

* (a) every pulse comes to rest, nothing is refused, and no two pulses arrive at one site on one tick;
* (b) from the starting state, pulses into the entry port bring the grid back to the starting state after exactly N pulses and not before;
* (c) a named carry, an exit or a site being active, happens on exactly one of every N pulses.

A **wire** from a source site to a destination port with a delay: whenever the source is active, a pulse is put in at the destination that many ticks later. The runtime has no standing wire; it is written as one link for every tick. A link reserves its destination on its tick, so the entry port cannot be a wire's destination and two wires cannot share one.

## Exploration (declared; it earns no credit)

A trial tool tried every design of at most two wires on 20 shapes of at most 12 sites (columns of 2 to 9, rows of 2, 3 and 6, and 2 by 2, 2 by 3, 2 by 4, 2 by 5, 2 by 6, 3 by 2, 3 by 3, 3 by 4, 6 by 2), with every entry port, every starting state, and delays of 1, 2 and W + H for each wire. It followed each cycle of states and counted the pulses at every site and through every exit. I read its results for N from 2 to 64 only. Of the longer cycles it printed I read one thing, that the longest was 2,048. What I saw:

* Every N from 2 to 64 is the length of some cycle in some of these designs.
* With an exit that fires exactly once a cycle, every N from 2 to 64 has a design except 13: 19, 25, 33, 34, 35, 37, 39, 41, 43, 50, 51, 53, 57. In columns alone, 17 and 38 are missing as well. For 17 the one such design found was in the 2 by 6 grid and for 38 in the 3 by 3.
* No design had a site active exactly once in a cycle. It cannot: a site that has had an odd number of pulses holds the other bit, so the grid is not back where it started. A carry that is a site being active must therefore be active at least twice. So the carry here is an exit.
* The column designs that carry fell into a pattern, and the rule below is that pattern. The lines of the tool that hold the rule were then written and run for N from 2 to 64: within two wires the rule claimed 48 of the 63 numbers and all 48 worked; with as many wires as it needs all 63 worked. The 15 it did not claim are the 15 that the columns of the exploration did not reach.
* The chain below was tried on the four ordered pairs of 3 and 4, and the witnesses on N from 2 to 64. All agreed.
* To choose what could be run in the time, the mode that tries every design on a column was timed on 8 and 9 sites with its output thrown away.

Nothing was run for any N above 64, for any other chain, or for a column of more than 9 sites.

## The design rule

A column is a binary counter. A site holding 0 passes a pulse north and one holding 1 lets it out east, so a pulse into site j adds 2^j, the carry running north. The rule puts the missing part of a power of two back in each time the count runs off the top.

**Given N at least 2.** Write N = 2^v x M with M odd. Write M in binary: it has T digits, at positions 0 to T - 1 from the low end. Positions 0 and T - 1 hold 1.

1. **M = 1.** A column of v sites. Entry port: site 0. No wire.
2. **Otherwise.** Let e be the lowest position from 1 up at which M has a 1 digit. A column of T + e + v sites. Entry port: site e. One wire from site T to site 0, delay 1. For every position j at which M has a 0 digit, one wire from site 0 to site j, delay 1, or delay 2 if j = 1.
3. **Start:** every switch at 0. **Carry:** a pulse leaving north from the top site.

This uses 1 + (the number of 0 digits of M) wires. Call it the **any-wire rule**; it claims every N.

**The two-wire rule**, which is the specification's: N is claimed when

* M = 1, or M has no 0 digit (M = 2^T - 1, one wire), or M has exactly one 0 digit (M = 2^T - 1 - 2^j, two wires): the design is the one above; or, failing those,
* M = (2^a - 1)(2^b - 1) with 2 <= a <= b, taking the smallest such a: a column of a + b + 2 + v sites, entry port site 2, a wire from site a to site 0 and a wire from site a + b + 1 to site a + 1, both of delay 1, start and carry as above.

Otherwise the two-wire rule does not claim N. By arithmetic alone it claims 177 of the 960 numbers from 65 to 1,024: 4 bare, 30 with no 0 digit, 100 with one, 43 products.

**Why it should work.** In rule 2 every pulse in at site e adds 2^e. Each time a pulse reaches site T the wire puts one in at site 0, which adds 1, and site 0 being active adds 2^j for every 0 digit of M: together 2^T - M. So site T is reached once for every M x 2^e added from outside, that is once every M / 2^e pulses, and since every site must be reached an even number of times before the grid is back, the grid is back after M pulses with site T reached 2^e times. The e - 1 sites above halve that to two pulses at the top, one of which leaves north. The v sites more double the count v times. In a column pulses all move north in step and never meet; the delays keep each delivery off a site a pulse is arriving at.

**To chain** a counter to A into a counter to B: build the first for A and the second for 2B, both by the any-wire rule, as two grids in one program. One link, delay 1, from the top site of the first to the entry port of the second. Pulses go into the first; the carry is a pulse leaving north from the top of the second. The second is built for 2B because the top site of the first is active twice in each of its turns, once for the pulse that leaves north and once for one that leaves east, and a link can only have a site for its source.

**What blocks the rest, as I understand it before the test.** What a wire feeds back is fixed by the routes from its destination to its source: each route of length L carries one part in 2^L. In a column there is one route, so each wire puts back one power of two, and two wires put back two. In a grid 2, 3 or 6 wide the number of routes is a binomial number tied to L. Neither is a free whole number, so a wanted N is met only when its arithmetic happens to fit.

## What is measured

The tool has its own few lines for the rule of the grid and the wires. They are checked against the runtime and the Python simulator, below.

**1. The held-out numbers: every N from 65 to 1,024.** For each, the design the two-wire rule writes, if it claims N, and the design the any-wire rule writes. Each is run from its start for N pulses, each pulse followed to rest. It **works** if no pulse is refused, no two pulses arrive together, every pulse comes to rest, the start comes back first at pulse N, and the carry happens exactly once. No design is adjusted after it is run. Also counted: the pulses at every site in one turn, the sites, and the ticks.

**2. Held-out chains.** Every ordered pair (A, B) with A and B from 2 to 24, 529 pairs, of which only the four pairs of 3 and 4 were tried; and 12 drawn pairs with A and B from 65 to 200. Each is run for A x B pulses: works if the whole of both grids is back first at pulse A x B and the carry happens exactly once.

**3. Is the two-wire rule all a column can do.** Every design of at most two wires on a column of 10 sites and of 11, as in the exploration: each number counted with an exit that fires once a cycle, and whether the two-wire rule claims that number; and whether each design of the two-wire rule that fits in the column is among those found.

**Witnesses.** Every run of parts 1 and 2 through the runtime, scalar and NEON, cut into programs that start and end at rest and fit the runtime's 640 ticks and 2,048 links: every tick's active sites and switches compared with the tool's. 150 drawn programs of single counters from 65 to 1,024 and 150 of chained pairs from 2 to 24 through Python: final switches and the pulses at every site.

## Predictions

1. **Every design the two-wire rule writes for N from 65 to 1,024 works first time**: all 177. *Firm.*
2. **Every design the any-wire rule writes for N from 65 to 1,024 works first time**: all 960. *Firm.*
3. **In every one of those designs, every site has an even number of pulses in a turn and the top site exactly two.** *Firm.*
4. **Every one of the 529 pairs counts to the product and carries once.** *Firm.*
5. **Every one of the 12 drawn pairs from 65 to 200 does.** *Firm.*
6. **In columns of 10 and of 11 sites, every number counted within two wires with an exit once a cycle is one the two-wire rule claims.** *Tentative.*
7. **Every design of the two-wire rule that fits in 10 or 11 sites is among those found there.** *Firm.*
8. **The runtime agrees with the tool** on every program, scalar and NEON. *Firm.*
9. **Python agrees** on every program it runs. *Firm.*

Not predicted, and reported: the sites and ticks each counter uses; on which pulse the carry falls; how many wires the any-wire rule needs.

## What would change the conclusion

* If prediction 1 or 2 fails for any N, the rule is wrong as written and is not a design rule; which N and how is reported, and the rule is not mended to fit.
* If prediction 6 fails, columns can do more within two wires than the rule knows, and the list of numbers it claims is not the limit of a column. It is already known not to be the limit of every grid: 17 and 38 were seen in rectangles.
* If predictions 4 or 5 fail, counters built this way cannot be chained by their carry and a larger count cannot be made from smaller ones.
* Whatever happens, the two-wire rule does not claim every N. If 1 holds, what is shown is a rule for 177 of 960, a rule for all 960 that spends more wires, and by chaining, products of those.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `3918052058319f589cbff73358e5761a1a0a4e1ea445c721f832df5e2a0373d2`.*

Eight predictions held and one failed. Every design the rule wrote for a held-out number worked the first time it was run.

| | Prediction | Result |
|---|---|---|
| 1 | Every design the two-wire rule writes for N from 65 to 1,024 works first time | **Held.** It claims 177 of the 960 numbers; 177 of 177 work. Refused 0, arriving together 0, not at rest 0. |
| 2 | Every design the any-wire rule writes for N from 65 to 1,024 works first time | **Held.** 960 of 960. |
| 3 | Every site has an even number of pulses in a turn and the top site exactly two | **Held.** 177 of 177 and 960 of 960. |
| 4 | Every one of the 529 pairs from 2 to 24 counts to the product and carries once | **Held.** 529 of 529. |
| 5 | Every one of the 12 drawn pairs from 65 to 200 does | **Held.** 12 of 12; the products run from 4,958 to 20,400. |
| 6 | In columns of 10 and 11 sites, every number counted within two wires with an exit once a cycle is one the two-wire rule claims | **Failed.** 10 sites: 194 of 195, the other is 204. 11 sites: 266 of 269, the others are 204, 408 and 680. |
| 7 | Every design of the two-wire rule that fits in 10 or 11 sites is among those found there | **Held.** 145 of 145 and 202 of 202. |
| 8 | The runtime agrees with the tool | **Held.** Single counters: 3,079 of 3,079 programs on NEON and the same on scalar, 1,203,084 ticks each, all 1,003 designs agreeing throughout. Chains: 3,146 of 3,146 programs on each, 786,661 ticks each. |
| 9 | Python agrees | **Held.** 300 of 300 programs, 150 single and 150 chained, 99,204 ticks. |

## What was built

**A rule that writes a counter to any N from 2 up, and worked first time for all 960 held-out numbers.** It is a column; it needs one wire and one more for every 0 digit of the odd part of N. For 100 = 4 x 25, and 25 is 11001: a column of 10 sites, entry port site 3, wires from site 5 to site 0 and from site 0 to sites 1 and 2. For 65 to 1,024 the wires needed are:

| Wires | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Numbers | 4 | 30 | 100 | 195 | 246 | 209 | 120 | 45 | 10 | 1 |

**Within the specification's two wires the rule covers 177 of the 960**, and says which: N whose odd part is 1, or has no 0 digit, or has one 0 digit (134 numbers, the same designs as above), or is (2^a - 1)(2^b - 1) (43 numbers). Among 65 to 200 it is 41 of 136. The other 783 it does not claim.

**Sizes.** No two-wire design from 65 to 1,024 has more than 12 sites, and no any-wire design more than 19 (that one is 513, whose 0 digits put the entry port at site 9). The longest any single pulse took to come to rest was 13 ticks. Counting through all N pulses took 206,968 ticks in all for the 177 two-wire designs, whose N sum to 88,350, and 1,143,974 for the 960 any-wire designs, whose N sum to 522,720: a little over two ticks a pulse. The line for each N, with its sites and ticks, is in `out-modulus-test.txt`. A few:

| N | Rule | Column of | Entry | Wires (source > destination) | Longest pulse | Ticks for N pulses |
|---:|---|---:|---:|---|---:|---:|
| 65 | any-wire | 13 | 6 | 7>0, 0>1, 0>2, 0>3, 0>4, 0>5 | 10 | 437 |
| 93 | two-wire, product 3 x 31 | 9 | 2 | 2>0, 8>3 | 8 | 330 |
| 100 | any-wire | 10 | 3 | 5>0, 0>1, 0>2 | 8 | 322 |
| 127 | two-wire, no 0 digit | 8 | 1 | 7>0 | 9 | 256 |
| 200 | any-wire | 11 | 3 | 5>0, 0>1, 0>2 | 8 | 646 |
| 1,000 | two-wire, one 0 digit | 12 | 2 | 7>0, 0>1 | 10 | 2,106 |
| 1,023 | two-wire, no 0 digit | 11 | 1 | 10>0 | 12 | 2,048 |

The 384 sites and 640 ticks of the runtime did not bind: the largest design is 19 sites, and a count longer than one program was run as several, each starting and ending at rest.

**The carry falls on the first pulse of each turn**, in all 177 and all 960. From every switch at 0 the first pulse runs straight up the column and out of the top; the count then runs N - 1 pulses before the next. A counter that carries on its last pulse instead would start from the state after one pulse; that was not built.

**Chains count to the product.** Every one of 529 pairs from 2 to 24 and 12 drawn pairs from 65 to 200: the whole of both grids is back first at pulse A x B, and one pulse leaves north from the top of the second. The largest, 170 into 120, counted 20,400 in 19 sites with 6 wires. The second counter of a pair is built for 2B, not B, because a link takes two pulses across in each turn of the first.

## Which numbers two wires reach (exploration, and prediction 6)

This table is the exploration, made again by the tool as finally written: 77,027 designs over the 20 shapes. It earns no credit as a test.

* With one wire or none, 25 of the numbers from 2 to 64 have a counter with a carry: 2 3 4 5 6 7 8 10 12 14 15 16 20 24 28 30 31 32 40 48 56 60 62 63 64.
* 25 more need two: 9 11 13 17 18 21 22 23 26 27 29 36 38 42 44 45 46 47 49 52 54 55 58 59 61.
* 13 have none in these shapes: 19 25 33 34 35 37 39 41 43 50 51 53 57. Each of them is the length of some cycle, but no exit fires exactly once in it.
* In all 54,699 pairs of a design and a cycle length of at most 64 that it has, no site was active exactly once in a cycle: 0.

| N | Fewest wires for a cycle of N, and the smallest grid | Fewest wires with a carry, and the smallest grid | Smallest column with a carry |
|---:|---|---|---|
| 2 | 0, 1 by 2 | 0, 1 by 2 | 2 sites, 0 wires |
| 3 | 1, 1 by 3 | 1, 1 by 3 | 3 sites, 1 wire |
| 4 | 0, 1 by 2 | 0, 1 by 2 | 2 sites, 0 wires |
| 5 | 1, 2 by 3 | 1, 2 by 3 | 5 sites, 2 wires |
| 6 | 1, 1 by 4 | 1, 1 by 4 | 4 sites, 1 wire |
| 7 | 1, 1 by 4 | 1, 1 by 4 | 4 sites, 1 wire |
| 8 | 0, 1 by 3 | 0, 1 by 3 | 3 sites, 0 wires |
| 9 | 2, 1 by 6 | 2, 1 by 6 | 6 sites, 2 wires |
| 10 | 1, 3 by 3 | 1, 3 by 3 | 5 sites, 2 wires |
| 11 | 2, 1 by 5 | 2, 1 by 5 | 5 sites, 2 wires |
| 12 | 1, 1 by 4 | 1, 1 by 4 | 4 sites, 1 wire |
| 13 | 2, 1 by 5 | 2, 1 by 6 | 6 sites, 2 wires |
| 14 | 1, 1 by 5 | 1, 1 by 5 | 5 sites, 1 wire |
| 15 | 1, 1 by 5 | 1, 1 by 5 | 5 sites, 1 wire |
| 16 | 0, 1 by 4 | 0, 1 by 4 | 4 sites, 0 wires |
| 17 | 2, 2 by 4 | 2, 2 by 6 | none |
| 18 | 2, 1 by 6 | 2, 1 by 6 | 6 sites, 2 wires |
| 19 | 2, 2 by 4 | none | none |
| 20 | 1, 2 by 3 | 1, 2 by 3 | 5 sites, 2 wires |
| 21 | 2, 1 by 7 | 2, 1 by 7 | 7 sites, 2 wires |
| 22 | 2, 1 by 6 | 2, 1 by 6 | 6 sites, 2 wires |
| 23 | 2, 1 by 6 | 2, 1 by 6 | 6 sites, 2 wires |
| 24 | 1, 1 by 5 | 1, 1 by 5 | 5 sites, 1 wire |
| 25 | 2, 2 by 5 | none | none |
| 26 | 2, 1 by 6 | 2, 1 by 6 | 6 sites, 2 wires |
| 27 | 1, 2 by 5 | 2, 1 by 6 | 6 sites, 2 wires |
| 28 | 1, 1 by 5 | 1, 1 by 5 | 5 sites, 1 wire |
| 29 | 2, 1 by 6 | 2, 1 by 7 | 7 sites, 2 wires |
| 30 | 1, 1 by 6 | 1, 1 by 6 | 6 sites, 1 wire |
| 31 | 1, 1 by 6 | 1, 1 by 6 | 6 sites, 1 wire |
| 32 | 0, 1 by 5 | 0, 1 by 5 | 5 sites, 0 wires |
| 33 | 2, 2 by 4 | none | none |
| 34 | 2, 2 by 4 | none | none |
| 35 | 2, 2 by 5 | none | none |
| 36 | 1, 2 by 5 | 2, 1 by 7 | 7 sites, 2 wires |
| 37 | 2, 2 by 5 | none | none |
| 38 | 2, 3 by 3 | 2, 3 by 3 | none |
| 39 | 2, 2 by 5 | none | none |
| 40 | 1, 2 by 4 | 1, 2 by 4 | 6 sites, 2 wires |
| 41 | 2, 2 by 6 | none | none |
| 42 | 2, 1 by 7 | 2, 1 by 7 | 7 sites, 2 wires |
| 43 | 2, 2 by 5 | none | none |
| 44 | 1, 3 by 4 | 2, 1 by 6 | 6 sites, 2 wires |
| 45 | 2, 1 by 8 | 2, 1 by 8 | 8 sites, 2 wires |
| 46 | 2, 1 by 7 | 2, 1 by 7 | 7 sites, 2 wires |
| 47 | 2, 1 by 7 | 2, 1 by 7 | 7 sites, 2 wires |
| 48 | 1, 1 by 6 | 1, 1 by 6 | 6 sites, 1 wire |
| 49 | 2, 1 by 8 | 2, 1 by 8 | 8 sites, 2 wires |
| 50 | 2, 2 by 5 | none | none |
| 51 | 2, 2 by 6 | none | none |
| 52 | 2, 1 by 6 | 2, 1 by 6 | 6 sites, 2 wires |
| 53 | 2, 2 by 6 | none | none |
| 54 | 1, 2 by 6 | 2, 1 by 7 | 7 sites, 2 wires |
| 55 | 2, 1 by 7 | 2, 1 by 7 | 7 sites, 2 wires |
| 56 | 1, 1 by 6 | 1, 1 by 6 | 6 sites, 1 wire |
| 57 | 2, 2 by 6 | none | none |
| 58 | 1, 2 by 6 | 2, 1 by 7 | 7 sites, 2 wires |
| 59 | 2, 1 by 7 | 2, 1 by 7 | 7 sites, 2 wires |
| 60 | 1, 1 by 6 | 1, 1 by 6 | 6 sites, 1 wire |
| 61 | 2, 1 by 7 | 2, 1 by 8 | 8 sites, 2 wires |
| 62 | 1, 1 by 7 | 1, 1 by 7 | 7 sites, 1 wire |
| 63 | 1, 1 by 7 | 1, 1 by 7 | 7 sites, 1 wire |
| 64 | 0, 1 by 6 | 0, 1 by 6 | 6 sites, 0 wires |

For the 48 numbers up to 64 that the two-wire rule claims, its column is the smallest column found for 31 (for 2 it is a single site, smaller than any shape explored). For the other 16, all even, the search found a column one or two sites shorter: the rule doubles by stacking sites on top, and a shorter way exists.

**Prediction 6 failed: a column can do a little more within two wires than the rule knows.** In 80,591 designs on columns of 10 and 11 sites, 4 of the 464 numbers found are not the rule's: 204 (in both), 408 and 680. They are 4 x 51, 8 x 51 and 8 x 85. The design for 204 in 10 sites is entry port site 0, a wire from site 0 to site 2 and a wire from site 9 to site 1. Here the first wire does a different job: every pulse in also puts one in at site 2, so each counts for 5, and the column counts 510 in fives and twos. The rule has no such design. 51 and 85 themselves were not found.

## What blocks the rest

* **In a column, a wire can put back only one power of two.** The any-wire rule shows that this is all that is in the way: give it one wire for each 0 digit and every N works. Two wires give the numbers with at most one 0 digit, the products of two such counters stacked in one column, and the few of prediction 6.
* **Rectangles reach some of the others, but by accident of arithmetic, not to order.** 17 has a counter with a carry in the 2 by 6 and 6 by 2 grids and 38 in the 3 by 3 and 3 by 4; no column of at most 9 sites has either. I found no rule for them.
* **A site cannot be the carry of a counter that comes back to its start.** A site active an odd number of times leaves its switch changed. Measured: 0 in the exploration, and in every rule design every site had an even count. The carry is an exit; a chain must tap the top site, which is active twice a turn, and build the next counter for twice its number.
* **19, 25, 33, 34, 35, 37, 39, 41, 43, 50, 51, 53 and 57** have no counter with a carry within two wires in any of the 20 shapes tried. Whether a larger grid has one is not known. Each is built by the any-wire rule with 3 to 5 wires.

## What this shows

* **The question "how do you choose the wire for a wanted number" has an answer in a column:** read the number in binary. One wire from the site above the top digit back to the bottom puts back 1; a wire from the bottom site to each 0 digit puts back the rest.
* **Any number, to order, costs wires in proportion to its 0 digits,** not a search. Two wires is enough for 177 of 960 numbers from 65 to 1,024.
* **Counters compose.** Chained by one link they count to the product, exactly, in one runtime program.

## Departures and additions

* The frozen text says that for 17 the one design with a carry found was in the 2 by 6 grid and for 38 in the 3 by 3. The tool as finally written finds 17 in the 2 by 6 and the 6 by 2 (one design each), and 38 in the 3 by 3 (two) and 3 by 4 (one). I had read only the smallest.
* The frozen text says no design in the exploration had a site active exactly once in a cycle. The trial tool had counted that only for the 1 by 4 and 2 by 3 shapes before I changed it to count something else. The count was put back into the tool after the freeze and is 0 over all 20 shapes.
* After the first full run, three things were added to what the tool prints: that count; in the summary of the test, on which pulse the carry falls and how many designs use each number of wires; and the example design on each line of the column mode. The lines that apply the rule of the grid, the wires and the design rule were not changed. All outputs were made again with the tool as finally written: every line of every held-out result is the same as in the first run.
* The witness runs each different design once: 960 any-wire designs and the 43 product designs, 1,003. The other 134 two-wire designs are the same designs as the any-wire rule's.

## Limits

* **The specification as set, any N within two wires, is not met.** The two-wire rule covers 177 of 960 held-out numbers. The rule that covers all of them uses up to 9 wires.
* The rule is not the smallest design: for 16 of 48 small even numbers a shorter column exists.
* The held-out numbers stop at 1,024, and chains at pairs of 2 to 24 and 12 drawn pairs of 65 to 200. Chains of three were not run. Only the any-wire rule was used in chains.
* The search for what two wires can do covers 20 shapes of at most 12 sites, columns of 10 and 11 sites, and delays of 1, 2 and W + H. A design that works only at another delay would be missed. Nothing shows that 19 or the other 12 numbers cannot be reached in a larger grid.
* Pulses were sent one at a time, each left to come to rest. Trains into a counter were not run.
* Nothing is proved. The reasoning under "Why it should work" is an argument; the result is that the designs worked.
