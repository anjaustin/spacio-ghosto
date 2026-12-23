# Any share of a stream, to order

**Exploration, the two design rules, the distributor rule, the held-out test and the predictions, written 23 December 2026. The exploration had been run and read; the held-out test had not been run, except for the three lines named under "Seen too early".** Results follow in a later section; this section is not edited after the run.

## Where this starts

[An exact divider and distributor](native_share.md) wrote a p in q divider for five families of q and no others: of the 194 held-out denominators it had a design for 68 and none for 126, and none for seventeenths, nineteenths or twenty-fifths. It held itself to two wires. [A counter to any number](native_modulus.md) counts to every N by spending more wires: a column of T + e + v sites, entry at site e, a wire from site T to site 0 and a wire from site 0 to each 0 digit of the odd part. Nobody had asked what the exits of that counter do.

The specification is the one in native_share.md. A **p in q divider** is a net, a named entry port and a named set of exits such that of every q consecutive pulses into the port exactly p leave by the named exits: from every state the net can be in after a stated number of warm-up pulses, with every pulse coming to rest, nothing refused, and no two pulses arriving at one site on one tick. Here a net may be several grids in one program and may have any number of wires. Two things are kept as before: the entry port is never a wire's destination, and no two wires share a destination. A wire is written as one link for every tick.

## Exploration (declared; it earns no credit)

The tool was written and run before this section, on q from 2 to 64 and on the sizes named below. What was run and what was seen:

* `anyshare exits 2 64`: the any-wire counter for each q, from every state. **Each exit sends the same number of every q pulses from every state that recurs**, for all 63 q. Some set of exits gives every p from 1 to q - 1 for all 63. Sets of sites being active give about half of them. The numbers each exit sends fitted a short rule, given below, on all 63, and the longest way from any state to one that recurs fitted a formula on all 63.
* `anyshare test column 2 64` and `anyshare test even 2 64`: both rules below, every p in every q: 2,016 fractions each, all clean, all working with the stated warm-up. The column rule's worst evenness was 145/43 = 3.37 pulses; the even rule's was (q - gcd(p, q)) / q for every one of the 2,016, so below one pulse.
* The even rule was thought out before it was run and worked the first time it was run; its warm-up was thought out wrongly at first (without the hub's own warm-up) and corrected on paper before the run. The column rule's exit sizes and warm-up were read off the exploration.
* `anyshare split`: every bare grid of at most 16 sites, every one-wire grid of at most 7 sites, and every grid of 2 sites with two or three wires, for 3, 3 and 2 of 8, with delays 1, 2 and w + h. Seen: a bare 2 by 3 grid does it, and a bare 3 by 2; no bare grid of fewer than 6 sites does. A column of 3 sites with one wire does it. No grid of 2 sites does.
* `anyshare distribute 8 3 3 2` and `17 5 5 7`; `anyshare lists` for 200 drawn lists each of 2, 3 and 4 shares with q at most 64: all 600 built, clean and exact in every window. Most pulses did not give exactly one signal.
* `anyshare witness` for q = 17 to 20 on both rules and q = 60 on scalar; `witness-lists 6 64 3 20` on both backends; `dump` for q from 2 to 64 through Python (272 cases). All agreed.
* `anyshare cost column 2 9` and `20 25`, `anyshare cost even 2 12`: designs built, not run. `witness-one` for 1048575 in 1048577 and 2097151 in 2097153 (even rule) and 1 in 4194305 and 1 in 8388609 (column rule): the first of each pair ran and agreed on 300 pulses, the second was refused for having more than 2,048 links.

**Seen too early.** To time the sweep, `anyshare test even 250 250`, `anyshare witness even 250 250 1` and `anyshare test column 129 129` were run and their lines read. They are held-out denominators. They worked. They are run again with the rest, and the results count them apart.

Nothing else was run for any q above 64.

## The column rule

It is the counter, unchanged, with its exits named.

**The net.** Write q = 2^v x M with M odd. M has T binary digits; e is its lowest 1 digit from 1 up. If M is 1: a bare column of v sites, entry port site 0. Otherwise: a column of T + e + v sites, entry port site e, a wire from site T to site 0 with delay 1, and a wire from site 0 to site j for every 0 digit j of M, delay 1, or 2 if j is 1.

**What each exit sends.** Of every q pulses, site s is reached a(s) times: a(s) = a(s - 1) / 2, and 2^(e + v) more if s is 0 or a 0 digit of M below T, and q more if s is e. (For the bare column only the last applies.) Site s sends half of them east: a(s) / 2. The top site sends as many north as east.

**The signal.** Take the exits largest first, the north exit before an east exit of the same size and a higher site before a lower. Name each exit that sends no more than is still wanted of p. Nothing is searched.

**Warm-up:** the least whole number of pulses not below (2^T - M) / 2^e, and none for the bare column. **Program:** one pulse fits in 2h + 4 ticks, h the sites.

An example: 5 in 17. M = 17 is 10001, so T = 5, e = 4: a column of 9, entry 4, wires 5 > 0, 0 > 1, 0 > 2, 0 > 3. The exits send N 1, E8 1, E7 2, E6 4, E5 8, E4 16, E3 15, E2 14, E1 12, E0 8. Going down from 16 with 5 wanted: E6 (4) and then the north exit (1).

**Why it should give every p.** Each pulse into site e adds 2^e to a count held in the low T sites, and each time the count runs off the top the wires put 2^T - M back, so the count goes round M values and every exit repeats with it. The sizes run 1, 1, 2, 4, ... up the top of the column, and going down from site T - 1 each is at most twice the one above, so each size is at most one more than all the smaller ones together. A list like that reaches every number up to its sum by taking the largest that fits.

## The even rule

The column rule names exits by size, as native_share.md did, and so is rough inside each q pulses. The even rule builds the divider that is never a whole pulse out: it adds p for every pulse and takes q away each time the sum passes a mark, as one draws a sloping line on squared paper.

**Given p and q.** T is the least number with 2^T at least q. C = 2^T - q. K is the set of binary digits that p and C share.

* **The entry site I**: a grid of one site. The entry port.
* **The accumulator**: a column of T + 1 sites. Site j counts for 2^j; site T, the top, is reached once for each time the count passes 2^T.
* **The hub**, only if K is not empty: a column of three sites g0, g1, g2.

Wires:

* from I to accumulator site j for every digit j of p not in K, delay 2;
* from the accumulator's top site to site j for every digit j of C not in K, delay T;
* if K is not empty: from I to g2, delay 1; from g2 to accumulator site j for every j in K, delay 1; from the accumulator's top to g1, delay 2T - 2; from g1 to g0, delay 1.

**The signal:** a pulse leaving by either exit of the accumulator's top site.

**Warm-up:** if K is empty, the least whole number not below C / p. Otherwise the least not below 2^T / p plus the least not below K / p, K read as a number. **Program:** one pulse fits in 4T + 6 ticks.

An example: 5 in 17. T = 5, C = 15 (1111), p = 5 (101), K = 5. Sites: I is 0, the accumulator 1 to 6, the hub 7 to 9. Wires: 0 > 9, 9 > 1, 9 > 3 (the shared digits 0 and 2, through the hub), 6 > 2 and 6 > 4 (the other digits of C, delay 5), 6 > 8 (delay 8), 8 > 7. Signal: either exit of site 6. Warm-up 7 + 1 = 8.

**Why the hub.** A port takes one wire. A digit that both p and C have must be fed on every pulse and again on every pass of the mark. The hub's top site g2 is fed by I through its own port and by the top of the accumulator through g1 below it: g1 holds 0 at rest, so a pulse into it goes north to g2; the wire from g1 to g0 then sends a pulse up from g0 that finds g1 holding 1 and leaves east, and a second that leaves g0 east. Both are back at 0 and g2 has been active once. So g2 is active once for either cause, which a single port cannot do.

**Why it should work.** Once the count is at least C it stays between C and 2^T: it goes up by p, and when that passes 2^T the top site is reached once and C is put back, which is p - q in all. So the count less C goes round the numbers below q in steps of p, and the mark is passed on exactly p of any q consecutive pulses. After n pulses the number of signals differs from n x p / q by less than one. The delays put every group of pulses into the column at least T ticks after the group before it, and a pulse climbs one site a tick, so no pulse is put on a site another is arriving at; in a column pulses never meet.

## The distributor rule

For shares s1, s2, ... that sum to q: one entry site I and, for each share, the accumulator (and hub) of the even rule for that share in q, all fed from the same I. Output i is either exit of the top site of accumulator i.

The specification is native_share.md's: every output gets exactly its share of every q consecutive pulses. It does not promise that each pulse gives exactly one signal, and the exploration saw that it does not.

## What is measured

The tool has its own few lines for the rule of the grid and the wires. From them it builds, for a net, what one pulse does from every state: the state after, every exit, the ticks, and whether anything was refused or arrived together.

**1. The held-out dividers.** Every p from 1 to q - 1 for **every q from 65 to 256, and q = 512 and q = 1000**: 32,134 fractions, by each rule. For each:

* *clean*: from every state of the net, the pulse rests, nothing is refused, no two arrive together;
* *works*: after the stated warm-up, from every state left, every q consecutive pulses send exactly p out by the named exits. The fewest warm-up pulses that would do is measured too;
* *evenness*: over every such state and every prefix of at most q pulses, the largest difference between the signals so far and p/q of the pulses so far, printed as a count over q.

**2. The counter's exits**, for every q from 65 to 256, 512 and 1000, from every state: whether each exit sends the same number of every q pulses from every state that recurs, whether that number is the column rule's, and whether the longest way to a state that recurs is the rule's warm-up.

**3. Against native_share.md**, on the 68 held-out q for which it has a design: the worst evenness over p, the sites, the wires and the longest pulse in ticks, its rule against each of these two.

**4. The distributor.** 200 drawn lists each of 2, of 3 and of 4 shares, q drawn from 65 to 256, each list from 2 drawn states: the warm-up and then 3q pulses. Built, clean, every window of q exact for every output, the worst evenness, and how many pulses give no signal, one, or more. The smallest net for 3, 3 and 2 of 8 is the exploration's; it is made again by the tool as finally written and earns no credit.

**5. Cost.** For each rule: sites, wires, links (one for every wire and tick of a pulse's program) and ticks, against q; and the largest Q for which every p in every q up to Q fits one program of the runtime (384 sites, 640 ticks, 2,048 links).

**Witnesses.** Every design of both rules for q from 2 to 256, 512 and 1000 through the runtime, scalar and NEON, from one drawn state: the warm-up and then 2q pulses, each pulse a program, the state carried from one to the next. The final switches, the pulses at every site and every exit against the tool's; and every window of q pulses counted from the runtime's own trace. 100 of the drawn lists of each length the same way. Three drawn pulses of a drawn p for each q by each rule, and one of each of those lists, through the Python simulator, which shares no code with either.

## Predictions

1. **The column rule names a set of exits for every held-out fraction**: the sizes always reach p. *Tentative:* the argument above is mine and unchecked beyond 64.
2. **Every column-rule divider is clean and works with its stated warm-up**: all 32,134. *Firm.*
3. **In every held-out counter each exit sends the same number of every q pulses from every state that recurs, and it is the number the rule gives**; and the rule's warm-up is exactly the longest way to a state that recurs. *Firm* for the first, *tentative* for the warm-up.
4. **Every even-rule divider is clean and works with its stated warm-up**: all 32,134. *Firm.*
5. **The even rule's evenness is exactly (q - gcd(p, q)) / q for every fraction**, so no divider of it is ever a whole pulse from its share. *Firm.*
6. **Neither rule's stated warm-up is ever too short. For some q of each it is needed in full.** *Firm.*
7. **The column rule is rougher: its worst evenness is above one pulse for every held-out q, and below five pulses for every q up to 256.** *Tentative.* **On every one of the 68 q that native_share.md covers, the even rule is more even than native_share.md's and uses more sites, more wires and more ticks.** *Firm* for evenness, *tentative* for the costs. Which of the column rule and native_share.md's is more even is not predicted: for q up to 64 the column rule was the more even on 12, the less on 24 and the same on 12.
8. **No pulse takes longer than 2h + 2 ticks in a column-rule divider or 4T + 4 in an even-rule one.** *Firm.*
9. **Every drawn list is built, is clean, and gives every output exactly its share of every q consecutive pulses, never a whole pulse out.** *Firm.* **Fewer than half the lists give exactly one signal on every pulse.** *Firm.*
10. **Every p in every q up to 2^21 = 2,097,152 fits one program by the even rule, and 2097151 in 2097153 does not; every q up to 2^23 = 8,388,608 fits by the column rule, and 8388609 does not.** The links bind first, not the sites or the ticks. *Firm* for the column rule, where every net up to 2^25 is built and counted. For the even rule the most links for a given T is (T + 2)(4T + 6) - 3T + 1, by an argument given with the results, checked by building every design up to q = 8,192.
11. **The runtime agrees with the tool** on every pulse, scalar and NEON, and every window counted from its own trace is exact. *Firm.*
12. **Python agrees** on every pulse it runs. *Firm.*

Not predicted, and reported: how the column rule's evenness compares with native_share.md's on each q; how many warm-up pulses are needed; the ticks a pulse takes on average.

## What would change the conclusion

* If prediction 1 fails, the counter's exits do not reach every p and the column rule is a rule for some fractions only; which are listed.
* If prediction 2 or 4 fails for any fraction, that rule is wrong as written. It is not mended to fit; what failed is shown.
* If prediction 3 fails, the sizes were fitted to small cases and are not the counter's.
* If prediction 5 fails, the even rule divides exactly but not evenly, and the reason for building it is gone.
* If prediction 9 fails, accumulators fed from one site disturb each other, and a distributor needs something else.
* Whatever happens, the distributor here is several dividers side by side. A net that sends every pulse to exactly one of several outputs in any shares is not claimed.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `48794308e89d3bbb585f23ad3d28b9523f90d86686716647ba73549a9f3063d9` (its first 15,368 bytes).*

All twelve predictions held. **Both rules wrote a working divider for every one of the 32,134 held-out fractions, the first time each was run.** That is every denominator from 65 to 256, and 512 and 1000. Seventeenths, nineteenths and twenty-fifths are in the explored range and work too: 2,016 of 2,016 fractions for q from 2 to 64 by each rule, which earns no credit.

| | Prediction | Result |
|---|---|---|
| 1 | The column rule names a set of exits for every held-out fraction | **Held.** 32,134 of 32,134. |
| 2 | Every column-rule divider is clean and works with its stated warm-up | **Held.** Clean 32,134, worked 32,134. Leaving out q = 129, seen early: 32,006 of 32,006. |
| 3 | Each exit of the counter sends the same number of every q pulses from every recurring state, the rule's number; the rule's warm-up is the longest way to a recurring state | **Held.** 194 of 194 q for each of the three. |
| 4 | Every even-rule divider is clean and works with its stated warm-up | **Held.** Clean 32,134, worked 32,134. Leaving out q = 250, seen early: 31,885 of 31,885. |
| 5 | The even rule's evenness is exactly (q - gcd(p, q)) / q | **Held.** 32,134 of 32,134. The largest is 999/1000. |
| 6 | Neither stated warm-up is ever too short; for some q of each it is needed in full | **Held.** Too short: 0 and 0. Needed in full: 29,379 of the column rule's fractions and 14,960 of the even rule's. |
| 7 | The column rule's worst evenness is above one pulse for every held-out q and below five up to 256; the even rule beats native_share.md's on all 68 q it covers, at more sites, wires and ticks | **Held.** Above one pulse: 194 of 194. Largest up to 256: 783/167 = 4.69 pulses (123 in 167). Even rule against native_share.md: more even on 68 of 68; more sites on 68, more wires on 68, longer pulses on 68. |
| 8 | No pulse takes longer than 2h + 2 ticks (column) or 4T + 4 (even) | **Held.** 0 of 194 q over, for each rule. The longest were 11 and 35 ticks. |
| 9 | Every drawn list is built, clean and exact in every window, never a whole pulse out; fewer than half give one signal on every pulse | **Held.** 600 of 600 built, clean and exact; worst evenness 255/256. Lists with one signal on every pulse: 0 of 600. |
| 10 | Every p in q up to 2^21 fits one program by the even rule and 2097151 in 2097153 does not; every q up to 2^23 fits by the column rule and 8388609 does not | **Held**, as far as it was measured: see "Cost". |
| 11 | The runtime agrees with the tool, scalar and NEON, and every window counted from its own trace is exact | **Held.** (With q from 2 to 64 as well: 34,150 of 34,150 dividers of each rule on each backend.) Column rule, held-out: 13,884,223 of 13,884,223 pulses on each backend, 32,134 of 32,134 fractions exact over 6,797,726 windows. Even rule: 13,758,648 of 13,758,648 pulses on each, 32,134 of 32,134 fractions over 6,797,726 windows. Lists: 104,526 of 104,526 pulses on each, 300 of 300 lists exact over 146,150 windows. |
| 12 | Python agrees | **Held.** 1,164 of 1,164 pulses on the held-out dividers (1,542 of 1,542 with q from 2 to 64), and 300 of 300 on the lists. |

The counts in rows 1 to 8 are sums over the lines of `out-anyshare-test-column.txt`, `out-anyshare-test-even.txt`, `out-anyshare-exits.txt` and `out-anyshare-compare.txt`; rows 11 and 12 over `out-anyshare-witness.txt`, `out-anyshare-lists.txt` and `out-anyshare-recount.txt`.

## What was found

**The counter of native_modulus.md was already a divider for every p.** Nobody had looked at its exits. Each one sends a fixed number of every q pulses, the same from every state that recurs, and the numbers are 1, 1, 2, 4, ... at the top and a run below in which each is at most twice the one above. Taking the largest that fits reaches every p. So the open item closes with no new net at all: the 126 denominators that native_share.md had no design for each have one, a single column, with one wire and one more for each 0 digit of the odd part of q.

**A second rule gives the share evenly.** The column rule is exact over q pulses and up to 4.69 pulses out inside them. The even rule is never a whole pulse out, for any p and q, because it is the same arithmetic as drawing a sloped line: add p, take q away on passing the mark. It costs a second and third grid and about four times the ticks.

## What can be ordered

| Asked for | Column rule | Even rule |
|---|---|---|
| 5 in 17 | column of 9, port 4, wires 5 > 0, 0 > 1, 0 > 2, 0 > 3; exits N and E6; warm-up 1; 26/17 = 1.53 pulses out at worst | sites 0, 1 to 6, 7 to 9 as in the rule's example; either exit of site 6; warm-up 8; 16/17 out at worst |
| 3 in 8 | bare column of 3, port 0; exits N and E1; 9/8 out at worst | I and a column of 4, wires 0 > 1 and 0 > 2; either exit of site 4; 7/8 |
| any p in 167 | column of 9, 4 wires, warm-up 45; up to 783/167 = 4.69 out | 13 sites, at most 10 wires, warm-up at most 257; at most 166/167 |
| any p in 1000 | column of 12, 2 wires, warm-up 1; up to 4158/1000 = 4.16 | 15 sites, at most 12 wires, warm-up at most 129; at most 999/1000 |

## Evenness

The worst over all p, in pulses:

| Rule | q up to 64 (exploration) | q from 65 to 128 | q from 129 to 256 | q = 512 | q = 1000 |
|---|---|---|---|---|---|
| Column | 145/43 = 3.37 | 348/83 = 4.19 | 783/167 = 4.69 | 1593/512 = 3.11 | 4158/1000 = 4.16 |
| Even | 63/64 | 127/128 | 255/256 | 511/512 | 999/1000 |

**Against native_share.md, on the 68 held-out q it covers** (`out-anyshare-compare.txt`):

| | More even than native_share.md | The same | Less even | Sites | Wires | Longest pulse |
|---|---:|---:|---:|---|---|---|
| Column rule | 17 | 7 | 44 | the same on 55, more on 13, fewer on 0 | the same on 53, more on 15, fewer on 0 | the same on 50, longer on 18, shorter on 0 |
| Even rule | 68 | 0 | 0 | more on 68 | more on 68 | longer on 68 |

By family, the column rule is more even than native_share.md's rule on 5 of 13 one-wire q, 1 of 12 minus-3, 7 of 25 minus-a-power and 4 of 15 products, and the same on the 3 bare q, where it is the same net and the same exits. So where both have a design, **native_share.md's two-wire families are a little more even than the column rule and never cost more; the even rule is the most even by far and costs the most.** A few:

| q | native_share.md | Column rule | Even rule |
|---:|---|---|---|
| 96 | 277/96; 8 sites, 1 wire, 7 ticks | 256/96; 8, 1, 7 | 95/96; 12 sites, 9 wires, 26 ticks |
| 127 | 282/127; 8, 1, 9 | 367/127; 8, 1, 9 | 126/127; 12, 9, 26 |
| 236 | 873/236; 9, 2, 8 | 837/236; 9, 2, 8 | 235/236; 13, 10, 29 |
| 256 | 711/256; 8, 0, 8 | 711/256; 8, 0, 8 | 255/256; 10, 8, 11 |
| 1000 | 4140/1000; 12, 2, 10 | 4158/1000; 12, 2, 10 | 999/1000; 15, 12, 35 |

(Evenness is the worst over p; sites, wires and ticks are the most over p; ticks are the longest pulse from any state.)

## The counter's exits

For all 194 held-out q and the 63 explored: every exit sends the same number of every q pulses from every state that recurs; the number is the rule's; some set of exits gives every p. Sets of sites being active give between 49.2% and 50.0% of the p for each held-out q: a site is active an even number of times in a turn, so sites cannot do what exits do. The carry of native_modulus.md, one pulse north in N, is the smallest exit here.

## The distributor

**The smallest net for 3, 3 and 2 of 8** (exploration, made again by the tool as finally written; `out-anyshare-split.txt`):

* **Three sites and one wire.** A column of 3, port 0, a wire from site 1 to site 2 with delay 2: E2 sends 3 of every 8, N sends 3, E1 sends 2. E0 sends 4 more: the wire adds pulses, and not every pulse gives exactly one signal. No grid of 2 sites does it: all 4 bare nets and all 24 one-wire nets were tried (16 of the 24 clean), and with two wires no net of 2 sites has a port left to enter by. A single site has two exits and cannot name three sets.
* **Six sites and no wire.** A bare 2 by 3 grid, port 0: the north and east exits of site 5 together send 3, the north exit of site 4 with the east exit of site 3 send 3, the east exit of site 1 sends 2. A bare 3 by 2 does it too. This one sends **every pulse to exactly one output**, because a bare grid has no wire to add pulses and all five of its exits are named. No bare grid of fewer than 6 sites does it (columns of 2 to 5, 2 by 1, 2 by 2, 3 by 1), and no bare column of up to 16 sites.

So what native_share.md found impossible in a column of three is done by the same column with one wire, or by a rectangle of six with none.

**The rule for any list** is one accumulator for each share, fed from one entry site. For 3, 3 and 2 of 8 it is 13 sites and 5 wires: measured from all 8,192 states, clean, every output exact in every window of 8, at most 7/8 of a pulse out. On the held-out lists:

| Outputs | Lists | Built, clean, every window exact | Worst evenness | Most sites | Most wires | Most links | Pulses with no signal | With one | With more |
|---:|---:|---:|---|---:|---:|---:|---:|---:|---:|
| 2 | 200 | 200 | 254/255 | 25 | 20 | 687 | 30,693 | 128,106 | 30,693 |
| 3 | 200 | 200 | 255/256 | 37 | 29 | 962 | 43,638 | 107,325 | 40,425 |
| 4 | 200 | 200 | 250/251 | 49 | 40 | 1,323 | 50,847 | 94,074 | 45,093 |

Every list fitted one program. **It is a set of dividers side by side, not a switch.** Each output has exactly its share of every q pulses and is never a whole pulse from it, but on about a third to a half of the pulses no output or more than one gives a signal. Of the 8,192 states of the 3, 3, 2 net, 3,680 give exactly one signal on the next pulse.

## Cost

Against q, for every p (the most over p; `out-anyshare-test-*.txt`). Links are one for every wire and every tick of one pulse's program. "Mean ticks" is over every state of the net.

| q | Column: sites | wires | links | program ticks | longest pulse | mean ticks | Even: sites | wires | links | program ticks | longest pulse | mean ticks | warm-up at most |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 65 | 13 | 6 | 173 | 30 | 10 | 3.89 | 12 | 9 | 286 | 34 | 31 | 8.89 | 129 |
| 100 | 10 | 3 | 68 | 24 | 8 | 2.72 | 12 | 9 | 283 | 34 | 27 | 10.68 | 33 |
| 127 | 8 | 1 | 19 | 20 | 9 | 2.01 | 12 | 9 | 281 | 34 | 26 | 11.86 | 129 |
| 128 | 7 | 0 | 0 | 18 | 7 | 1.98 | 9 | 7 | 224 | 34 | 10 | 4.98 | 0 |
| 129 | 15 | 7 | 230 | 34 | 11 | 4.02 | 13 | 10 | 357 | 38 | 35 | 9.61 | 257 |
| 200 | 11 | 3 | 74 | 26 | 8 | 2.73 | 13 | 10 | 353 | 38 | 29 | 11.63 | 56 |
| 255 | 9 | 1 | 21 | 22 | 10 | 2.00 | 13 | 10 | 351 | 38 | 29 | 12.99 | 257 |
| 256 | 8 | 0 | 0 | 20 | 8 | 1.99 | 10 | 8 | 288 | 38 | 11 | 5.17 | 0 |
| 512 | 9 | 0 | 0 | 22 | 9 | 2.00 | 11 | 9 | 360 | 42 | 12 | 5.35 | 0 |
| 1000 | 12 | 2 | 53 | 28 | 10 | 2.08 | 15 | 12 | 516 | 46 | 35 | 15.31 | 129 |

With T the number of binary digits needed for q - 1 (`out-anyshare-cost.txt`):

* **Column rule.** At most 2T - 1 sites, T - 1 wires, 4T + 2 program ticks; the worst q of each length is 2^(T-1) + 1. Every net up to q = 2^25 was built and its links counted: the most for T = 23 is 2,045 (q = 4,194,305) and for T = 24 is 2,230 (q = 8,388,609). So **every q up to 8,388,608 fits one program.** 1 in 4194305 ran through the runtime, 300 of 300 pulses agreeing on each backend; 1 in 8388609 was refused, 0 of 300.
* **Even rule.** At most T + 5 sites, T + 2 wires, 4T + 6 program ticks. Every design up to q = 8,192 was built (33,550,336 of them): the most links for each T from 2 to 13 is (T + 2)(4T + 6) - 3T + 1, at p = 2^(T-1) - 1 in q = 2^(T-1) + 1. That it is the most for every T is an argument, not a count: with a hub the digits of p and C together cannot fill all T places (if they did, p would hold every digit of q - 1, so p would be q - 1, which shares no digit with C), so there are at most T - 1 digit wires, each with a link for all but at least one tick, and the three hub wires with delays 1, 2T - 2 and 1; without a hub there are at most T wires with delay at least 2, which is fewer links. The formula gives 2,008 for T = 21 and 2,191 for T = 22. So **every p in every q up to 2,097,152 fits one program.** 1048575 in 1048577 ran, 300 of 300 on each backend, with 2,008 links; 2097151 in 2097153 was refused.
* **The links bind first.** The 640 ticks would allow T up to 158 and the 384 sites more. Many single designs beyond these limits fit, since most need far fewer wires than the worst; the tool stops at 64 sites.

## Departures and additions

* **Three held-out lines were seen before the freeze**, as the frozen text says: the even rule's test and NEON witness for q = 250 and the column rule's test for q = 129. They worked then and in the run. The results table gives the counts with and without them.
* The frozen text says `anyshare cost even 2 12` was run in the exploration. What was run was T from 2 to 9 by an earlier form of the tool and T from 10 to 12 by the mode as it is now.
* After the first full run, two fields of a structure that nothing read were removed from the tool and one check of arguments was moved before the runtime is opened. No line of the rule of the grid, the wires, the two design rules or the distributor rule was changed. Everything was run again with the tool as finally written: every output file is the same, byte for byte, as in the first run.
* The witness runs each divider from one drawn state, not four as native_share.md did: there are 34,150 dividers for each rule and each is a separate net for the even rule.
* `out-anyshare-compare.txt` is not printed by the tool: it is made from `out-share-test.txt` and the two test files by the awk command below.
* Prediction 10 was half seen in exploration, as the frozen text says: the four limit cases had been run on NEON. They were run again on both backends.

## Limits

* **The specification's "at most two wires" is not met and is not claimed.** The column rule uses up to 7 wires for q up to 256; the even rule up to 12 for q up to 1000. What native_share.md did within two wires it still does best there.
* **The even rule's warm-up is long**: up to 2^T / p pulses and a little more when it has a hub, 257 pulses for 1 in 129. It is needed in full for 14,960 of the 32,134 fractions. During the warm-up the divider gives too few signals, never too many. The column rule's is at most 63 pulses for q up to 256.
* **The distributor does not send each pulse to exactly one output**, except the bare 2 by 3 grid for 3, 3, 2 of 8, which was found by trying every net and has no rule. A net that does it for any list of shares was not built, and nothing here shows it cannot be.
* **"Smallest" for 3, 3 and 2 of 8** is within what was tried: single grids of the shapes the runtime builds; every bare grid of at most 16 sites; every one-wire grid of at most 7 sites; delays 1, 2 and w + h. Nets of several grids were not searched.
* Every state of every divider was tried only where the net has at most 15 sites (q up to 1000). For the limit cases with 26 and 45 sites, 300 pulses from one drawn state were run and no window was counted.
* The even-rule link formula is checked by building every design up to q = 8,192 and argued beyond; the two cases at the limit were run.
* Pulses one at a time, each left to come to rest. Trains were not run. The delays of the even rule are safe by argument and by every state tried, and are not the shortest that would do: shorter ones would fit larger q.
* Nothing is proved about the column rule. That its sizes always reach p is an argument; the result is that they did on all 34,150 fractions.

## To rebuild and re-run

From the repo root, with T a scratch directory. About five minutes on 8 cores.

```
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o $T/anyshare experiments/native/anyshare.c build/libsg.a -ldl -lpthread
mkdir -p $T/jobs $T/out; A=$T/anyshare; PY="python3 -B -S experiments/native/anyshare.py"

# one job for each held-out q, and one for q from 2 to 64
for q in $(seq 65 256) 512 1000 "2 64"; do set -- $q; lo=$1; hi=${2:-$1}; n=$lo; cat > $T/jobs/q$n.sh <<EOF
$A test column $lo $hi > $T/out/tc-$n.txt; $A test even $lo $hi > $T/out/te-$n.txt; $A exits $lo $hi > $T/out/ex-$n.txt
$A witness column $lo $hi 1 > $T/out/wcn-$n.txt; ANYSHARE_BACKEND=scalar $A witness column $lo $hi 1 > $T/out/wcs-$n.txt
$A witness even $lo $hi 1 > $T/out/wen-$n.txt; ANYSHARE_BACKEND=scalar $A witness even $lo $hi 1 > $T/out/wes-$n.txt
($A dump column $lo $hi 3; $A dump even $lo $hi 3) | $PY > $T/out/py-$n.txt
EOF
done
for r in 2 3 4; do cat > $T/jobs/lists$r.sh <<EOF
$A lists 65 256 $r 200 > $T/out/lists-$r.txt; $A witness-lists 65 256 $r 100 > $T/out/wln-$r.txt
ANYSHARE_BACKEND=scalar $A witness-lists 65 256 $r 100 > $T/out/wls-$r.txt; $A dump-lists 65 256 $r 100 | $PY > $T/out/pyl-$r.txt
EOF
done
cat > $T/jobs/cost.sh <<EOF
($A cost column 1 25; $A cost even 1 13) > $T/out/cost.txt
(for b in neon scalar; do for c in "even 1048575 1048577" "even 2097151 2097153" "column 1 4194305" "column 1 8388609"; do ANYSHARE_BACKEND=\$b $A witness-one \$c 300; done; done) > $T/out/limit.txt
EOF
ls $T/jobs/*.sh | xargs -P 8 -n 1 sh

# the output files
Q="$(seq 65 256) 512 1000"
for q in $Q; do cat $T/out/tc-$q.txt; done > experiments/native/out-anyshare-test-column.txt
for q in $Q; do cat $T/out/te-$q.txt; done > experiments/native/out-anyshare-test-even.txt
for q in $Q; do cat $T/out/ex-$q.txt; done > experiments/native/out-anyshare-exits.txt
cat $T/out/tc-2.txt $T/out/te-2.txt $T/out/ex-2.txt > experiments/native/out-anyshare-small.txt
for q in 2 $Q; do cat $T/out/wcn-$q.txt $T/out/wcs-$q.txt $T/out/wen-$q.txt $T/out/wes-$q.txt; done > experiments/native/out-anyshare-witness.txt
(for q in 2 $Q; do echo "q $q $(cat $T/out/py-$q.txt)"; done; for r in 2 3 4; do echo "lists $r $(cat $T/out/pyl-$r.txt)"; done) > experiments/native/out-anyshare-recount.txt
for r in 2 3 4; do cat $T/out/lists-$r.txt $T/out/wln-$r.txt $T/out/wls-$r.txt; done > experiments/native/out-anyshare-lists.txt
cat $T/out/cost.txt $T/out/limit.txt > experiments/native/out-anyshare-cost.txt

# the search for 3, 3, 2 of 8 (exploration) and the examples: out-anyshare-split.txt
(for s in "1 2" "1 3" "1 4" "1 5" "1 6" "1 7" "1 8" "1 9" "1 10" "1 11" "1 12" "1 13" "1 14" "1 15" "1 16" "2 1" "2 2" "2 3" "2 4" "2 5" "2 6" "2 7" "2 8" "3 1" "3 2" "3 3" "3 4" "3 5" "6 1" "6 2"; do $A split $s 0 8 3 3 2; done
 for s in "1 2" "1 3" "1 4" "1 5" "1 6" "1 7" "2 1" "2 2" "2 3" "3 1" "3 2" "6 1"; do $A split $s 1 8 3 3 2; done
 for k in 2 3; do $A split 1 2 $k 8 3 3 2; $A split 2 1 $k 8 3 3 2; done
 $A distribute 8 3 3 2; $A design column 5 17; $A design even 5 17; $A design column 3 8; $A design even 3 8) > experiments/native/out-anyshare-split.txt

# against native_share.md: out-anyshare-compare.txt
cd experiments/native && awk '
FILENAME ~ /share-test/ && $4 == "family" { for (i = 1; i <= NF; i++) { if ($i == "shape") s[$3] = substr($(i+1), 3); if ($i == "wires") w[$3] = $(i+1); if ($i == "longest-pulse-ticks") t[$3] = $(i+1); if ($i == "worst-discrepancy") d[$3] = $(i+1) } f[$3] = $5 }
FILENAME ~ /anyshare/ && ($4 in s) { for (i = 1; i <= NF; i++) { if ($i == "most-sites") a = $(i+1); if ($i == "most-wires") b = $(i+1); if ($i == "longest-pulse-ticks") c = $(i+1); if ($i == "worst-discrepancy") e = $(i+1) } print "compare q", $4, "share", f[$4], "evenness", d[$4], "sites", s[$4], "wires", w[$4], "ticks", t[$4], "|", $2, "evenness", e, "sites", a, "wires", b, "ticks", c }
' out-share-test.txt out-anyshare-test-column.txt out-anyshare-test-even.txt > out-anyshare-compare.txt
```

The recount line for q from 2 to 64 is labelled `q small` in the saved file; the commands above label it `q 2`. Nothing else differs.
