# A clock, and a regulator that holds a rate

**Design, predictions and decision rules, written 23 December 2026 before the tool was written or any run of it made.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[A grid that feeds itself](native_loop.md) found that a site wired to itself runs for ever, that a wire is feedback of count and not of rate, and that a train that comes too fast is refused, not slowed. It ended: a regulator would have to be built on purpose, from a clock and a counter or from meetings, and none was built.

This entry builds the clock, and tries to build the regulator: one program with one intake port and one output site, whose output keeps one rate while the intake's spacing changes.

Words used here. A **beat** is a pulse at the self-wired site. A wire is **standing** if it is written as one link on every tick. A **store** holds a count of pulses that came in and have not gone out. **Idle** means no intake.

## Exploration, declared

These were run before this section was written. They earn no credit; the frozen tests below repeat what matters with other numbers.

* No clock was run.
* **An output gated by a running clock.** Not searched. Reasoned: a site that keeps being visited sends its pulses north and east in turn, so the sites a running clock keeps visiting are closed: their north and east neighbours and the destinations of their wires are among them. A pulse that descends from the clock then never reaches a site that is silent when idle. Predictions 7 and 8 test this.
* **A store that times itself.** Since the clock cannot gate, the loop must start when a pulse comes in and die when the store is empty: a grid with an intake port A, a return port B, a start site D and a standing wire from D to B, the **lap**. Throwaway searches over single grids looked for this.
  * By counts, pulses one after another: no bare grid of up to 12 sites does it. With one more wire inside the grid, 7,904 machines in seven shapes of up to 9 sites hold two or three waiting pulses.
  * In real time, with the lap closed at 24 and 25 ticks and drawn intake streams: all 7,904 were refused or miscounted in some run. A wider search with a looser test (any divider allowed) over the same shapes found none either.
  * One machine was followed by hand with the intake kept to even ticks. It was refused at one spacing: the returning lap pulse is delivered onto an intake pulse climbing into the same site.
* **A regulator whose gate is written in the program's schedule.** The design below was tried once, in a throwaway script, at height 3 and period 24 on 306 streams. All matched the model. Heights 2, 4 and 5 and periods 16, 32 and 40 were never run.

## What is measured

The tool has its own few lines for the rule and for links. Every program it runs is also run by the runtime, on NEON and scalar, as a program of fixed length, and the whole trace compared: every site with a pulse on every tick, and every switch. A drawn sample is run by the Python simulator.

A program is at most 640 ticks. A wire is written for every tick on which its delivery fits and leaves the pulse time to leave the grid, so that each program ends with nothing inside.

### 1. The clock

**Lines.** Every column of 1 to 6 sites and every row of 2, 3 and 6. The self-wired site at every place in the line. Delays 1, 2, 3, 5 and 8. Every starting state. Started by one pulse driven at the site on tick 0.

**Rectangles.** 2 by 2, 2 by 3 and 3 by 2. The self-wired site at every port. The same delays, every state.

**The rule, held out.** One site alone, delays 1, 2, 3, 7, 13, 31, 64, 100, 211, 320 and 639. Columns of 3, 4, 5 and 6 with the bottom site wired to itself at delays 7, 9 and 11, from all zeros and from 20 drawn states each.

**Starting.** One site alone, delays 4 and 9: a pulse driven at each tick from 0 to twice the delay less one. A column of two with the upper site wired to itself, delays 4 and 9: a pulse driven at the lower site, holding 0, at each tick from 0 to three times the delay less one.

**Stopping.** Every shape of at most 6 sites, the self-wired site at every port, delays 1, 2, 3 and 5, every state, started at tick 0, with one more pulse driven at any port on any tick from 1 to twice the delay plus 3. 64 ticks.

### 2. A gate from a running clock

Every shape of at most 6 sites. A clock: any port wired to itself, delay 2 or 3. One more standing wire: from any site to any other port, delay 1 or 2. Every state for shapes of at most 4 sites, 8 drawn states for larger. Started at tick 0. 640 ticks.

The **kept set** is every site with a pulse on some tick from 64 on, with no intake. It is **closed** if the north and east neighbours of its sites, and the destinations of wires from its sites, are in it.

Then, for each port that no wire is delivered to: the same program with intake pulses at ticks 70, 71, 75, 90, 131 and 200. The tool marks every pulse that descends from the clock's starting pulse, by routing or by a wire; where two pulses arrive together the one pulse is marked if either was.

### 3. A store that times itself

The seven shapes 1 by 4, 1 by 5, 1 by 6, 2 by 3, 3 by 2, 2 by 4 and 3 by 3. Every intake port A, return port B, start site D, one more standing wire inside with delay 1 to 4, every state.

**By counts.** One pulse at a time, each left to come to rest. The machine **holds q** if, with up to q pulses waiting: a pulse into A reaches D exactly when nothing is in the store, and a pulse into B reaches D exactly when something is still waiting, for every order of pulses into A and B that keeps within q.

**In real time.** Every machine that holds 1 or more, with the lap wire from D to B closed at 29 ticks, and again at 30. Intake streams, in this order, until one fails: two pulses at ticks 0 and k for k from 1 to 96; then, for machines that hold 2 or more, three pulses at 0, 2 and k for k from 3 to 96. A stream **fails** if a pulse is refused, if D is not visited once for each pulse, or if two visits to D are fewer than the lap apart. A machine that fails none goes on to 2,000 drawn streams of 8 pulses, gaps of 1 to 40, a pulse held back while the store is full.

### 4. The regulator that is built

**The design rule.** For a store of height h and a period P of at least 4h + 5:

* Grids, in this order: the clock K, one site; the store C, a column of h + 1 sites, of which the top one is the start site D; the relay F, one site; the output O, one site. Everything starts at 0.
* K is wired to itself with delay P, standing, and started by one pulse on tick 0. It beats on every tick T that is a multiple of P.
* The intake port is the bottom of C. A pulse in is one more stored: the column counts down, and the store holds x when the column reads minus x.
* From each beat T, written only for that tick: one link from K to the bottom of C landing at T + 1 (the **probe**); h links from K to each of the h lower sites of C, all landing at T + h + 3 (the **first step up**).
* The **gate**: links from D to F written only for ticks T + h + 4 to T + 2h + 3, each landing one tick later.
* From F, written only for the ticks it can then have a pulse: one link to O landing one tick later, and h links to the h lower sites of C landing h ticks later (the **second step up**).
* The intake is **closed** on 3h ticks of every P: tick T + 1; ticks T + 4 to T + h + 3; ticks T + h + 6 to T + 3h + 4. A pulse that would arrive on a closed tick, or on a tick already taken, is put in on the next tick that is open and free.

Why it should work: the probe is one pulse counted in. The first step up takes one out, and reaches D inside the gate exactly when the store held something before the probe. Only then does F fire: one pulse to O, and one more taken out. An empty store is left as it was.

What is not native in it: the links from K, D and F are written on chosen ticks, not on every tick. The gate is the program's schedule. The clock, the store and the counting are the rule's own.

**The model.** A count x, from 0. At each beat T, in order: add the intake pulses put in up to tick T + 3 and not yet added; if x is not a multiple of 2 to the h, one output in this period and x falls by one.

**Held out.** (h, P) = (4, 32), (2, 16) and (5, 40), each as programs of 640 ticks. Intake pulses later than the last beat that has a whole sequence are not sent.

* **Factor of four.** n pulses, n the smaller of 12 and 2 to the h less one, at spacings 2, 3, 4, 5, 6, 7 and 8, starting at ticks 0, 9 and 21. 21 runs for each (h, P).
* **Irregular.** 200 drawn streams for each (h, P): 1 to 2 to the h less one pulses, a first tick from 0 to P − 1, gaps of 1 to G with G drawn from 3, 9, 20 and 60.
* **Slower than the clock.** 5 pulses at spacings P + 1, P + P/2, 2P + 3 and 3P, starting at ticks 0 and 7.
* **Filling.** 2 to the h plus 3 pulses at spacing 2 from tick 2.

## Predictions

The clock.

1. **A self-wired site beats every delay ticks, for the whole program, in every line and rectangle**: a pulse there on tick 0 and on every multiple of the delay for which a link was written, on no other tick, and nothing refused. *Firm.*
2. **A line is a counter the clock steps.** Count the sites from the self-wired one, k = 0, 1, to the end of the line, m sites. Read the starting state as a number v: in a column, a site holding 1 is worth 2 to the k; in a row, a site holding 0 is. Then beat j has a pulse at site k, on tick j times the delay plus k, exactly when v − j is a multiple of 2 to the k; and a pulse leaves the far end of the line exactly when v − j is a multiple of 2 to the m. In every case, on every tick. *Firm.*
3. **The whole condition of a line repeats every delay times 2 to the m ticks and no sooner**, wherever the program is long enough to show it twice. *Firm.*
4. **The rule for a clock of period P**: one site alone, wired to itself with delay P, one pulse driven on tick 0. It beats on the multiples of P and on no other tick, and its pulses leave north and east in turn, north first. Holds first time at all 11 held-out periods; and the columns at delays 7, 9 and 11 follow prediction 2. *Firm.* A period of 640 cannot be built in a program of 640 ticks. *Firm.*
5. **Starting.** A pulse driven at the site before the first delivery is due starts it from that tick. A pulse driven there on any later tick is refused when the program is built. A pulse routed into the site from below starts it at any tick. *Firm.*
6. **Nothing native stops it.** In every case of the stopping family, either the program is refused or the site beats on every multiple of the delay to the end. *Firm.*

A gate from a running clock.

7. **The kept set is closed**, in every program of part 2 that is not refused. *Firm.*
8. **No pulse that descends from the clock is ever at a site outside the kept set from tick 64 on**, with intake at any port, in every run that is not refused. *Firm.*

A store that times itself.

9. **By counts, some machine holds 2 or more.** *Firm*; seen in exploration.
10. **In real time, none works**: every machine that holds 1 or more fails some stream, at both laps. *Tentative*; machines that hold only 1 were not tried in exploration, nor these laps.

The regulator that is built.

11. **Nothing is refused** in any held-out run. *Firm.*
12. **Every held-out run does exactly what the model says**: an output pulse in the same periods, and in no other. *Firm.*
13. **Factor of four: the output is exactly constant.** In each of the 63 runs the output is one pulse in each of n periods in a row and none after, the same at every spacing. *Firm.*
14. **Slower than the clock, the output falls to the intake's rate**: one output for each pulse in, in the first period whose tick T + 3 is at or after it, and never a pulse that was not stored. *Firm.*
15. **Filling: the store forgets.** When the count stored reaches 2 to the h the store reads as empty, and those 2 to the h pulses never come out. *Tentative.*

Witnesses.

16. **The runtime agrees with the tool** on every program, NEON and scalar: built or not, refused or not, and every tick of the trace. *Firm.*
17. **Python agrees** on every program it runs. *Firm.*

Not predicted, and reported: the periods of rectangles; how often one more pulse gives a clock a second beat; how many machines hold how many; which failure ends each machine; where in its period the output pulse falls.

## What would change the conclusion

* If predictions 7 and 8 hold, a running clock built of standing wires cannot gate anything: what it gives off stays inside its own closed set. If either fails, there is a way out of the set, and where is reported.
* If prediction 10 fails, some machine of one grid and one wire is a native regulator, and it is named and tested further before anything is claimed for it.
* If predictions 11 to 14 hold, a regulator exists in the runtime with one thing that is not the rule's own: a link that is there on some ticks and not on others. If 12 fails, the design rule is wrong and is not mended inside this entry's frozen test.
* If prediction 16 fails anywhere, nothing here stands until it is understood.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `c7c6929e9d2e2252bcc48d1d14b5851a54e9bfce8a1bb7bad34f510fc76f13f9` over its 13,190 bytes.*

Fifteen predictions held, one failed as written, and one held on the part of its sample that was run.

| | Prediction | Result |
|---|---|---|
| 1 | A self-wired site beats every delay ticks, in every line and rectangle | **Held.** 5,290 of 5,290 lines and 2,800 of 2,800 rectangles: a pulse on every multiple of the delay and on no other tick. Refused 0. |
| 2 | A line is a counter the clock steps | **Held.** 5,290 of 5,290 cases, on every tick, the far end included. |
| 3 | The whole condition of a line repeats every delay times 2 to the m ticks and no sooner | **Failed as written.** 4,184 of the 5,034 cases long enough to show it twice. In the other 850 the first ticks are not part of the round: see below. |
| 4 | The rule for a clock of period P | **Held.** 11 of 11 held-out periods, first time. 252 of 252 held-out columns follow the counter rule on every tick, and 168 of the 168 long enough repeat as said. For 640 no link fits, and the runtime refuses the link as invalid. |
| 5 | Starting | **Held.** Driven before the first delivery: starts from that tick in 13 of 13. Driven later: refused at build in 13 of 13. Routed in from below: starts one tick later in 39 of 39. |
| 6 | Nothing native stops it | **Held.** 273,156 cases: 43,686 refused when built, 25,782 refused in the run, 203,688 beat on every multiple of the delay to the end. Stopped: 0. |
| 7 | The kept set is closed | **Held.** 15,673 kept sets, not closed 0. (25,216 programs; 9,543 were refused with no intake.) |
| 8 | No pulse from the clock is ever outside the kept set | **Held.** 46,202 runs with intake; 33,454 were refused; of the 12,748 that ran, 5,431 had a pulse outside the kept set and in none was it one that descends from the clock. Clock pulses outside: 0. |
| 9 | By counts, some machine holds 2 or more | **Held.** 3,952 of 13,750,272 machines hold 2 or more; 704 hold 3; none holds 4. |
| 10 | In real time, none works | **Held.** Of the 23,112 machines that hold 1 or more, at lap 29: 22,584 refused, 528 miscounted, 0 passed the sweep. At lap 30: the same counts. None reached the drawn streams. |
| 11 | Nothing is refused in any held-out run of the regulator | **Held.** 690 runs, refused 0. |
| 12 | Every held-out run does exactly what the model says | **Held.** 690 of 690, first time. |
| 13 | Factor of four: the output is exactly constant | **Held.** 63 of 63 runs. |
| 14 | Slower than the clock, the output falls to the intake's rate | **Held.** 24 of 24 runs: 120 pulses in, 120 out, each in the first period after its pulse. |
| 15 | Filling: the store forgets | **Held.** 3 runs: 7 in, 3 out, 4 never; 19 in, 3 out, 16 never; 35 in, 3 out, 32 never. |
| 16 | The runtime agrees with the tool | **Held.** 1,484,322 of 1,484,322 programs on NEON and the same on scalar, the whole trace of each: 1,326,676 that finish, 113,947 refused, 43,699 that cannot be built. |
| 17 | Python agrees | **Held on what was run.** 437 of 437, in 3 of the 13 samples meant. The other 10 were not run: see departures. |

## The clock

**A site wired to itself is a clock, and its delay is its period.** Once it has a pulse it has one every delay ticks, exactly, for as long as the wire is written. Nothing about the grid around it changes that: every state, every place in a line, every port of a rectangle.

**The rule for a clock of period P** is the smallest one there is: one site alone, wired to itself with delay P, one pulse on tick 0. It worked first time at 1, 2, 3, 7, 13, 31, 64, 100, 211, 320 and 639. In a program of 640 ticks every period from 1 to 639 can be built and 640 cannot: no link fits. Its pulses leave north and east in turn.

**The line beyond the site is a counter that the clock steps.** Each beat counts the line down by one. The site k places along has a pulse on one beat in 2 to the k, and a pulse leaves the far end on one beat in 2 to the m. So a column of m sites with its bottom site wired at delay d gives every period d, 2d, 4d and on up to d times 2 to the m, one at each site, and which beat is fixed by the starting state. All 5,290 cases and the 252 held-out columns agree on every tick.

**Prediction 3 was wrong about the start.** The round of d times 2 to the m ticks is exact, but the first ticks are not in it: before the first pulse has crossed the line, sites further along are missing the pulses that earlier beats would have sent. The tool was given a second measure after the run, starting at the tick the first pulse reaches the far end. In the three shapes whose lines of that run were read, 1 by 1, 1 by 2 and 1 by 3, it is 170 of 170. The other six shapes were not read: see departures.

**Rectangles** beat the same way. Their rounds, measured from the same later tick: 4 delays in all 240 cases of 2 by 2; 4, 8 or 16 delays in the 1,280 cases of 2 by 3, as 640, 320 and 320, and the same in 3 by 2. These were not predicted.

**Starting.** A pulse driven at the site starts it, but only before the first delivery is due: after that the wire has reserved every tick at that port and the runtime will not build the program. A pulse routed in from a neighbour starts it at any tick.

**Nothing stops it.** One more pulse anywhere either gets the program refused or leaves the clock beating. In 29,508 of the 203,688 cases that ran, the extra pulse reached the site off the beat and the clock then had two beats in each period. A clock can gain beats. It cannot lose one.

## A running clock cannot gate

The sites a running clock keeps visiting form a closed set in all 15,673 cases: nothing leads out of it. The reason is the rule itself. A site that is visited again and again sends its pulses north and east in turn, so both neighbours are visited again and again too; and a wire fires whenever its source has a pulse.

What follows was measured directly: with intake at every free port, no pulse that descends from the clock was ever at a site outside that set. In 5,431 runs the intake did reach such sites; the clock never did.

So an output that is silent while idle is outside the set, and everything that reaches it descends from the intake alone. **The clock cannot make it pulse, and cannot hold it back.** Standing wires give a clock no way to say "now": that is the step that is missing.

## A store that times itself

If the clock cannot gate, the loop must be the store's own: start when a pulse comes in, go round once for each pulse held, and die when the store is empty.

**By counts this exists.** 23,112 machines of one grid and one inner wire hold at least one waiting pulse; 3,952 hold two; 704 hold three. Each was replayed as one program, a pulse at a time, and all 23,112 did what the count said.

**In real time none works.** With the lap closed, every one fails some stream of two or three pulses: 22,584 are refused and 528 miscount, at each lap. The store needs two things put into one grid: the intake and the returning lap. Wherever both can reach the same site, a delivery can land on a pulse that is arriving, and the runtime refuses the program. The abstract machine is there; **what is missing is a port that takes pulses from two sources.**

## The regulator that is built

One program: a native clock, a native counter as the store, and a gate written in the schedule. Held out at three sizes, it did what the model says in 690 of 690 runs, with nothing refused.

| Store height | Period | Holds up to | Intake closed | Sites | Links |
|---:|---:|---:|---|---:|---:|
| 2 | 16 | 3 | 6 ticks of 16 | 6 | 1,064 |
| 4 | 32 | 15 | 12 ticks of 32 | 8 | 1,188 |
| 5 | 40 | 31 | 15 ticks of 40 | 9 | 1,256 |

* **It holds a rate.** With the intake's spacing at 2, 3, 4, 5, 6, 7 and 8 ticks, the output was the same in all 63 runs: one pulse in each period, for as many periods in a row as pulses went in, and then none. At height 4 that is 12 pulses in at any of those spacings, and 12 out at one every 32 ticks.
* **Irregular streams.** 600 drawn streams, 600 as the model says. At heights 2 and 4 every pulse came out: 400 of 400 and 1,644 of 1,644. At height 5, 2,325 of 3,023 came out before the program's 640 ticks ended; the model says the same.
* **Slower than the clock**, the output falls to the intake's rate: one out for each one in, in the first period after it. It never gave a pulse that was not stored.
* **When the intake stops**, the store drains at one a period and the output stops.
* **When the store fills, it forgets.** The store counts modulo 2 to the h. When it has taken in that many more than it has let out, it reads as empty and they are gone: 4, 16 and 32 pulses in the three runs.
* **Where the output falls.** Within h ticks of each other in the period: ticks 8 and 9 of 16; 10 to 13 of 32; 11 to 15 of 40.

Three things in it are not the rule's own, and each stands where a native step is missing:

1. **The gate is a link written on some ticks and not others.** This is the "now" that a running clock cannot give.
2. **The intake is closed on 3h ticks of every period.** One port takes the intake, the probe and the steps up; this is how the program gets round the missing port for two sources.
3. **The program must know the clock's beat when it is written.** The clock is started on tick 0 so that it does.

## What this shows

* **A clock is native, exact and easy**: one site and one wire, any period from 1 tick up, with a counter behind it for every power of two times that.
* **A regulator is not native.** Two steps are missing, and both were measured: a running clock cannot reach or hold back a silent output; and a store cannot take its intake and its own return through one grid without being refused.
* **With a schedule, it is fewer than ten sites and works exactly.** Store and release, a fixed rate over a factor of four in spacing, nothing emitted that was not stored.
* **For the question that started this**: what the machine gives off can be stored, counted and released at a rate it sets itself, but the gate that does the releasing has to be written by whoever writes the program. The rule supplies the clock and the memory. It does not supply the moment.

## Departures and additions

* **Before any run**: the last tick a wire may land on was set one later than first written, so that a period of 639 has its second beat.
* **Two modes were tried before the whole run**: the held-out periods and starting. Nothing in the tool was changed after them. The whole run followed, once.
* **After the run**, the second measure of a round was added to the tool, for lines and rectangles: from the tick the first pulse reaches the far end. It adds one line of output for each shape and changes no other. The amended tool was run on lines, rectangles and the held-out periods; of the lines, only the first three shapes' output was read.
* **The saved outputs are of the frozen run, made by the tool before that addition.** Making them again with the tool as it now stands was stopped by this session's permission check, twice, and was not done another way. So `out-regulator-clock.txt` lacks the added lines; the other modes' code is unchanged since their outputs were made. The whole should be run again with the commands below and compared.
* **Python ran 3 of the 13 samples meant**: 142 clock lines, 65 starts and the 230 regulator runs at height 2. The other ten were stopped by the same check. `out-regulator-recount.txt` holds the three lines as the recount printed them, copied by hand.
* **Prediction 6** says "refused" for two things the tool counts apart: a program the runtime will not build, and a pulse refused in the run.
* **Part 2** has no program in a grid of one site, which has no second port, and no intake run in grids of two sites, which have no free port.

## Limits

* Nothing is proved. That a kept set is closed follows from the rule by the argument given; here it is found in 15,673 cases of one clock and one more wire in grids of at most 6 sites.
* "For ever" and "never" mean the length of a program: 640 ticks, or 64 for the stopping family.
* The self-timed store was searched in one grid of at most 9 sites with one inner wire of delay 1 to 4. Machines of several grids, of two inner wires, or with the returning pulse doubled were not run to a frozen test. Throwaway searches before the freeze found none in bare grids of up to 12 sites.
* The regulator is one design at three sizes. Its intake is closed on 3h ticks of each period, its store forgets when full, and its output wanders over h ticks of the period. It was not tried with the store near full for long, with periods other than 16, 32 and 40, or with two clocks.
* The regulator's model counts an intake pulse at tick T + 3 or before in that period. Pulses were only ever put in on open ticks; what a pulse on a closed tick does was not measured.

## To run again

```
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -o /tmp/regulator experiments/native/regulator.c build/libsg.a -ldl -lpthread
(for m in clock-line clock-rect clock-rule clock-start; do /tmp/regulator $m; done) > experiments/native/out-regulator-clock.txt
for s in "1 1" "1 2" "1 3" "1 4" "1 5" "1 6" "2 1" "2 2" "2 3" "3 1" "3 2" "6 1"; do /tmp/regulator clock-stop $s; done > experiments/native/out-regulator-stop.txt
for s in "1 1" "1 2" "1 3" "1 4" "1 5" "1 6" "2 1" "2 2" "2 3" "3 1" "3 2" "6 1"; do /tmp/regulator gate $s; done > experiments/native/out-regulator-gate.txt
for s in "1 4" "1 5" "1 6" "2 3" "3 2" "2 4" "3 3"; do /tmp/regulator queue $s; done > experiments/native/out-regulator-queue.txt
for s in "4 32" "2 16" "5 40"; do /tmp/regulator regulate $s; done > experiments/native/out-regulator-regulate.txt
for d in "20 clock-line" "10 clock-rect" "1 clock-rule" "1 clock-start" "30 clock-stop 1 4" "120 clock-stop 2 3" "20 gate 1 4" "20 gate 2 3" "10 queue 1 4" "120 queue 2 3" "1 regulate 4 32" "1 regulate 2 16" "1 regulate 5 40"; do
  echo "sample: regulator dump $d"; /tmp/regulator dump $d 2>/dev/null | python3 -B -S experiments/native/regulator.py
done > experiments/native/out-regulator-recount.txt
```

Run under bash, not zsh, so that the shapes split into two words. The whole took 17 seconds on eight cores.

## Completed by the project manager

*Added 23 December 2026 by the project manager, after the agent's report. Nothing above is changed. The tool is as the agent left it; it was rebuilt from source and every mode run again, which the agent's session was not permitted to do.*

* **Outputs are now from the tool as finally written.** `out-regulator-stop.txt`, `-gate.txt`, `-queue.txt` and `-regulate.txt` are the same, byte for byte, as the frozen run's. `out-regulator-clock.txt` differs only by the one added line for each shape.
* **Prediction 3, the amended measure, on every line shape.** Counted from the tick the first pulse reaches the far end, the whole condition repeats every delay times 2 to the m ticks in 5,034 of 5,034 cases long enough to show it twice, over all nine line shapes. As frozen, counted from tick 0, it is 4,184 of 5,034: prediction 3 failed as written and holds as amended.
* **Prediction 17, Python, all 13 samples.** 3,418 of 3,418 programs the same. `out-regulator-recount.txt` is now the tool's own output, not a copy by hand.
