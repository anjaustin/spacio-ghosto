# Reading the exhaust only where a gate can act

**Design, predictions and decision rules, written 23 December 2026 before the tool was changed or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The adder](adder.md) reads its whole exhaust by reading every site on every tick: 199,584 site-ticks a case at 21 bits and stride 12. That is why the exhaust costs time that grows with the square of the width, and 4.79 million bytes of taps. Its footprint, measured after the fact, found that 12,800 drawn cases at each width put a pulse on only 75 site-ticks a bit between them, 1,575 at 21 bits.

That count came from drawn cases. Nothing yet says where a pulse *can* be, and nothing has been checked by reading only there.

## What is built

**The places.** A gate file run alone has four cases. The places of a gate are the ticks and sites where its file, alone, has a pulse on any of the four, moved to where the gate sits in the whole. The places of the whole are the places of its gates. They come from the files and the list of gates, and from no run of the whole.

Three gates of each full adder never see one of their four cases (both inputs of an OR are never 1 together here). So the places may be more than the 75 a bit that drawn cases used.

**The sparse reading.** The whole is run with a tap at each place and nowhere else. What is read is whether a pulse is there. The reference is assembled as before from the files' own runs: for each gate, the places its file has a pulse on the case the gate is given. The sum is read from the taps at the places where the sum's gates answer; if one of those is not a place the reading cannot give the sum, and that is reported as a failure of the design.

The sparse reading is weaker in kind than the whole exhaust. The whole exhaust is every exit, with its direction. The sparse reading is the presence of a pulse at the places, and says nothing of anywhere else.

The final switches come back from the same call at no extra reading, as they always have. They are counted separately.

## What is measured

**The places.** At every width and both strides: how many; whether every site-tick with a pulse in 12,800 drawn cases is a place; how many places no drawn case used; whether every tap of the sum is a place.

**Soundness.** The same cases as the adder: every case for w = 1 to 8, 100,000 drawn and eight named for w = 9 to 21, both strides. For every case, from a run that reads only the places: the sum against a + b + carry in; the reading against the one assembled from the files; every switch ending as it started. NEON and scalar. On 12,800 drawn cases at each width and stride, the reading of a sparse run against the same places of a run that reads everything.

**A reference that is wrong on purpose.** The two inputs of every gate swapped in the reference: the match must collapse.

**Faults, in pairs.** The same changes as the adder, from the same generator and the same shards, so the same changes one for one: every change on every case at 1 and 2 bits at stride 12; 200,000 drawn, each on 128 drawn cases, at 4, 8, 16 and 21 bits at both strides. Each changed whole is run once reading everything, and judged twice: by the whole exhaust as before, and by the reading at the places alone. The columns for the whole exhaust must come out as they did in the adder, number for number; if they do not, the comparison is void. Counted for each reading:

* changes with a wrong sum on some case whose reading is untouched, and such cases;
* changes with a wrong switch, the right sum and the reading untouched on some case, and such cases;
* changes whose reading differs on some case.

And across the two:

* **missed**: changes with no failed run whose whole exhaust differs on some case and whose sparse reading differs on none;
* of the missed, those with a wrong sum or a wrong final switch on some case;
* of the missed, those with the sum and the final switches right on every case: a change in what the whole did that leaves the answer, the switches and the sparse reading alone.

One shard of the drawn changes at 8 bits stride 12 and at 21 bits stride 4, and one of the exhaustive changes at 1 bit, repeated on scalar.

**Cost.** At every width and both strides, in one session: time a case for the answer alone, for the sparse reading, for the whole exhaust, for the sparse checker to assemble its reference and compare, and for the whole checker. Medians of nine, three runs, NEON and scalar. Bytes of taps. Peak memory of a process that checks 21 bits by the sparse reading, against the 20.1 million bytes measured for the whole exhaust.

**A third witness.** The Python program that shares no code with the tool rebuilds the whole from the tool's text and runs it in the research simulator: every case for w = 1 to 3, 64 cases at w = 8 and 8 at w = 21, both strides. For each case the site-ticks with a pulse in the simulator must be exactly the places the tool's sparse run read a pulse at: none missing, and none outside the places.

## Predictions

1. **The places are a fixed number a bit**, the same at both strides, at least 75 and fewer than 120. Every site-tick with a pulse in the drawn cases is a place. Every tap of the sum is a place. *Firm.*
2. **The sparse reading is sound.** Every case run has the right sum, the assembled reading and its starting switches, at every width and both strides; NEON and scalar agree; a sparse run reads what a full run has at the same places. *Firm.*
3. **The wrong reference collapses**: fewer than half the cases match. *Firm.*
4. **No change gives a wrong sum on a case whose sparse reading is untouched.** *Firm, and nearly by construction:* the taps of the sum are among the places, so a wrong sum is a different reading unless the reference itself is wrong. It is a check of the construction more than a finding.
5. **The sparse reading lets through more wrong switches.** Changes with a wrong switch, the right sum and the reading untouched on some case are at least ten times as many under the sparse reading as under the whole exhaust (15 and 30) at 1 and 2 bits. *Tentative.*
6. **Some changes are missed, and most of the missed leave a wrong switch.** At 1 and 2 bits, missed changes exist; more than half of them have a wrong sum or switch on some case; those that leave sum and switches right on every case exist and are fewer than 1% of the changes that run. *Tentative.*
7. **The sparse reading costs time in a straight line.** A case at 20 bits costs between 1.7 and 2.5 times a case at 10, at both strides; at 21 bits and stride 12 a case costs under twice the answer alone and under a fifth of the whole exhaust. *Firm.*
8. **The sparse checker is in a straight line too**: 20 bits between 1.7 and 2.5 times 10 bits, and under 1,000 ns a case at 21 bits, stride 12. *Tentative.*
9. **Memory falls.** Taps are 24 bytes a place. A process checking 21 bits by the sparse reading peaks under 4 million bytes. *Tentative.*
10. **Python agrees** on every case it runs. *Firm.*

## What would change the conclusion

* A site-tick with a pulse that is not a place, on any case of the unchanged whole: the places are not where a gate can act, and the design is wrong.
* A wrong sum under an untouched sparse reading: prediction 4 fails and the sparse reading does not carry the answer.
* The whole-exhaust columns differing from the adder's: the pairing is broken and the fault comparison is void until it is mended.
* Missed changes with a wrong sum: the sparse reading is not a substitute for the whole exhaust even for the answer.
* If prediction 5 or 6 comes out the other way, the sparse reading loses less than expected, and that is reported as it is.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `5a2206b4203e2b8c7b6e98434d82f52a9e6a7eee8e69337e49cf8e98c70c44d1`.*

**Controls.** The tool with its new modes gives, byte for byte, the `sound`, `dump` and `faults` output of the tool that ran the adder. In the paired sweep the eleven whole-exhaust columns equal the adder's for every kind of change in all ten sweeps, so the pairing holds. NEON and scalar agree on every places and soundness line (84 of 84), and on the three repeated fault shards.

| | Prediction | Result |
|---|---|---|
| 1 | A fixed number of places a bit, 75 to 119; every pulse at a place; every sum tap a place | **Held.** 78 a bit at every width and both strides. 0 pulses outside the places in 12,800 drawn cases at each of 42 wholes. 3 places a bit unused by any drawn case. |
| 2 | The sparse reading is sound | **Held.** 1,474,864 cases at each stride, every one with the right sum, the assembled reading and its starting switches; none failed. A sparse run read what a full run had at the places on 12,800 of 12,800 cases at every whole. |
| 3 | The wrong reference collapses | **Held.** 1 case of 512 matches. |
| 4 | No wrong sum under an untouched sparse reading | **Held.** 0 in every sweep. |
| 5 | At least ten times as many wrong switches get through | **Held, by far more.** 36,216 changes against 15 at 1 bit; 237,699 against 30 at 2 bits. |
| 6 | Missed changes exist; most leave a wrong switch; a few leave everything right | **Failed in its last part.** Missed changes exist (31,920 at 1 bit, 209,416 at 2). Every one leaves a wrong final switch on some case, and none a wrong sum. None leaves sum and switches right: 0, where some were predicted. |
| 7 | Sparse reading in a straight line; under twice the answer; under a fifth of the exhaust | **Held.** 20 bits costs 2.03 times 10 bits at stride 12 and 2.00 at stride 4. At 21 bits, stride 12: 349.6 ns against 319.9 for the answer alone (1.09 times) and 5,634.0 for the whole exhaust (6.2%). |
| 8 | Sparse checker in a straight line, under 1,000 ns | **Held.** 2.02 and 1.96 times; 618.0 ns at 21 bits, stride 12. |
| 9 | 24 bytes a place; a process under 4 million bytes | **Held on one measure, not the other.** Taps are 39,312 bytes at 21 bits against 4,790,016. Peak memory footprint 3,555,688 bytes against 20,824,424; most memory resident 4,079,616 against 21,348,352, which is over 4 million. |
| 10 | Python agrees | **Held.** 480 of 480 cases: the simulator's pulses are exactly the places the tool read a pulse at, and none is outside the places. |

## The places

78 a bit: 1,638 at 21 bits, of 199,584 site-ticks at stride 12 (0.82%) and 69,552 at stride 4 (2.36%). They come from four files and the list of gates. Three a bit are never used: they belong to the case of an OR that this adder never gives it.

## Faults, judged both ways

| | Changes that run | Wrong sum on some case | **Whole exhaust:** wrong sum unseen | wrong switch unseen, changes | exhaust differs | **Places alone:** wrong sum unseen | wrong switch unseen, changes | such cases | reading differs | Missed by the places | of them, with a wrong switch | with a wrong sum | with all right | Cases only the whole exhaust sees |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Every change, 1 bit, 8 cases | 398,655 | 29,935 | 0 | 15 | 87,915 | 0 | 36,216 | 115,011 | 56,004 | 31,920 | 31,920 | 0 | 0 | 0 |
| Every change, 2 bits, 32 cases | 3,525,903 | 188,080 | 0 | 30 | 552,695 | 0 | 237,699 | 2,931,486 | 343,297 | 209,416 | 209,416 | 0 | 0 | 0 |
| Drawn, 4 bits, stride 12 | 154,382 | 58,759 | 0 | 4 | 138,801 | 0 | 32,578 | 3,700,314 | 111,392 | 27,411 | 27,411 | 0 | 0 | 0 |
| Drawn, 8 bits, stride 12 | 154,887 | 57,932 | 0 | 0 | 138,806 | 0 | 33,213 | 3,814,693 | 110,559 | 28,247 | 28,247 | 0 | 0 | 0 |
| Drawn, 16 bits, stride 12 | 155,687 | 58,201 | 0 | 1 | 139,433 | 0 | 33,067 | 3,819,536 | 111,187 | 28,247 | 28,247 | 0 | 0 | 0 |
| Drawn, 21 bits, stride 12 | 155,255 | 57,837 | 0 | 0 | 138,766 | 0 | 33,030 | 3,823,358 | 110,461 | 28,305 | 28,305 | 0 | 0 | 0 |
| Drawn, 4 bits, stride 4 | 148,615 | 55,050 | 0 | 1 | 134,443 | 0 | 32,269 | 3,634,182 | 106,633 | 27,811 | 27,811 | 0 | 0 | 0 |
| Drawn, 8 bits, stride 4 | 151,191 | 56,645 | 0 | 1 | 136,370 | 0 | 32,477 | 3,699,239 | 108,474 | 27,896 | 27,896 | 0 | 0 | 0 |
| Drawn, 16 bits, stride 4 | 153,539 | 56,941 | 0 | 2 | 137,767 | 0 | 33,452 | 3,834,845 | 109,118 | 28,650 | 28,650 | 0 | 0 | 0 |
| Drawn, 21 bits, stride 4 | 153,568 | 56,502 | 0 | 1 | 137,687 | 0 | 33,158 | 3,817,306 | 109,232 | 28,455 | 28,455 | 0 | 0 | 0 |

"Unseen" is on a case whose reading is untouched. The last column was added after the run and is not part of the frozen design: the cases, of an unfailed run, where the whole exhaust differs from the reference and the sum, the final switches and the reading at the places are all as the reference. The other columns of that second run equal the first run's, number for number.

* **No wrong sum is unseen by the places**, as by the whole exhaust.
* **The places alone miss part of what the whole exhaust catches**: 36% at 1 bit, where the reading differs for 56,004 changes and the exhaust for 87,915; 38% at 2 bits; about a fifth of the drawn changes (28,305 of 138,766 at 21 bits, stride 12). The missed are added pulses and added links, and only those: 222,488 add-pulse, 243,870 add-link over all ten sweeps, and none of any other kind. A pulse put where no gate acts is not at a place.
* **Every missed change leaves a wrong final switch.** A pulse flips the switch it visits, so a stray one cannot pass through and leave nothing behind.
* **So the places and the final switches together saw everything the whole exhaust saw.** In all ten sweeps there is no case where only the whole exhaust differs: 0 cases. And the final switches catch the 15 and 30 changes at 1 and 2 bits that the whole exhaust lets through with a wrong switch.

## Cost

NEON, ns a case, the median of three runs of medians of nine. The widest spread on any figure is 15.8%.

| Width | Places | Site-ticks, stride 12 | Taps, places | Taps, whole exhaust | Answer alone | Places, stride 12 | Whole exhaust, stride 12 | Checker, places | Checker, whole | Places, stride 4 | Whole exhaust, stride 4 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 78 | 864 | 1,872 | 20,736 | 21.5 | 22.7 | 38.3 | 32.0 | 37.1 | 22.3 | 29.3 |
| 4 | 312 | 8,640 | 7,488 | 207,360 | 60.5 | 65.6 | 260.9 | 114.5 | 178.5 | 62.9 | 131.6 |
| 8 | 624 | 31,104 | 14,976 | 746,496 | 115.6 | 123.8 | 882.0 | 223.1 | 447.3 | 118.8 | 391.8 |
| 16 | 1,248 | 117,504 | 29,952 | 2,820,096 | 244.1 | 266.4 | 4048.4 | 469.5 | 1298.8 | 241.0 | 1341.4 |
| 21 | 1,638 | 199,584 | 39,312 | 4,790,016 | 319.9 | 349.6 | 5634.0 | 618.0 | 2041.4 | 317.6 | 2098.8 |

* **Reading the places costs 9% more than the answer alone** at 21 bits, where reading the whole exhaust costs 17.6 times the answer.
* **Reading and checking a case is 967.6 ns by the places** (349.6 + 618.0) against 7,675.4 by the whole exhaust (5,634.0 + 2,041.4) at 21 bits, stride 12: 7.9 times less.
* **Both are a straight line in the width.** The whole exhaust at 20 bits costs 4.00 times 10 bits; the places 2.03.
* **The stride no longer matters to the reading**: 349.6 ns at stride 12 and 317.6 at stride 4, where the whole exhaust is 5,634.0 and 2,098.8.
* On scalar the places cost 8,473.1 ns at 21 bits, stride 12, against 77,561.3 for the whole exhaust; the checker is the same code on both.

## What this shows

* **Where a gate can have a pulse is known from its file**, and in a sound whole no pulse is anywhere else: 0 outside in every case run, by the tool and by Python.
* **Reading only there is sound and costs about what the answer costs.** The quadratic cost of the exhaust was the cost of reading where nothing happens.
* **The reading at the places is weaker than the whole exhaust by itself**: it cannot see a pulse that is somewhere no gate acts.
* **With the final switches, which the call returns anyway, it lost nothing here.** Every case the whole exhaust saw, the sum, the switches or the places saw too.

## Limits

* What is read at the places is the presence of a pulse, not an exit with its direction. It is a different witness from the exhaust of the earlier experiments, and their results do not carry to it without being run again.
* "Lost nothing" is of the changes and cases run: every one-element change on every case at 1 and 2 bits, and 200,000 drawn changes on 128 drawn cases each at four widths and two strides. It is not a proof, and the count that shows it was added after the run.
* The final switches are a check only for a checker that knows the starting switches, as before.
* One wrong element. No pairs, no second operation, no memory in the whole. A whole with a memory starts from switches the checker may not know, which is where [the red team](join_redteam.md) found the gap.
* The places are those of this adder's four files. A file with more cases, or a whole with a loop, was not tried.
* One machine. The comparison with the files is the tool's own; Python covers what the whole does on 480 cases.
