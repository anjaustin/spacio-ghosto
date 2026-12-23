# A governor: the regulator with its gate, its timing and its intake made native

**Design, predictions and decision rules, written 23 December 2026 before the tool was written or any run of it made.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[A clock, and a regulator that holds a rate](native_regulator.md) built a regulator in the runtime and named three things in it that the host writes and the rule does not: the release gate is a link written on some ticks and not others; the intake is closed on 3h ticks of every period; the program must know the clock's beat when it is written. Its search for a store that times itself covered one grid of at most 9 sites with one inner wire, found none, and named the missing thing as "a port that takes pulses from two sources".

This entry tries to close that. It searches wider, finds where two sources into one port are really needed, builds a regulator with standing wires only, and measures what is still missing.

Words used here. A wire is **standing** if it is one link on every tick; no tick of it is chosen by the host. The **intake** is the pulses the host puts in at one port; their ticks are the host's. A **lap** is one trip of a pulse round a loop of wire. The **doubler** is defined below. The **wait rule** and the **merge rule** are two changes to the rule, defined below; neither is the runtime.

## Exploration, declared

These were run before this section was written, in throwaway scripts. They earn no credit.

* **A search of small designs under the runtime's rule.** A clock of period 16, one or two more grids, a standing wire from any site into any port but the intake's, each port fed by at most one wire. About 750 million designs in the families of part 1 below, each tried on a specification like that of part 1 but with only one stopping stream. None passed. Most were refused at the first stream.
* **The same search with ports that merge.** Stopped early. Its survivors in 2 by 3 were sites wired to themselves that the intake starts after several pulses and nothing stops; the one stopping stream was too short to catch them. Part 1 has a second, longer one.
* **Two sources into one site.** In one grid of up to 3 by 3 with ports fed straight from two sources, no site was visited once for every pulse of both: 0 of 1,918,992 designs. A site visited once for every pulse of one source is common. With one more grid a port was found that takes one source by wire and the other by routing, every pulse of both.
* **The governor below**, in a Python script, at h = 3 and P = 16 only, 292 ticks. Intake at spacings 2, 4, 6 and 8: not refused, 7 pulses out 16 ticks apart, the same at each. 4,000 drawn streams of up to 7 pulses, half on even ticks: under the wait rule 4,000 did what the model says. Under the runtime's rule 557 were refused and the other 3,443 did what the model says; of the 2,000 on even ticks 91 were refused, the same 91 the model marks. An earlier layout with a separate site D, at h = 4 and P = 16, was run under the merge rule on 3,000 drawn streams: wrong in 1,338, the same 1,338 in which two pulses came to one site together.
* The wires' delays were first set with the parity wrong; every even spacing was refused. The rule below is the corrected one.

## What is measured

The tool has its own few lines for the rule and for links. Every program it runs under the runtime's rule is also run by the runtime, on NEON and on scalar, and the whole trace compared: every site with a pulse on every tick, and every switch. A drawn sample is run by the Python simulator.

A run under the wait rule or the merge rule cannot be given to the runtime as it stands. It is **replayed**: the tool writes a second program with the same grids, a drive on each tick a pulse of the intake went in, and one link for each pulse a wire put in, from the tick its source fired to the tick it went in. That program is the runtime's own, and the runtime must give the same whole trace, on NEON and scalar. This checks every routed step and every switch of such a run. It does not check that the waiting was done as the wait rule says; for that the Python script has its own few lines for the two rules and runs a drawn sample.

### 1. A wider search, under the runtime's rule

**A design**: a clock K, one site wired to itself with a standing wire of delay P, started by a pulse on tick 0; then one or two more grids; then standing wires, each from any site of the program, K among them, into a port, with a delay of 1 to dmax. A port has at most one wire. One port, with no wire, is the intake. Every starting state of the sites other than K. Programs of 320 ticks; a wire is written for every tick on which it lands by tick 311; the intake stops by tick 311.

**The specification.** A design passes if some site other than K, the **output**, does all of these, with nothing refused in any of the runs:

* (a) with the intake at one pulse every 2 ticks from tick 1 to the end, and again at one every 8, it has the same number of visits in ticks 128 to 319, and at least 3;
* (b) with no intake it is never visited;
* (c) with 10 pulses 3 ticks apart from tick 1, and again with 40 pulses 2 apart, it is not visited from tick 192 on, and is visited no more times than pulses were put in;
* (d) at one pulse every 3, 4, 5, 6 and 7 ticks, the same number as in (a).

The tests are made in that order and a design is dropped at the first it fails. The band is the factor of four from 2 to 8.

**Families run in full, every run through the runtime**, at P = 16 and again at P = 12, which no exploration used: K with 2x2; 2x3; 3x2; 2x2 and 1x1; 1x2 and 1x2; 1x3 and 1x1; 2x1 and 2x1; 3x1 and 1x1; 1x2 and 2x1; 1x1, 1x1 and 1x1. dmax 3, any number of wires.

**Larger families, every run by the tool's rule and one design in 256 through the runtime**, at P = 16: K with 3x3, dmax 2; 2x2 and 1x2, 2x2 and 2x1, 2x3 and 1x1, 3x2 and 1x1, dmax 2 and at most 4 wires besides the clock's; 2x2 and 2x2, dmax 2, at most 3.

### 2. Two sources into one port

* **Two standing wires.** Two sources, one site each, and a third site. A standing wire from each source to the third, delays d1 and d2 from 1 to 8. No pulse is ever driven.
* **A wire and a routed pulse.** A column of two; a source of one site. A pulse driven at the bottom of the column on tick e, e from 0 to 15, and at the source on tick 4; a standing wire from the source to the top, delay d from 1 to 8.
* **A meeting.** A 2x2 grid. Source one is wired to the south-east site and source two to the north-west site, delay 1. Source one is pulsed at ticks 20, 40, 60 and 80, source two the same ticks moved by e, e from -8 to 8. Every state of the grid.
* **The doubler.** A column Y, X, Q and a column A0, A1. Source one is wired to A1 with delay 1, to A0 with delay 2 and to Y with delay 5; A1 is wired to X with delay 1. Y starts at 1 and the rest at 0. Source two is wired to Q with delay 1. Source one is pulsed 8 times 20 ticks apart from tick 10, source two the same ticks moved by e, e from -9 to 9.
* **No site in one grid.** Grids 2x2, 2x3, 3x2 and 3x3. Each port is fed by a standing wire from source one or from source two, with a delay of 1 to 4, 3, 3 and 2 in the four shapes, or is not fed. Every state. Eight drawn streams in which no two pulses, of either source, are less than 12 ticks apart. A site **takes both** if in every stream it is visited once for each pulse of source one alone, once for each of source two alone, and once for each pulse when both run.

### 3. The governor

**The design rule.** For a store of h switches, h at least 1, and a period P that is even and at least 3h + 6:

* Two grids. The first is a column of h + 4 sites, from the bottom: Y, X, the store C0 to C(h-1), the gate T, and the output Tn. The second is a column of two: A0 below A1. Y starts at 1. Everything else starts at 0.
* The intake port is C0. A pulse in is one more stored: it counts the store down, and where the store was empty it runs on up into T.
* Standing wires, all from Tn, with b = 1 if h is odd and 2 if h is even: to A1 with delay 1; to A0 with delay 2; to Y with delay b + 4; to Cj with delay b + 2 + 3j, for j from 1 to h - 1; and to T with delay P - 1, the **lap**. One more from A1 to X with delay b.
* That is h + 6 sites and h + 4 standing wires. No clock, and no link on a chosen tick.
* The program has L ticks, the smaller of 640 and 2048 / (h + 4) rounded down, so that its links fit the runtime's 2,048. A wire is written for every tick on which it lands by tick L - h - 5.

Why it should work. Y, X, A0 and A1 are the **doubler**: X is visited twice for every visit to Tn, so it sends exactly one pulse north into C0 each time, by routing. So C0 has two sources, the intake by the host and the step by routing, and T has two, the store by routing and the lap by wire. A visit to Tn sends one pulse to each store switch: that takes one out. The step runs on up into T exactly when the store still holds something. T is the gate: a lap that finds T set again goes on to Tn; one that does not, leaves. A pulse into an empty store with no lap running goes through T and starts one. With P even and the delays above, the step lands on ticks of the other parity from the intake that started the lap.

**The model.** Pulses put in at ticks a1, a2, and on. The first comes out, as a visit to Tn, at o1 = a1 + h + 1. After that o(k+1) is the later of o(k) + P and a(k+1) + h + 1, and one tick more if those two are equal. If those two are equal the runtime's rule **refuses** the run: the pulse reaches T on the tick the last lap comes home. The model is claimed only while no more than 2 to the h less one pulses are in the store at once.

**The specification** is the model: every pulse comes out once; no two outputs are closer than P; while the store is not empty they are exactly P apart; nothing comes out that was not put in; nothing is refused.

**The band.** Intake on even ticks; every gap between pulses less than P; never more than 2 to the h less one stored. Within it the two equal times of the model cannot happen, so nothing is refused.

**Held out.** (h, P) = (2, 12), (4, 18) and (5, 22): 341, 256 and 227 ticks. None was run in exploration, in any form. (3, 16) is run too and reported apart, with no credit. Intake pulses later than tick L - 3P are not sent. With n the smaller of 2 to the h less one and (L - 60) / P rounded down:

* **Factor of four.** n pulses at spacings 2, 4, 6 and 8, starting at ticks 0, 10 and 22. 12 runs for each (h, P).
* **In the band.** 300 drawn streams for each: 1 to n pulses, a first tick even and below P, gaps even, from 2 to the smaller of 8 and P - 2.
* **Even ticks, any gap.** 300 drawn streams for each: 1 to n pulses, a first tick even and below P, gaps even, from 2 to G with G drawn from 4, 10, 2P and 3P.
* **Any ticks.** 300 drawn streams for each: as the last, but ticks of either parity and gaps from 1.
* **Slower than the clock.** 5 pulses from tick 0 at spacings P, P + 2, 2P and 2P + 6.
* **Filling.** 2 to the h plus 3 pulses at spacing 2 from tick 2.
* **Idle.** No intake.

**The same programs under two other rules, in the tool only.** The **wait rule**: a pulse put at a port, by the host or by a link, on a tick when a routed pulse is arriving there, or when another pulse is put there, waits at the port; one waiting pulse goes in on each later tick on which no routed pulse arrives. Nothing is refused, when a program is built or when it runs. The **merge rule**: such pulses become one with whatever arrives, as two routed pulses do. Every stream above is run under both.

## Predictions

The search.

1. **No design in the families run in full passes, at P = 16.** *Firm*; exploration ran these with a weaker test. **Nor at P = 12.** *Tentative.*
2. **No design in the larger families passes.** *Firm*, for the same reason.

Two sources.

3. **Two standing wires into one port cannot be built**: the runtime refuses all 64 pairs of delays, though no pulse is ever driven. *Firm.*
4. **A wire and a routed pulse into one port can be built, and the run is refused exactly when they come on one tick**: when e + 1 = 4 + d, 8 of the 128 cases; in the other 120 the top site is visited twice. *Firm.*
5. **A meeting is never refused, passes every other pulse of each source, and makes two that come together one.** In every case the meeting site's visits are 4 less the number of ticks on which both a pulse of source one and a pulse of source two reach it. *Firm.*
6. **The doubler gives a port both sources in full**: Q is visited 16 times in every run that is not refused, and the run is refused for exactly one e. *Firm.*
7. **In one grid fed straight from the two sources, no site takes both.** *Firm.* The reason is given with the results, as an argument and not only a count.

The governor, under the runtime's rule.

8. **Factor of four: nothing refused, and the output exactly constant.** In all 36 held-out runs, n pulses out, the first at the first intake tick plus h + 1 and each P after the one before, the same at every spacing. *Firm.*
9. **In the band: nothing refused, and every run as the model says.** 900 of 900. *Firm.*
10. **Even ticks, any gap: a run is refused exactly when the model has its two times equal; every other run is as the model says.** *Firm.*
11. **Any ticks: every run that is not refused is as the model says.** *Firm.* How many are refused is reported.
12. **Slower than the clock: one out for each one in, h + 1 ticks after it, at spacings P + 2, 2P and 2P + 6. At spacing P the run is refused.** *Firm.*
13. **Idle: no site is ever visited.** *Firm.*

The same programs under the other rules.

14. **Under the wait rule every stream of predictions 8 to 12 is as the model says**, the one tick more included. *Firm.*
15. **Under the merge rule more than half of the runs that the runtime refuses give a wrong output.** *Tentative.*
16. **Filling, under the wait rule: no pulse is lost; once the store has taken more than it holds, some outputs are closer than P.** *Tentative*; seen once in another layout.

Witnesses.

17. **The runtime agrees with the tool** on every program run under the runtime's rule, and on every replay, NEON and scalar, the whole trace. *Firm.*
18. **Python agrees** on every program and every replay it runs, and its own lines for the wait rule and the merge rule agree with the tool's. *Firm.*

Not predicted, and reported: how many designs reach each test of the search; how many runs on any ticks are refused; what filling does under the runtime's rule; the cost in sites, wires, links and ticks.

## What would change the conclusion

* If prediction 1 or 2 fails, some small design is a regulator at every spacing from 2 to 8 with no condition on the intake's ticks. It is named and tested further before anything is claimed for it.
* If predictions 3 to 7 hold, "a port that takes pulses from two sources" is not what is missing: such a port can be built. What is missing is what happens when the two come on one tick.
* If predictions 8 and 9 hold, a regulator exists in the runtime with standing wires only, with no clock, on one condition that the host keeps: the intake's ticks are even, and it is not slower than the output. If either fails on a held-out size the design rule is wrong and is not mended inside this entry's frozen test.
* If prediction 14 holds and 15 holds, the smallest change found that removes the condition is a port that waits; a port that merges is not enough.
* If prediction 17 fails anywhere, nothing here stands until it is understood.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `dd19dcef89a23ddd7a4b55d6444c1a811a3c55cf586e674ab05cca76cfcb1e19` over its 15,638 bytes.*

Seventeen predictions held, and one held at one size of three. The governor worked first time at all three held-out sizes; the tool was not changed after the held-out run.

| | Prediction | Result |
|---|---|---|
| 1 | No design in the families run in full passes | **Held.** P = 16: 7,656,792 designs, pass 0. P = 12: 7,656,792 designs, pass 0. Every one of the 19,684,560 runs went through the runtime. |
| 2 | No design in the larger families passes | **Held.** 731,874,176 designs, pass 0. 902,971,628 runs by the tool's rule; the 3,530,230 runs of one design in 256 went through the runtime. |
| 3 | Two standing wires into one port cannot be built | **Held.** 64 of 64 refused when built, with no pulse driven. |
| 4 | A wire and a routed pulse: refused exactly when on one tick | **Held.** 128 cases: 8 on one tick, the same 8 refused; the other 120 visited twice. |
| 5 | A meeting is never refused, passes every other pulse, makes two one | **Held.** 272 cases, refused 0; each source passed 2 of its 4 pulses in all 272; visits were 4 less the pulses that met in 272 of 272, 8 of them with a meeting. |
| 6 | The doubler gives a port both sources in full | **Held.** 19 runs: 18 with Q visited 16 times, 1 refused, the one in which the two land on one tick. |
| 7 | In one grid fed straight from the two, no site takes both | **Held.** 1,918,992 designs, 0. 3,403,664 runs. The argument is below. |
| 8 | Factor of four: nothing refused, output exactly constant | **Held.** 36 of 36 runs, refused 0. 3, 10 and 7 pulses out at the three sizes, the first h + 1 ticks after the first pulse in, each P after the last. |
| 9 | In the band: nothing refused, every run as the model | **Held.** 900 of 900, refused 0. 3,471 pulses in, 3,471 out. |
| 10 | Even ticks, any gap: refused exactly when the model has its two times equal | **Held.** 900 runs: 52 refused, and the model has the two times equal in those 52 and no others. The other 848 are as the model says. |
| 11 | Any ticks: every run not refused is as the model | **Held.** 900 runs: 238 refused, 662 not, and 662 as the model. |
| 12 | Slower than the clock | **Held.** Spacing P: refused, 3 of 3. Spacings P + 2, 2P and 2P + 6: 9 of 9 runs, 43 pulses in, 43 out, each h + 1 ticks after its pulse. |
| 13 | Idle: no site is ever visited | **Held.** 3 of 3: visits 0. |
| 14 | Under the wait rule every stream is as the model says | **Held.** 2,748 of 2,748, the 76 with one tick more among them. |
| 15 | Under the merge rule more than half the refused runs are wrong | **Held.** All of them: 290 of the 290 drawn runs the runtime refuses, and the 3 at spacing P. |
| 16 | Filling under the wait rule: none lost, some outputs closer than P | **Held at one size of three.** h = 2: 7 in, 7 out, least gap 9 against P = 12. h = 4 and h = 5: the program ends first, with 14 of 19 and 10 of 35 out, every gap exactly P. |
| 17 | The runtime agrees with the tool | **Held.** 26,621,691 of 26,621,691 programs under the runtime's rule, NEON and scalar: 11,965,883 that finish, 14,655,744 refused, 64 that cannot be built. 5,502 of 5,502 replays, NEON and scalar. |
| 18 | Python agrees | **Held.** 8,338 of 8,338: 6,577 programs of the runtime's rule in its simulator, replays among them, and 918 runs under the wait rule and 843 under the merge rule in its own lines. |

## The wider search found nothing

Over 747,187,760 designs of a clock, one or two more grids and standing wires, none meets the specification at every spacing from 2 to 8.

| Family | Designs | Refused at the first stream | Pass (a) | Pass (b) | Pass (c) | Pass (d) |
|---|---:|---:|---:|---:|---:|---:|
| In full, P = 16 | 7,656,792 | 5,906,984 | 436,520 | 488 | 0 | 0 |
| In full, P = 12 | 7,656,792 | 5,897,724 | 424,604 | 488 | 0 | 0 |
| Larger, P = 16 | 731,874,176 | 587,972,916 | 27,171,160 | 21,784 | 1,624 | 0 |

* **Four designs in five are refused at once**, at one pulse every 2 ticks: 599,777,624 of all of them. A standing wire into a grid that the intake also runs through is refused as soon as the two come together.
* **(a) is easy and means little.** 28,032,284 designs have a site with the same count at spacings 2 and 8. Only 22,760 of them have such a site that is silent when idle.
* **The 1,624 that also stop when the intake stops** are in 3x3 and in two 2x2 grids. None holds its count at spacings 3 to 7. Five were printed by a throwaway script: each counts 23 at spacing 2 and 23 at spacing 8, and other numbers, from 27 to 62, at spacings between. They divide the intake, and the two ends of the band happen to agree.
* The fast copy of the rule that the search uses gave the same outcome and the same counts as the tool's rule in all 23,214,790 runs that were checked.

## Two sources into one port

**"A port that takes pulses from two sources" is not what is missing. Such a port can be built, three ways, and each fails the same way.**

* **Two standing wires: never.** A link reserves its landing tick whether or not it fires, so two standing wires into one port cannot be built, at any pair of delays.
* **A wire and a routed pulse: yes, in full, and refused when they come together.** A port takes a wire, and it also takes what its one neighbour routes into it. Nothing is reserved. The run is refused only on the tick both arrive.
* **A meeting: never refused, but half.** The site above one port and beside another takes both. Each port is a switch, so it passes every other pulse. Two that arrive together become one.
* **The doubler makes the routed half whole.** A neighbour that is visited twice for each pulse sends one north each time. Seven sites and five standing wires give a port every pulse of two sources: 16 of 16 in every run but the one where they land together, which is refused.
* **One grid fed straight from the two cannot do it.** No site of 1,918,992 designs took every pulse of both. The reason: a site visited V times sends at most (V + 1) / 2 each way. With n pulses from each source, call a site's shortfall 2n less its visits. The corner's is at least n. A port's is at least half its neighbour's, less a half. An inner site's is at least the mean of its two neighbours', less one. So at k steps from the corner the shortfall is at least n / 2^k - 2, which is above zero once n is more than 2^(k+1). In a grid of w by h no site takes both for more than 2^(w+h-1) pulses of each. The doubler gets round this by feeding a port from a site that is itself visited more than once a pulse.

So the store's two inputs can share a port. What cannot be had is an answer for the tick on which both arrive: the runtime refuses, and a meeting loses one.

## The governor

One program, standing wires only, no clock: a column that is doubler, store, gate and output, and a column of two. It was built from the design rule at three sizes it had never been run at, and did what the model says in every run that was not refused.

| Store | Period | Holds | Sites | Standing wires | Links | Ticks | Periods in the program |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 2 | 12 | 3 | 8 | 6 | 1,981 | 341 | 28 |
| 4 | 18 | 15 | 10 | 8 | 1,926 | 256 | 14 |
| 5 | 22 | 31 | 11 | 9 | 1,890 | 227 | 10 |

* **It holds a rate.** With the intake at one pulse every 2, 4, 6 and 8 ticks the output was the same in all 36 runs: one pulse each P ticks, for as many as went in, and then none. At h = 4, 10 pulses in at any of those spacings come out 18 ticks apart.
* **Irregular streams in the band**: 900 of 900 as the model, nothing refused.
* **It times itself.** The first pulse out is h + 1 ticks after the first in, whenever that is. Nothing in the program knows a beat.
* **The gate is the rule's own.** A lap goes on if the store sent a pulse up into T since the last one, and leaves the grid if not.
* **Slower than the clock**, the output falls to the intake's rate: one out for each in, h + 1 ticks later.
* **When the intake stops**, the store drains at one a period and the output stops. **Idle, nothing moves at all**: no site is visited. A pulse that was never stored never comes out: in every run of predictions 8 to 12 that was not refused, pulses out equal pulses in.
* **Where it is refused.** With the intake on even ticks, at one tick only: when a pulse reaches the gate on the tick the last lap comes home, P ticks after the output before it. All 52 refusals on even ticks are that, and all 3 at spacing P. With the intake on any tick, 238 of 900 drawn streams were refused. In 21 of them the model has the gate's tick. The tool does not sort the rest; by the design, they are a pulse going in or climbing the store on the tick a step lands there.
* **Filling.** Under the runtime's rule: at h = 2, 7 in and 7 out with one gap of 9; at h = 4 the run is refused; at h = 5 it runs to the end of the program with 10 of 35 out.

**What the host still keeps**, where before it kept a gate, a closed part of every period and the clock's beat:

1. **The intake is on even ticks.** Which ticks does not depend on the period, the store, or when anything started.
2. **The intake is not slower than the output**, or at least misses the one tick in each period on which the last lap comes home.
3. No more goes in than the store holds.

**The cost of standing wires.** The runtime has no standing wire; each is one link a tick. 2,048 links are 6 wires for 341 ticks or 9 for 227. That, and not the 640 ticks, is what ends the program.

## What a port that waits would buy

The same programs were run in the tool under two rules that are **not the runtime's**.

* **A port that waits.** Every stream is as the model says: 2,748 of 2,748, on any tick, at any gap. Nothing is refused. A pulse waits in 290 drawn streams, the same number the runtime refuses. The output is one tick late in the 76 streams where the model says so, the 3 at spacing P among them, and nowhere else.
* **A port that merges.** Wrong in every one of the 290, and in the 3 at spacing P: a pulse that merges is a pulse lost, and the count is off from then on. At h = 4, filling, 3 of 19 came out, the last at tick 43.

So the step that is missing from the rule is small and exact: **a pulse that finds its site taken should wait a tick**. Refusing costs the host a condition on its ticks. Merging costs the count.

Every one of these runs was replayed through the runtime with the waits written in as links, and the runtime gave the same trace: the wait rule is the runtime's rule with later landing ticks, and nothing else.

## What this shows

* **The three things the regulator borrowed from the host are now the rule's own**: the gate, the timing, and an intake that is never closed by the period. A regulator of standing wires runs in the runtime, with 8 to 11 sites.
* **One thing is still the host's: parity.** The intake keeps to even ticks. With that, and an intake not slower than the output, nothing is refused and the rate is exact.
* **No small design does better.** 747 million designs were tried at every spacing from 2 to 8, and none passed.
* **The missing piece was misnamed.** Two sources can share a port. What the rule lacks is a way for one of two pulses to wait.
* **For the question that started this**: what the machine gives off can now be stored and let out at a rate the machine sets and gates by itself. The host no longer says when. It only keeps off the odd ticks.

## Departures and additions

* **Before the whole run** the tool was tried on the four small modes of part 2, on the governor at the explored size (3, 16), on `both 2 2 4` and on the search of K with 2x2. One change followed: in `both`, a design is dropped as soon as no site has taken each source alone, and the count of designs with a site that takes one source was replaced by the count with a site that takes each alone, which is 0. Nothing was changed after that. The whole run followed, once.
* **The streams of "no site in one grid"** are 256 ticks long, which the frozen text does not say: 5 wires of 250 links fit the runtime's 2,048.
* **Prediction 16** was written for all three sizes and can be read at one. At h = 4 and h = 5 the program ends before the store has emptied.
* **Prediction 15** counts the drawn streams. The 3 runs at spacing P are also wrong under the merge rule and are named apart.
* **The explored size**, (3, 16), run by the tool as the three held-out sizes were: factor of four 12 of 12; in the band 300 of 300; even ticks 19 refused, the 19 the model marks; any ticks 100 refused and the other 200 as the model; wait rule 916 of 916; merge rule wrong in all 119 refused. It is in `out-governor-explored.txt` and earns no credit.
* **The look at the 1,624 designs that pass (c)** was a throwaway script on one slice each of two families, 5 designs printed. The tool itself says only that none passes (d).
* **Two words for one thing**: the tool's output says "model-has-two-times-equal" where the text says the pulse reaches the gate as the last lap comes home.

## Limits

* The search is bounded: one clock of period 16 or 12, at most 9 more sites in one or two grids, delays of at most 3, and in the larger families delays of at most 2 and at most 3 or 4 wires. It says nothing of larger designs, and the governor is one: it has no clock and 6 to 9 wires. Nothing here shows that no design works on every tick.
* The argument that one grid cannot take both sources is for ports fed straight from the sources, and for more than 2^(w+h-1) pulses of each. For a tall grid that is more pulses than a program has ticks; there the count stands alone, on grids up to 3 by 3.
* The governor is one design at three held-out sizes and one explored. Its periods are even, from 12 to 22. Its programs are 227 to 341 ticks: nothing was run for longer, and at h = 5 only 10 periods fit.
* That the band is never refused is argued from parity and found in 936 runs. It is not proved.
* The wait rule and the merge rule exist only in the tool and in the Python script. The runtime was not changed. A port that waits was not costed in the runtime's own terms.
* Filling was run once at each size, at one spacing.
* "For ever" and "never" mean the length of a program.

## To run again

```
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o /tmp/governor experiments/native/governor.c build/libsg.a -ldl -lpthread
(for m in wires routed meeting doubler; do /tmp/governor two $m; done) > experiments/native/out-governor-two.txt
(for s in "2 2 4" "2 3 3" "3 2 3" "3 3 2"; do /tmp/governor both $s; done) > experiments/native/out-governor-both.txt
(for s in "2 12" "4 18" "5 22"; do /tmp/governor govern $s; done) > experiments/native/out-governor-govern.txt
/tmp/governor govern 3 16 > experiments/native/out-governor-explored.txt
(for p in 16 12; do
  for g in "1 2 2" "8 2 3" "8 3 2" "4 2 2 1 1" "1 1 2 1 2" "1 1 3 1 1" "1 2 1 2 1" "1 3 1 1 1" "1 1 2 2 1" "1 1 1 1 1 1 1"; do
    set -- $g; n=$1; shift; for i in $(seq 0 $((n - 1))); do /tmp/governor search $p 3 9 1 $i $n "$@"; done
  done
 done
 for g in "16 2 9 3 3" "8 2 4 2 2 1 2" "8 2 4 2 2 2 1" "8 2 4 2 3 1 1" "8 2 4 3 2 1 1" "8 2 3 2 2 2 2"; do
   set -- $g; n=$1; d=$2; w=$3; shift 3; for i in $(seq 0 $((n - 1))); do /tmp/governor search 16 $d $w 256 $i $n "$@"; done
 done) > experiments/native/out-governor-search.txt
for d in "3 govern 2 12" "3 govern 4 18" "3 govern 5 22" "1 two wires" "1 two routed" "1 two meeting" "1 two doubler" "20 both 2 2 4" \
  "40 search 16 3 9 1 0 1 2 2" "300 search 16 3 9 1 0 4 2 2 1 1" "2000 search 12 3 9 1 0 8 2 3" "100 search 16 2 3 256 0 8 2 2 2 2"; do
  echo "sample: governor dump $d"; /tmp/governor dump $d 2>/dev/null | python3 -B -S experiments/native/governor.py
done > experiments/native/out-governor-recount.txt
```

Run under bash, not zsh, so that the lists split into words. The search is 134 runs of the tool; as written above they run one after another. They were run eight at a time, one small script each, and the whole took 346 seconds on eight cores.
