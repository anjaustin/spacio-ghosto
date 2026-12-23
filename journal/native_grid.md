# What a bare grid does: the instruction set of the rule

**Design, predictions and decision rules, written 23 December 2026 before the tool was written or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[One adder, three ways](three_adders.md) found that a column of switches adds 17 times faster than the same sum built from gates. [The logic basis](logic_basis.md) had asked what a small cell computes as a gate, returning to where it started. Nobody has asked what a grid does as itself: a thing with memory that a pulse changes and leaves.

The rule: a site holds one bit. A pulse at a site holding 0 goes north, at a site holding 1 goes east, and the bit flips. Off the north or east edge it leaves. All sites move together, one step a tick.

This rule is close to one that is in the literature as the rotor-router, where the known result (Diaconis and Fulton; Holroyd, Levine, Mészáros, Peres, Propp and Wilson, *Chip-firing and rotor-routing on directed graphs*) is that adding particles one after another gives the same end whatever the order. This machine differs in two ways that the theorem does not cover: every pulse moves at once, and a site holds at most one pulse, so two pulses that arrive at one site on one tick become one. What that does is measured here.

## What is measured

**Shapes.** Every grid the runtime builds of at most 18 sites: 1, 2, 3 or 6 wide. 36 shapes. A pulse can be put in at a port: any site of the west column or the south row.

The tool has its own few lines that apply the rule. They are checked against the runtime, below.

**1. The instruction set.** For every shape, every one of its states and every port: the state after one pulse, where the pulse leaves, and how many ticks it takes. From that: whether a pulse is undone by knowing only the state after (the map on states is one-to-one); the lengths of the cycles that repeated pulses into one port go round.

**2. Order, one pulse after another.** For every shape, state and pair of ports: whether a pulse in one and then the other gives the same state, and the same exits, as the other order.

**3. What can be reached.** For every shape: the sets of states that pulses can move between, and how many there are.

**4. Division.** For every shape: 2^(w + h - 1) pulses into the south-west corner, from every state where that is at most 2^28 pulses in all and from 4,096 drawn states otherwise. Whether the grid is back where it started, and how many pulses left by each exit.

**5. Finding.** In a column, where a pulse entering at site i leaves; in a row likewise.

**6. Two pulses inside at once.** For every shape of at most 12 sites, every state, every ordered pair of ports and every delay from 0 to w + h ticks between them: whether the second is put on a site a pulse is arriving at; whether the two arrive at one site on one tick; the final state and the exits, against one pulse after the other.

**Witnesses.** Every case of part 6 for shapes of at most 8 sites, and 20,000 drawn cases for each larger shape, through the runtime on scalar and on NEON: refused or not, the final state, the exits. A sample through the Python research simulator, which shares no code with either.

## Predictions

1. **Every pulse can be undone.** For every shape and port the map on states is one-to-one. *Firm:* the first site is known, its bit before is the opposite of its bit after, and that gives the next site.
2. **One after another, order does not matter.** For every shape, state and pair of ports, both orders give the same state and the same exits. *Firm*, from the theorem.
3. **Columns and rows reach every state from every state.** *Firm.* For grids at least two wide and two tall no prediction is made; it is measured.
4. **Every cycle length is a power of two**, for every shape and port. For the south-west corner the longest is 2^k, where k is the largest over the sites of (x + y + 1 less the number of times 2 divides the number of paths to that site, C(x + y, x)). *The first firm, the second tentative.*
5. **A grid divides exactly.** After 2^(w + h - 1) pulses into the south-west corner, from every state, the grid is back where it started; and the pulses that left by each exit are half of those that reached its site, where a site is reached by half of what reached its west neighbour and half of what reached its south neighbour, starting from all of them at the corner. The counts do not depend on the starting state. *Firm.*
6. **A column finds.** A pulse entering a column at site i leaves east at the lowest site at or above i that holds 1, or off the top if there is none, and flips every site from i to there. In a row it leaves north at the first site at or east of i that holds 0. *Firm.*
7. **Two pulses that never arrive at one site on one tick end as they would one after the other**: same state, same exits, in every case where the second is not refused. *Firm.*
8. **Two pulses that do arrive together become one, and it always shows**: the final state always differs from one-after-the-other, and one exit is always missing. *Firm.*
9. **In a column or a row two pulses never arrive together.** The only thing that can happen is that the second is refused. *Firm.*
10. **The runtime agrees with the tool** on every case run, scalar and NEON: it refuses exactly the cases the tool says are refused, and otherwise gives the same state and exits. *Firm.*
11. **Python agrees** on every case it runs. *Firm.*

## What would change the conclusion

* If prediction 2 fails, this machine is not the rotor-router one after another either, and nothing in that literature can be borrowed.
* If prediction 7 fails, timing matters even when pulses stay apart, and every composition so far that let gates overlap in time worked by luck.
* If prediction 8 fails in the other direction (a merge that leaves the same end), there are meetings that cost nothing, and which ones is reported.
* If prediction 5 fails, the grid is not an exact divider and the arithmetic of what it distributes has to be measured without the formula.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `58bef5b9e93298538d10e7207d333c3aaa1287a4c4692184840a85748ab1658a`.*

All eleven predictions held.

| | Prediction | Result |
|---|---|---|
| 1 | Every pulse can be undone | **Held.** One-to-one for all 279 ports of the 36 shapes, over 16,771,794 states and ports. |
| 2 | One after another, order does not matter | **Held.** 102,068,488 cases: the state differs in 0, the exits in 0. |
| 3 | Columns and rows reach every state | **Held.** And so does every other shape: all 36 are one set. |
| 4 | Every cycle is a power of two; the corner's longest is as the formula says | **Held.** No cycle of any other length at any port. The corner's longest is the formula's in 36 of 36 shapes. |
| 5 | A grid divides exactly | **Held.** 964,570 starting states over the 36 shapes, 2,817,183,268 pulses: every one back where it started, every exit count as the formula says. |
| 6 | A column finds, and a row | **Held.** 8,913,314 of 8,913,314 cases over 21 shapes. |
| 7 | Two pulses that never arrive together end as one after the other | **Held.** 18,306,620 of 18,306,620. |
| 8 | Two that arrive together become one, and it always shows | **Held.** 43,388 cases: the same final state in 0, one exit in all of them. |
| 9 | In a column or row two pulses never arrive together | **Held.** 0 in 13,338,644 cases over 15 shapes; 74,028 refused. |
| 10 | The runtime agrees with the tool | **Held.** 988,720 of 988,720 cases, half on NEON and half on scalar. |
| 11 | Python agrees | **Held.** 8,962 of 8,962 cases it ran; the 143 it would not run are the 143 the tool calls refused. |

## The instruction set

A pulse into a port of a grid in a given state does three things: it leaves by one exit, after between 1 and w + h - 1 ticks, and it changes the state.

* **It is always reversible.** The state after, and the port, give the state before.
* **Pulses into one port count.** Repeated pulses go round cycles that are all the same length for a port, a power of two.
* **The exit reads the state.** In a column a pulse leaves at the first 1 at or above where it came in, flipping everything on the way: it finds, and it carries.

| Shape | Ports | Longest cycle at each port | Pulses into the corner to come back | They leave, by each exit, north exits west to east then east exits south to north |
|---|---:|---|---:|---|
| 1 by 4 | 4 | 2^4, 2^3, 2^2, 2^1 | 16 | 1 8 4 2 1 |
| 2 by 2 | 3 | 2^2, 2^2, 2^2 | 8 | 2 2 2 2 |
| 2 by 3 | 4 | 2^4, 2^3, 2^2, 2^2 | 16 | 2 3 4 4 3 |
| 3 by 3 | 5 | 2^4, 2^4, 2^3, 2^4, 2^3 | 32 | 4 6 6 4 6 6 |
| 3 by 4 | 6 | 2^5, 2^4, 2^4, 2^4, 2^4, 2^3 | 64 | 4 8 10 8 12 12 10 |
| 6 by 2 | 7 | 2^6, 2^6, 2^4, 2^4, 2^2, 2^2, 2^6 | 128 | 32 32 24 16 10 6 2 6 |
| 6 by 3 | 8 | 2^8, 2^7, 2^5, 2^4, 2^4, 2^3, 2^6, 2^6 | 256 | 32 48 48 40 30 21 4 12 21 |
| 2 by 9 | 10 | 2^10, 2^9, 2^8, 2^8, 2^6, 2^6, 2^4, 2^4, 2^2, 2^2 | 1024 | 2 9 256 256 192 128 80 48 28 16 9 |
| 1 by 18 | 18 | 2^18, 2^17, 2^16, 2^15, 2^14, 2^13, 2^12, 2^11, 2^10, 2^9, 2^8, 2^7, 2^6, 2^5, 2^4, 2^3, 2^2, 2^1 | 262144 | 1 131072 65536 32768 16384 8192 4096 2048 1024 512 256 128 64 32 16 8 4 2 1 |

## A grid divides

Put 2^(w + h - 1) pulses into the south-west corner and the grid is back where it started, whatever state it started in. Each site sends half of what reaches it north and half east, exactly. So the exits get fixed shares that do not depend on the state: a 3 by 3 grid sends 32 pulses out as 4, 6, 6 by the north edge and 4, 6, 6 by the east; a column sends half by its lowest exit, a quarter by the next, and so on. The shares are the numbers of paths, halved at every step.

## Order, and timing

* **One after another, order never matters**: 102 million cases, none differing.
* **Inside together, it still does not matter, as long as the two never arrive at one site on one tick.** 18.3 million such cases, every one ending as one-after-the-other does.
* **When two arrive together they become one pulse, and the end is always different**: one exit instead of two, and a different final state, in all 43,388 cases. It cannot happen in a column or a row.
* **A pulse put on a site that one is arriving at is refused** by the runtime: 130,812 of 18.5 million cases.

| Shape | Cases | Refused | Apart | As one after another | Arrive together | Share | Of them, same final state | One exit |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 2 by 2 | 672 | 16 | 644 | 644 | 12 | 1.79% | 0 | 12 |
| 2 by 3 | 5,888 | 112 | 5,692 | 5,692 | 84 | 1.43% | 0 | 84 |
| 2 by 4 | 43,520 | 672 | 42,372 | 42,372 | 476 | 1.09% | 0 | 476 |
| 2 by 5 | 288,768 | 3,648 | 282,628 | 282,628 | 2,492 | 0.86% | 0 | 2,492 |
| 2 by 6 | 1,777,664 | 18,560 | 1,746,660 | 1,746,660 | 12,444 | 0.70% | 0 | 12,444 |
| 3 by 2 | 5,888 | 112 | 5,692 | 5,692 | 84 | 1.43% | 0 | 84 |
| 3 by 3 | 87,040 | 1,280 | 84,520 | 84,520 | 1,240 | 1.42% | 0 | 1,240 |
| 3 by 4 | 1,155,072 | 13,824 | 1,127,136 | 1,127,136 | 14,112 | 1.22% | 0 | 14,112 |
| 6 by 2 | 1,777,664 | 18,560 | 1,746,660 | 1,746,660 | 12,444 | 0.70% | 0 | 12,444 |

## Which numbers a grid holds

*Added after the frozen run, and not predicted.* Since every state is reached and order does not matter, a state is a sum of pulses, and the states of a grid are a number system. Which one was measured for the 24 shapes of at most 12 sites by taking each state as a sum and counting how many times it must be added to itself to return to zero.

| Shape | States | It counts as |
|---|---:|---|
| 1 by 4 | 16 | 16 |
| 1 by 12 | 4,096 | 4096 |
| 2 by 2 | 16 | 4 × 4 |
| 2 by 3 | 64 | 16 × 4 |
| 2 by 4 | 256 | 16 × 16 |
| 2 by 5 | 1,024 | 64 × 16 |
| 2 by 6 | 4,096 | 64 × 64 |
| 3 by 1 | 8 | 8 |
| 3 by 2 | 64 | 16 × 4 |
| 3 by 3 | 512 | 16 × 16 × 2 |
| 3 by 4 | 4,096 | 32 × 16 × 8 |
| 6 by 1 | 64 | 64 |
| 6 by 2 | 4,096 | 64 × 64 |

Each number is the size of one counter; "16 × 4" is a counter to 16 beside an independent counter to 4. A column or a row of n sites is one counter to 2^n. A grid two wide is two counters. A 3 by 3 is two counters to 16 and one to 2; a 3 by 4, counters to 32, 16 and 8.

## What this shows

* **A bare grid is a reversible counter with several digits.** Every pulse adds a fixed amount; every amount can be undone; every state is some sum; order does not matter. Which counters depends on the shape: a line is one long one, a rectangle several shorter ones.
* **It divides exactly, by a rule that does not depend on what it holds.**
* **A pulse's exit reads the state** on the way through, and in a line it finds the first set or clear site.
* **Timing is free until two pulses meet.** Pulses that stay apart can overlap in time with no effect on the outcome, which is why gates on neighbouring levels could overlap in [the adder](adder.md). Two pulses that meet are one pulse, always visibly. Lines never merge; rectangles do in about 1% of the timings tried.
* **This is the rotor-router with one difference that matters**: a site holds one pulse, so meeting loses one. Where pulses do not meet, the published theorem describes this machine.

## Limits

* Shapes of at most 18 sites, and at most 12 for two pulses at once and for which numbers a grid holds. Larger grids were not run; the division formula and the rule for meeting are not proved here, only found to hold in every case.
* Two pulses at most inside together. Three or more were not tried.
* Bare grids only: no links. What links add to this is the next question, not this one.
* The tool's rule was checked against the runtime on 988,720 cases and Python on 8,962; the rest rests on the tool's own few lines.
