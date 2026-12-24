# A contract for the share: safe whatever comes, for a part that feeds itself

**Design and predictions, written 24 December 2026 before the tool was changed or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The net tool, ironed out](native_work.md) left the share and the governor with the weaker of its two answers: laid out by running, safe from their start and with their inputs only. The stronger answer needs to know that a part's own wires are safe, and only the counter had that, from a contract the tool measures when it reads one.

## What is built

**The share is given a contract.** When the tool reads `share NAME P Q` it runs the share alone, on a clock, one pulse at a time from each of the 2Q states it passes through after its warm-up. If nothing is refused, no two pulses meet, every pulse is over within 63 ticks and the switches come back after 2Q pulses, the share is under contract: the tool then knows the longest a pulse takes and, for each of its sites, the ticks after a pulse on which it can be active. In a net it is treated as the counter is: pulses go in only at `NAME.in`, further apart than the longest a pulse takes, and `NAME.out` could be active only on its measured ticks. If the measurement fails the share is still built, without a contract, as before.

The spacing the tool chooses for a share's input is left at 4T + 6, as it was.

**The governor is not given one.** Its use is to take pulses faster than it lets them out, so pulses arrive while earlier ones are still going round, and [its own journal](native_governor.md) found streams that are refused. There is no contract of this kind to measure. This is put to the test instead of assumed.

## What is measured

* **D again.** The 2,082 share nets of native_work.md.
* **Shares shaken.** For every P in Q with Q from 2 to 32: the share feeding a counter to 3, its input a `maybe` of 2Q pulses, run 5 more times shaken.
* **Governors shaken.** H from 1 to 5, the two periods of native_work.md, the intake a `maybe` of 2^H - 1 pulses up to 10 at one every 2 ticks, run 20 more times shaken.
* **Everything else again.** Every other output of native_work.md and native_net.md by the changed tool.

## Predictions

1. **Every share with Q from 2 to 64 gets a contract.** *Tentative.* The even rule was argued to keep its pulses apart; that has not been measured on a clock from every state.
2. **All 2,082 nets of D then get the first kind of timetable, with every count as before.** *Firm if 1 holds.*
3. **No shaken run of a share is refused or has a meeting**, 496 nets by 5. *Firm if 1 holds.*
4. **Some shaken runs of the governor are refused or have a meeting.** *Tentative.* How many is not predicted. If none is, that is worth knowing too, and is not a contract.
5. **Every other earlier output is the same, byte for byte**; in D's lines only the kind of timetable and the numbers of tries, runs and links change. *Firm.*
6. **The runtime agrees with the tool on every program.** *Firm.*

## Results

*Run 24 December 2026. The text above is as frozen: SHA-256 `8825c30f122154810d61b1171671855c70b78f50d2bbd9ac38eb055173e37df7`.*

| | Prediction | Result |
|---|---|---|
| 1 | Every share with Q from 2 to 64 gets a contract | **Held.** 2,016 of 2,016, and the 66 feeding a counter. |
| 2 | All 2,082 nets of D then get the first kind of timetable, every count as before | **Failed as built first; held after one change.** First run: 2,056 of 2,082. Every share alone got it; 26 of the 66 feeding a counter did not. After the change below: 2,082 of 2,082. Every count is as before in both runs. |
| 3 | No shaken run of a share is refused or has a meeting | **Held, on fewer nets than meant at first.** First run: 195 of the 496 nets got the first kind, and their 975 shaken runs had nothing refused. After the change: 496 of 496, 2,480 runs, 56,038 pulses, refused 0, meeting 0. |
| 4 | Some shaken runs of the governor are refused or have a meeting | **Failed.** 200 runs: none. And none in 5,000 more, added after. |
| 5 | Every other earlier output is the same, byte for byte | **Held but for one line, and that line is an earlier mistake of mine.** The counters, chains, counters started near the top, 20,000 nets and Python recount of native_net.md; parts A, B, E, F and G, the chains and the 20,000 shaken nets of native_work.md: all the same. D's lines differ only where predicted. The one line: see the correction below. |
| 6 | The runtime agrees with the tool on every program | **Held.** Every run above, scalar and NEON. |

## What changed after the first run

A share's output comes a different number of ticks after the pulse that caused it, depending on what the share holds. The check allows for every tick it could come on. Feeding a counter, two of those ticks were closer together than the counter takes pulses, and the check called that a clash, though for any one pulse only one of them happens.

The contract now also measures, for each site, whether any single pulse ever makes it active twice. Where it never does, two ticks at which one wire could deliver for one and the same pulse are taken as one delivery or the other, not both. Two deliveries for different pulses are still held apart as before. That is the whole change, and with it every share feeding a counter gets the first kind of timetable. It was made after seeing the first run, so the first run's numbers are the ones that test the design as frozen: they are in `out-contract-first.txt`.

## What this gives

    share s 3 10
    counter c 3
    wire s.out -> c.in
    maybe s.in at 0 times 20

    Timetable found without running it, in 8 tries: safe whatever the switches hold and whichever of the maybe pulses come.
      s: share, 3 of every 10, 22 ticks between pulses, under contract. 20 pulses in, 6 out.

Counters and shares can now be wired to each other and to bare grids, fed pulses that may or may not come, and the layout holds for all of it without being run. The price shows in the links: the 2,082 nets need 2,346,012 against 948,848 when laid out by running, since a link is written for every tick a pulse could come on and not only those it did.

## The governor

No contract was built for it, and the prediction that shaking would break it was wrong: with its intake on even ticks from tick 0 and no more pulses than it holds, 5,200 runs with a drawn half of the pulses left out were all clean. That is evidence about this one kind of stream. It is not a contract: the tool still lays a governor out by running it and says so, and the streams its own journal saw refused, a pulse reaching the gate as a lap comes home, are not among these.

## A correction to native_work.md

That journal's prediction 10 said every earlier output was the same byte for byte, and I marked it held. The examples were compared before its default length of a run was changed and not again after. With the tool as committed, one line of `out-net-examples.txt` differs: `chain.net` has its last input at tick 600, so the run is now 1,240 ticks in 2 programs where it was 640 in one. Its counts are the same. The other outputs were compared again after the change and were the same then, and are now.

## Departures and additions

* The change above, after the first run.
* 5,000 more shaken governor runs, after the first 200 showed none refused.
* `net --line` now says of a share whether it is under contract.
* `out-work-listed.txt` and `out-work-examples.txt` are native_work.md's record and are left as they were; the share lines the tool now gives are in `out-contract-shares.txt` and `out-contract-examples.txt`.

## Limits

* The contract is measured from the 2Q states a share passes through from its start. A share whose switches were set some other way is outside it; the tool gives no way to do that.
* A share's pulses must be further apart than the longest one takes, at most 62 ticks. That is its rate.
* The governor has no contract, and what would give it one is not known.
* Measured, not proved.

## Correction, 24 December 2026

What this entry says of the governor's shaken runs is weaker than it reads, and its fourth prediction was marked failed on runs that did not find the one choice that is refused. See [the governor's interface as its contract](native_interface.md#a-correction-to-native_contractmd).

"5,200 runs with a drawn half of the pulses left out were all clean" is true only in that none was refused. Those nets were laid out by running, so they had links only on the ticks their wires fired with every pulse coming. With pulses left out the governor's own wires fire on other ticks and are not delivered. Measured in the later entry on the same ten nets: of 5,000 such runs, none refused, 1,578 in which the governor's outputs were not on the ticks its interface gives.

And there is a choice the runtime refuses, which those runs never drew: at (4, 18), the first and the last of the ten pulses alone. The later entry's tool finds it without running the net, and the runtime refuses that net of two pulses on tick 22.

The line in Limits, "The governor has no contract, and what would give it one is not known", is answered there: its interface is its contract.
