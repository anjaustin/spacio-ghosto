# An exact divider and distributor, designed to order

**Design, the design rule, predictions and the held-out test, written 23 December 2026 after an exploration that is declared below and before anything in the held-out test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[What a bare grid does](native_grid.md) found that 2^(w + h - 1) pulses into the south-west corner of a bare grid bring it back to where it started and leave by each exit in fixed shares, whatever it held. [A grid that feeds itself](native_loop.md) found that one wire makes a grid count to numbers that are not powers of two, and that the end still depends only on how many pulses went in.

Nobody has asked for a share and been given the grid. This does that. A **p in q divider** is a grid, bare or with at most two wires, a named entry port and a named set of exits, such that of every q consecutive pulses into the port exactly p leave by the named exits: from every state the grid can be in after a stated number of warm-up pulses, with every pulse coming to rest, nothing refused, and no two pulses arriving at one site on one tick.

Two things about the runtime shape the designs. A wire is one link for every tick, and each link reserves its destination on its tick. So the entry port cannot be a wire's destination, and two wires cannot share a destination. Both are kept to here.

## Exploration, declared

The tool was written and run before this section, on small cases only. It earns no credit as a result. What was run:

* `share explore`: every grid of 21 shapes (columns of 1 to 9 sites; 2 by 1 to 2 by 6; 3 by 1 to 3 by 4; 6 by 1 and 6 by 2) with no wire, one wire and two wires, every entry port: 95,988 nets, of which 14,804 were dropped because some state had a pulse refused, two arriving together, or no rest. Wire delay w + h. For 42,449 of the rest, every set of exits was tried for every q up to 64.
* `share test 2 64`: the design rule below, as it was being worked out, on every p in q for q from 2 to 64. One of its five families was wrong when first tried (the count of what each site sends was out by a factor of two) and was mended; its warm-up was then set from what was seen.
* `share lists` for q = 3, 4, 7, 8, 15, 16 and 32, and a few single designs. The first distributor rule missed lists that needed the two unit exits used as one exit of two; it was mended.
* `share witness 2 24 3`, and `share dump 2 64 5` through Python, to see that the witnesses ran.

What exploration saw, for q up to 64:

* A bare column gives every p in q exactly when q is a power of two. No bare grid of those shapes gave any other fraction in lowest terms.
* A column with one wire gives every p in q for q = 3, 6, 7, 12, 14, 15, 24, 28, 30, 31, 48, 56, 60, 62, 63: a power of two times one less than a power of two.
* A column with two wires adds 5, 9, 10, 11, 13, 18, 20, 21, 22, 23, 26, 27, 29, 36, 40, 42, 44, 45, 46, 47, 49, 52, 54, 55, 58, 59, 61.
* No column of at most 9 sites with at most two wires gave any p in 17, 19, 37, 41, 43 or 53. It gave only fractions that reduce for 25, 33, 34, 35, 38, 39, 50, 51 and 57.
* Rectangles do things columns do not. A 2 by 3 grid with one wire gives every fifth; a column needs two wires for that. A 2 by 6 and a 6 by 2 with two wires give every p in 17. No rule was found for rectangles, and none is given here.

## The design rule

Every design is a column, w = 1, of h sites numbered 0 at the bottom. E*s* is the east exit of site *s*; N is the north exit of the top site. Every wire has delay 1. Write q = 2^d × q0 with q0 odd, and 0 < p < q. Take the first case that fits q0.

**The core.**

| q0 | Port | Wires | Top | Warm-up | What each site sends east of every q0 pulses |
|---|---|---|---|---|---|
| 1 (**bare**) | 0 | none | none | 0 | no core: only the halving sites |
| 2^n - 1, n ≥ 2 (**one wire**) | 1 | n → 0 | n | 1 | site 0: 1. Site s, 1 to n - 1: 2^(n-s) |
| 2^n - 3, n ≥ 3 (**two wires, minus 3**) | 2 | n → 0, n → 1 | n + 1 | 1 | site 0: 2. Site 1: 3. Site s, 2 to n - 1: 2^(n+1-s). Site n + 1: 1 |
| 2^n - 2^b - 1, 2 ≤ b ≤ n - 2 (**two wires, minus a power**) | 1 | n → 0, n → b | n | 2^(b-1) + 1 | with m = 2^(n-b) - 1. Site 0: 1. Site s, 1 to b - 1: m × 2^(b-s). Site s, b to n - 1: 2^(n-s) |
| (2^a - 1)(2^c - 1), 2 ≤ a ≤ c, smallest a (**two wires, product**) | 1 | a → 0, a + c + 1 → a + 1 | a + c if d > 0, else a + c + 1 | 2^a | with m = 2^c - 1. Site 0: m. Site s, 1 to a - 1: m × 2^(a-s). Site a + 1 + j, j from 0 to c - 1: 2^(c-1-j) |
| anything else | | | | | **no design** |

**The halving sites.** Above the top sit d more sites, so h = top + d + 1, or h = d for the bare column where site i sends 2^(d-1-i) of every 2^d east. Site top + d - i sends 2^i of every q east, for i from 0 to d - 1.

**The exits.** Write p = 2^d × A + R with R below 2^d. For each binary digit i of R that is 1, name E(top + d - i); in the bare column, for each digit i of p, name E(d - 1 - i). Then name exits in the core that send A of every q0:

* *One wire.* E0 if A is odd; for each digit i ≥ 1 of A, E(n - i).
* *Minus 3.* By A mod 4: 1 names E(n + 1), 2 names E0, 3 names E1. For each digit i ≥ 2 of A, E(n + 1 - i).
* *Minus a power.* Let B = the smaller of A div 2m and 2^(b-1) - 1, and r = A - 2m × B. E0 if r is odd; for each digit i ≥ 1 of r, E(n - i); for each digit i of B, E(b - 1 - i).
* *Product.* Let B = A div m and r = A mod m. E0 if B is odd; for each digit i ≥ 1 of B, E(a - i); for each digit i of r, E(a + c - i).

Nothing is searched. An example: 3 in 10 is q0 = 5 = 2^3 - 3, d = 1: a column of 6, port 2, wires 3 → 0 and 3 → 1, exits E4 and E5, warm-up 1.

**The distributor rule**, for q = 2^k (the bare column of k sites) and q = 2^k - 1 (the one-wire column of k + 1), and shares s1, s2, ... of every q. The column has one exit that sends 2^i of every q for each i from 1 to k - 1, and unit exits that send 1: E(k-1) then N in the bare column; E0, then Ek, then N in the wired one. Each output takes one unit exit if its share is odd, and the exits for the binary digits of the rest of its share. If two outputs then want one exit, or the unit exits run out, try again with one output, the first that makes it work in the order given, taking two more unit exits in place of 2 of its share. If nothing works, no design.

## What is measured

The tool has its own few lines for the rule and the wires. From them it builds, for a design, what one pulse does to every state of the column: the state after, the exits, the ticks, and whether anything was refused or arrived together.

**The held-out test.** Fractions not looked at in exploration: every p from 1 to q - 1 for **every q from 65 to 256, and q = 512 and q = 1000**. For each q the rule gives a design or says it has none. For each design and p:

* *clean*: from every state of the column, the pulse rests, nothing is refused, no two arrive together;
* *works*: after the stated warm-up, from every state left, every q consecutive pulses send exactly p out by the named exits. The fewest warm-up pulses that would do is measured too;
* *evenness*: over every such state and every prefix of the stream, the largest difference between the number that have left by the named exits and p/q of the pulses so far. It is printed as a count over q.

**The distributor.** Every list of 3 shares and of 4 shares, largest first, that sum to q, for q = 64 and 128, of 3 shares for q = 256, and of 3 and of 4 for q = 31, 63 and 127: whether the rule makes it; whether every output then gets exactly its share of every q consecutive pulses; and for the lists the rule does not make, whether any choice at all of separate exit sets in that column would, by trying them all.

**Witnesses.** Every design for q from 2 to 256, 512 and 1000 through the runtime, scalar and NEON, from 4 drawn states each: the warm-up and then 2q pulses, each pulse a program, the state carried from one to the next. The state and exits after every pulse against the tool's; and every window of q pulses counted from the runtime's own exits, for every p. 20 drawn pulses for each design through the Python simulator, which shares no code with either.

## Predictions

1. **A bare column gives every p in q for q = 128, 256 and 512**, with no warm-up: 127 + 255 + 511 = 893 fractions, all first time. *Firm.*
2. **One wire gives every p in q for every held-out q that is a power of two times one less than a power of two**, with one warm-up pulse. *Firm.*
3. **Two wires give every p in q for every held-out q whose odd part is 2^n - 3, 2^n - 2^b - 1 or (2^a - 1)(2^c - 1)**, with the warm-up in the table. *Tentative:* the counts in the table were worked out by hand and one was wrong once already.
4. **Every design is clean.** *Firm.*
5. **The stated warm-up is never too short, and for some design it is needed**: fewer would fail. *Firm* for the first, *tentative* for the second.
6. **Evenness is bounded for every divider**, because the stream of exits repeats every q pulses. *Firm.* **For the bare column of k sites the worst over p is exactly k/3 + 1/9 - (-1)^k / (9 × 2^k) pulses**: 313/128 for q = 128, 711/256 for q = 256, 1593/512 for q = 512. *Tentative*, fitted to k = 4, 5, 6. **No held-out divider with q at most 256 is ever 5 pulses or more from its share.** *Tentative.*
7. **Every list the distributor rule makes works.** *Firm.*
8. **Every list the rule does not make cannot be made in that column by any choice of exits.** *Firm.*
9. **The runtime agrees with the tool** on every pulse, scalar and NEON, and every window counted from its own exits is exact. *Firm.*
10. **Python agrees** on every pulse it runs. *Firm.*

Not predicted, and reported: how many of the held-out q the rule has a design for; how the worst evenness grows with q in the wired families; how many lists the distributor makes.

## What would change the conclusion

* If prediction 1 fails, the division found in [the bare grid](native_grid.md) does not carry to columns of 7, 8 and 9 as a design, and the binary rule for exits is wrong.
* If prediction 2 or 3 fails for a family, that family's rule is withdrawn and what failed is shown. A rule that works on what it was fitted to and not beyond is not a rule.
* If prediction 4 fails, a design that counts correctly still breaks the specification, and the delay of 1 has to be chosen per design.
* If prediction 8 fails, the distributor rule is incomplete and the lists it missed are listed.
* If the worst evenness grows without limit in q, a divider is exact over q pulses but rough inside them, and a use that needs smooth shares needs a different exit rule.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `b7e174f27fb61a672c899d0838a20ba552a3972cf22269870086bd24ae78efdd`.*

Six predictions held. **Four were not run on the held-out cases**: the distributor lists and both witnesses. The session's permission check refused the command that runs them, and it was not worked around. They are open, not held. The commands are at the end.

The rule had a design for 68 of the 194 held-out q and none for 126. **All 12,674 fractions of the 68 worked first time.**

| | Prediction | Result |
|---|---|---|
| 1 | A bare column gives every p in q for q = 128, 256, 512, no warm-up | **Held.** 893 of 893 fractions, in columns of 7, 8 and 9 sites. |
| 2 | One wire gives every p in q for every held-out q that is a power of two times one less than a power of two | **Held.** 13 values of q (96, 112, 120, 124, 126, 127, 192, 224, 240, 248, 252, 254, 255): 2,357 of 2,357 fractions. |
| 3 | Two wires give every p in q for the three two-wire families | **Held.** 52 values of q, 9,424 of 9,424 fractions: minus 3, 12 values (among them 1000), 2,882 of 2,882; minus a power, 25 values, 4,300 of 4,300; product, 15 values, 2,242 of 2,242. |
| 4 | Every design is clean | **Held.** 68 of 68 designs, from every state of each column (128 to 4,096 states): every pulse rests, none refused, no two arriving together. |
| 5 | The stated warm-up is never too short, and for some design it is needed | **Held.** Too short in 0 of 68. Needed in full in 61: for q = 191 the stated 33 pulses are all needed. In 7 fewer would do (q = 127 and 255 need none; 93, 105, 189, 217 and 225 need 1). |
| 6 | Evenness is bounded; the bare column's worst is the formula's; nothing with q at most 256 is 5 pulses out | **Held.** Bare: 313/128, 711/256, 1593/512, the three predicted. The largest for q up to 256 is 873/236 = 3.70 pulses (103 in 236). For q = 1000 it is 4140/1000 = 4.14 (661 in 1000). |
| 7 | Every list the distributor rule makes works | **Not run** on the held-out lists. |
| 8 | Every list the rule does not make cannot be made in that column | **Not run** on the held-out lists. |
| 9 | The runtime agrees with the tool | **Not run** on the held-out designs. |
| 10 | Python agrees | **Not run** on the held-out designs. |

The counts in rows 1 to 6 are sums over the lines of `out-share-test.txt`; the last command below prints the totals. Rows 1 to 6 rest on the tool's own few lines for the rule, because the witnesses that would check them on these designs did not run. What stands behind those lines is under "What was checked and what was not".

## What can be ordered

Given p and q, the rule writes the column down. Three examples from the held-out run, none seen before it:

| Asked for | Column | Port | Wires | Warm-up | Worst evenness over all p |
|---|---|---|---|---|---|
| any p in 96 | 8 sites | 1 | 2 → 0 | 1 | 277/96 = 2.89 pulses |
| any p in 125 | 9 sites | 2 | 7 → 0, 7 → 1 | 1 | 316/125 = 2.53 |
| any p in 1000 | 12 sites | 2 | 7 → 0, 7 → 1 | 1 | 4140/1000 = 4.14 |

Thousandths come from a column of twelve switches and two wires: 125 = 2^7 - 3, and three halving sites above for the 8.

**Which q.** A bare column: powers of two. One wire: a power of two times 3, 7, 15, 31, 63, 127, 255. Two wires: a power of two times 5, 9, 11, 13, 21, 23, 27, 29, 45, 47, 49, 55, 59, 61, 93, 95, 105, 111, 119, 123, 125, 189, 191, 217, 223, 225, 239, 247, 251, 253 (those met up to 256). So halves, thirds, quarters, fifths, sixths, sevenths, eighths, ninths, tenths, elevenths, twelfths, thirteenths, fourteenths, fifteenths and sixteenths all have a design; **seventeenths, nineteenths and twenty-fifths do not.**

## What blocks the rest

This is from the exploration, not the frozen test.

* **A column cannot make seventeenths with two wires, though it can count to multiples of 17.** In columns of at most 9 sites with two wires, 166 nets have every cycle a multiple of 17, 229 of 19, 166 of 25, 166 of 37 and 166 of 41. In none of them does any set of exits repeat within 64 pulses with a share that is a seventeenth, nineteenth, thirty-seventh or forty-first; for 25 only fractions that reduce to fifths appear (4 of 24). The state goes round a cycle of a multiple of 17, but the exits do not repeat every 17 pulses.
* **For 33, 39, 43, 53 and 57 no column net with one or two wires has every cycle a multiple** at all: 0 nets each. For 51, 8 one-wire nets do and no two-wire net.
* **A rectangle can.** A 2 by 6 grid with wires 7 → 1 and 11 → 6, port 8, gives every p in 17; so does a 6 by 2 with 9 → 6 and 11 → 3, port 4. A 2 by 3 with one wire, 5 → 0, port 4, gives every fifth. Rectangles with two wires gave 17 of 18 nineteenths and 23 of 24 twenty-fifths. There is no rule for these here: they were found by trying every net.

## Evenness

Every divider is exact over q pulses and never far out inside them. The worst over all p, in pulses:

| Family | q up to 64 (exploration) | q from 65 to 128 | q from 129 to 256 |
|---|---|---|---|
| Bare | 135/64 = 2.11 | 313/128 = 2.45 | 711/256 = 2.78 |
| One wire | 155/60 = 2.58 | 363/124 = 2.93 | 819/252 = 3.25 |
| Two wires, minus 3 | 148/52 = 2.85 | 372/116 = 3.21 | 856/244 = 3.51 |
| Two wires, product | 106/36 = 2.94 | 274/84 = 3.26 | 654/180 = 3.63 |
| Two wires, minus a power | 131/44 = 2.98 | 369/108 = 3.42 | 873/236 = 3.70 |

It is bounded for each divider, since the exits repeat every q pulses. It is **not bounded over all q**: it grows by about a third of a pulse each time q doubles. For the bare column the worst is exactly k/3 + 1/9 - (-1)^k / (9 × 2^k) for k from 4 to 9. The worst p for the bare column is the one nearest a third of q (43 in 128, 85 in 256, 171 in 512). The rule names exits by binary digits, and that is the cost of it.

## The distributor

Not run on the held-out lists. From the exploration only, and with no credit:

| q | Outputs | Lists | Rule makes | Of them work | Rule does not make | Of them, no other exits would do |
|---|---:|---:|---:|---:|---:|---:|
| 8 | 3 | 5 | 4 | 4 | 1 | 1 |
| 16 | 3 | 21 | 14 | 14 | 7 | 7 |
| 16 | 4 | 34 | 7 | 7 | 27 | 27 |
| 32 | 3 | 85 | 47 | 47 | 38 | 38 |
| 7 | 3 | 4 | 2 | 2 | 2 | 2 |
| 15 | 3 | 19 | 8 | 8 | 11 | 11 |
| 15 | 4 | 27 | 4 | 4 | 23 | 23 |

A column splits one stream three or four ways at once, exactly: 5, 2 and 1 of every 8 by E0 with E2, E1, and N; 4, 2 and 2 of every 8 by E0, E2 with N, and E1; a third each of every 3 by E0, E2 and N of the one-wire column of three, with two more pulses of every 3 leaving by E1, since the wire adds pulses.

**What blocks the others is that a column has one exit of each size.** 3, 3 and 2 of every 8 cannot be made in the column of three: its exits send 4, 2, 1 and 1, and every way of sharing them out was tried. A column gives only lists whose binary digits do not collide. Most lists are not like that: 38 of the 85 three-way lists for 32.

## What was checked and what was not

* **Checked, in exploration only**: the runtime agreed with the tool on every pulse of the 21 designs for q from 2 to 24 on NEON (1,680 of 1,680 pulses; 242 of 242 fractions exact by the runtime's own exits) and of the 5 designs for q from 20 to 24 on scalar (702 of 702; 105 of 105). Python agreed on 240 of 240 drawn pulses over the 48 designs for q up to 64. All five families are among them.
* **Not checked**: the held-out designs through the runtime or Python. The 12,674 held-out fractions rest on the tool's own lines.
* **Not run**: the held-out distributor lists.

## Departures and additions

* **Predictions 7 to 10 were not run on the held-out cases.** The command that runs the witnesses, the Python recount and the lists was refused by the session's permission check, twice. It was not retried in another form. `out-share-witness.txt`, `out-share-recount.txt` and `out-share-lists.txt` do not exist. Nothing of theirs was seen.
* `out-share-explore.txt`, `out-share-small.txt` and `out-share-witness-small.txt` are the exploration's outputs, kept. They were made before the last change to the tool, which rewrote only the distributor rule, before the freeze. `out-share-test.txt` was made by the tool as it now is.
* The table in the design rule leaves out one count that is true and not needed: in the product family site a sends m of every q0 east.
* The totals in the results table are sums over lines of `out-share-test.txt`, not a line the tool prints.

## Limits

* The rule covers five families of q0 and no others. That 126 of the 194 held-out q have no design is the rule's limit, not a proof that no grid does it; for q up to 64, columns of at most 9 sites and two wires, the exploration found none.
* Rectangles make fractions columns do not, and there is no rule for them.
* Columns of at most 13 sites. Nothing is proved: the counts in the rule were worked out by hand and found to hold on every case run.
* Pulses one at a time, each left to come to rest. Trains were not run here; [the loop](native_loop.md) found that a wired grid refuses trains that come too fast.
* A wired divider sends out more pulses than come in: the wires add them. "p in q" counts the named exits against the pulses put in at the port.
* The distributor rule covers q = 2^k and 2^k - 1 only.

## To rebuild and re-run

From the repo root, with T a scratch directory:

```
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o $T/share experiments/native/share.c build/libsg.a -ldl -lpthread

# the held-out test (done): out-share-test.txt
mkdir -p $T/t; (seq 65 256; echo 512; echo 1000) | xargs -P 8 -I{} sh -c "$T/share test {} {} > $T/t/{}.txt"
for q in $(seq 65 256) 512 1000; do cat $T/t/$q.txt; done > experiments/native/out-share-test.txt

# NOT YET RUN: the witnesses and the recount
mkdir -p $T/w $T/d; (seq 2 256; echo 512; echo 1000) | xargs -P 8 -I{} sh -c "$T/share witness {} {} 4 > $T/w/n{}.txt; SHARE_BACKEND=scalar $T/share witness {} {} 4 > $T/w/s{}.txt; $T/share dump {} {} 20 | python3 -B -S experiments/native/share.py > $T/d/{}.txt"
for q in $(seq 2 256) 512 1000; do cat $T/w/n$q.txt $T/w/s$q.txt; done > experiments/native/out-share-witness.txt
for q in $(seq 2 256) 512 1000; do [ -s $T/w/n$q.txt ] && echo "q $q $(cat $T/d/$q.txt)"; done > experiments/native/out-share-recount.txt

# NOT YET RUN: the distributor lists
for a in "64 3" "64 4" "128 3" "128 4" "256 3" "31 3" "31 4" "63 3" "63 4" "127 3" "127 4"; do set -- $a; $T/share lists $1 $2; done > experiments/native/out-share-lists.txt

# exploration: out-share-small.txt, out-share-witness-small.txt, out-share-explore.txt
$T/share test 2 64 > experiments/native/out-share-small.txt
$T/share witness 2 24 3 > experiments/native/out-share-witness-small.txt; SHARE_BACKEND=scalar $T/share witness 20 24 3 >> experiments/native/out-share-witness-small.txt
for s in "1 1" "1 2" "1 3" "1 4" "1 5" "1 6" "1 7" "1 8" "1 9" "2 1" "2 2" "2 3" "2 4" "3 1" "3 2" "3 3" "6 1" "2 5" "2 6" "3 4" "6 2"; do for k in 0 1 2; do set -- $s; $T/share explore $1 $2 $k 17 19 25 33 35 37 39 41 43 51 53 57; done; done > experiments/native/out-share-explore.txt

# the totals in the results table
awk '/no-design/ {z++} / family / {n++; for (i = 1; i <= NF; i++) { if ($i == "fractions") f += $(i+1); if ($i == "worked") w += $(i+1); if ($i == "clean" && $(i+1) == "yes") c++ } } END { print "designs", n, "clean", c, "fractions", f, "worked", w, "no-design", z }' experiments/native/out-share-test.txt
```

## Completed by the project manager

*Added 23 December 2026 by the project manager, after the agent's report. Nothing above is changed. The tool is as the agent left it; it was rebuilt from source and these three steps, which the agent's session was not permitted to run, were run once.*

The held-out test was also made again from the rebuilt tool: `out-share-test.txt` is the same, byte for byte.

| | Prediction | Result |
|---|---|---|
| 7 | Every list the distributor rule makes works | **Held.** 4,316 of 4,316 lists over 11 cases (q = 64, 128, 256, 31, 63, 127; three and four outputs). |
| 8 | Every list the rule does not make cannot be made in that column by any choice of exits | **Held.** 38,010 of 38,010. |
| 9 | The runtime agrees with the tool on every pulse, scalar and NEON, and every window counted from its own exits is exact | **Held.** On the 68 held-out designs: 103,168 of 103,168 pulses on each backend, and 12,674 of 12,674 fractions exact by the runtime's own exits on each. Over all 116 designs from q = 2 to 256, 512 and 1000: 115,620 of 115,620 pulses and 14,133 of 14,133 fractions on each backend. |
| 10 | Python agrees on every pulse it runs | **Held.** 1,360 of 1,360 on the held-out designs; 2,320 of 2,320 over all 116. |

Outputs: `out-share-lists.txt`, `out-share-witness.txt`, `out-share-recount.txt`. With these, all ten predictions held.
