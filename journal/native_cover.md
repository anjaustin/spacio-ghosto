# Covering a space that keeps being rearranged

**Design, predictions and decision rules, written before the tool was written or anything in the test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

The switches spread visits evenly over all there is. That lost them [the network](native_network.md), where a packet wants one place, and won them, narrowly, [the picture](native_four.md) of a space that changes. Here going everywhere is itself the job: one walker, a patrol or a cleaner, that is to leave no spot alone for long. Nothing of this has been run before. As in the last grid test a cell has four ways and two bits, which is not this machine's cell, and the library has none of it.

## The job

A square of n cells a side, 16, 32 or 64, about 1 in 5 of them walls. The open cells always hang together. The walker steps to an open neighbour each step. After every S steps, 1, 16 or 256, or never, one cell turns from wall to open or back; not the one the walker is on, and not one that would cut the space in two. 100 n^2 steps, 20 layouts a setting.

The **age** of an open cell is the steps since the walker was there, or since it opened if that is later. Measured:

* **Worst age**: that of the oldest cell, looked at every n steps in the second half of the run, mean of all looks.
* **First cover**: the steps until every cell then open has been visited at some time. A run that never gets there counts as its full length.

Both are given over the mean number of open cells, so that 1 would be a tour with no step wasted.

## The methods

| | Sees | Keeps in a cell |
|---|---|---|
| **Switches** | its own cell | which way it went last, 2 bits; it takes the next way that is open |
| **Random** | nothing | nothing |
| **Oldest** | its neighbours | the time of the last visit; goes to the neighbour visited longest ago |
| **Fewest** | its neighbours | the number of visits; goes to the neighbour with the fewest |
| **Mark 2** | its neighbours | the time of the last visit in 2 bits: the count of periods of n^2 steps, modulo 4; goes to the oldest |
| **Mark 4** | its neighbours | the same in 4 bits, with periods of n^2 / 4 |
| **Nearest** | the whole map | whether it was visited in this round; goes the shortest way to the nearest that was not. A round ends when there is none |
| **Worth** | the whole map | the time of the last visit; picks the cell with the most age for each step to it, goes there, picks again |

Ties are drawn. All see which of their own ways are open.

## Predictions

1. The switches take at most half the steps of random to the first cover in every setting. *Weak.*
2. Their worst age is at most half that of random in every setting. *Weak.*
3. Oldest has a lower worst age than the switches in every setting. *Weak.*
4. Mark 2 has a higher worst age than the switches in every setting. *Weak.*
5. Nearest has a lower worst age than the switches in every setting. *Firm.*
6. At 64 the worst age of the switches is higher with S = 1 than with walls that never move. *Weak.*

## Decision rules

* **Against the local ones** (random, oldest, fewest, both marks): the switches have a use where their worst age, or their first cover, is at least 10 in 100 below the best of them.
* **For memory**: they have one where neither measure is more than 10 in 100 above the best local method of any memory, and in one of the two they are at least 10 in 100 below mark 2 and random, which need no more bits.
* **Against the map** (nearest, worth): the same as the first rule, reported apart. A walker with a map and the time to plan would use it.
* If none holds anywhere, the first line of the results says that ordinary methods do the job as well or better, and the use is struck off.

## Results

*Run 26 December 2026. The text above is as committed in `6a64846`: SHA-256 `d7d769ef413a02ecd9118e4a916031fbea752bd3ce2db145505926ad1f964f21` over its first 3,781 bytes.*

**Ordinary methods do the job better in every setting, and the use is struck off.** None of the three rules holds anywhere. Against the best local method the worst age of the switches is 1.1 to 17.4 times as high, and their first cover takes 4.1 to 23.8 times as long. Going to the neighbour visited longest ago is the local method to use.

| | Prediction | Result |
|---|---|---|
| 1 | First cover in at most half the steps of random | **Failed** in 12 of 12. 0.60 to 2.18 times as many. |
| 2 | Worst age at most half that of random | **Failed** in 7 of 12, all with 16 or 32 cells and quick changes, or with 64. In 4 of them it is above random's. |
| 3 | Oldest has a lower worst age | **Held.** 12 of 12. |
| 4 | Mark 2 has a higher worst age | **Failed** in 9 of 12: with the same two bits a mark of the time does better. The switches are ahead of it at 16 with S = 256 and never, and at 32 with never. |
| 5 | Nearest has a lower worst age | **Held.** 12 of 12. |
| 6 | At 64 the switches are worse with S = 1 than with still walls | **Failed**: 14.4 against 58.6. |

Worst age, over the mean number of open cells:

| n | S | Switches | Random | Oldest | Fewest | Mark 2 | Mark 4 | Nearest | Worth |
|---|---|---|---|---|---|---|---|---|---|
| 16 | 1 | 6.8 | 8.2 | 2.8 | 4.1 | 4.4 | 3.2 | 2.2 | 1.8 |
| 16 | 16 | 10.4 | 24.1 | 3.0 | 12.5 | 7.2 | 4.1 | 1.9 | 2.0 |
| 16 | 256 | 5.0 | 32.1 | 2.7 | 25.8 | 7.6 | 4.2 | 1.8 | 2.0 |
| 16 | never | 2.9 | 35.0 | 2.6 | 16.4 | 8.1 | 4.0 | 1.9 | 1.5 |
| 32 | 1 | 10.1 | 10.5 | 3.7 | 5.3 | 6.3 | 4.8 | 2.6 | 2.2 |
| 32 | 16 | 35.1 | 34.7 | 4.1 | 17.8 | 11.1 | 6.5 | 2.1 | 2.5 |
| 32 | 256 | 14.9 | 49.2 | 3.8 | 35.5 | 13.0 | 7.2 | 1.9 | 2.5 |
| 32 | never | 11.4 | 47.9 | 3.7 | 24.6 | 13.3 | 7.3 | 1.9 | 2.4 |
| 64 | 1 | 14.4 | 13.4 | 4.6 | 6.4 | 8.3 | 6.6 | 2.8 | 2.6 |
| 64 | 16 | 92.6 | 49.3 | 5.3 | 22.7 | 15.2 | 9.5 | 2.2 | 2.9 |
| 64 | 256 | 76.5 | 65.0 | 4.8 | 41.8 | 19.5 | 10.1 | 1.9 | 2.9 |
| 64 | never | 58.6 | 73.2 | 4.9 | 34.8 | 18.5 | 11.1 | 2.0 | 2.9 |

First cover, over the same; a star marks settings where some of the 20 runs never got there and count as their full length:

| n | S | Switches | Random | Oldest | Fewest | Mark 2 | Mark 4 | Nearest | Worth |
|---|---|---|---|---|---|---|---|---|---|
| 16 | 1 | 35.4 | 23.4 | 4.9 | 5.4 | 8.2 | 6.5 | 2.0 | 5.4 |
| 16 | 16 | 37.2 | 44.0 | 5.5 | 10.9 | 13.7 | 8.3 | 1.5 | 10.6 |
| 16 | 256 | 26.4 | 44.2 | 3.6 | 3.4 | 8.2 | 4.9 | 1.4 | 2.4 |
| 16 | never | 25.7 | 38.0 | 3.6 | 2.9 | 8.7 | 4.3 | 1.3 | 2.3 |
| 32 | 1 | 88.1 | 40.4 | 6.7 | 7.5 | 14.9 | 9.7 | 2.3 | 6.9 |
| 32 | 16 | 87.6 | 66.3 | 16.5 | 26.5 | 29.9 | 22.5 | 1.5 | 22.1 |
| 32 | 256 | 68.0 | 114.0\* | 5.7 | 5.0 | 25.7 | 8.8 | 1.4 | 5.3 |
| 32 | never | 63.1 | 42.4 | 4.2 | 3.9 | 14.8 | 7.6 | 1.4 | 2.7 |
| 64 | 1 | 124.2\* | 60.3 | 9.2 | 10.7 | 19.7 | 13.7 | 2.5 | 9.0 |
| 64 | 16 | 124.0\* | 91.6\* | 30.2 | 40.0 | 45.3 | 37.0 | 1.7 | 33.3 |
| 64 | 256 | 124.2\* | 124.8\* | 27.5 | 123.3\* | 107.6\* | 82.2\* | 1.4 | 71.3 |
| 64 | never | 99.9\* | 74.4\* | 5.3 | 4.2 | 19.1 | 9.6 | 1.3 | 3.5 |

## What it says

* **Even counts are not short waits.** The switches keep the number of visits close to what it should be over a long time. A patrol asks when a cell was last seen, and the switch does not hold that.
* **They need the space to stand still.** At 16 with walls that never move their worst age is 2.9, close to the 2.6 of oldest. With a wall moving every 16 steps it is 10.4 against 3.0.
* **The same two bits are better spent on the time.** So it is not a matter of memory.
* This was put forward as the better match after the network. That was wrong.

## Limits

* With S = 1 cells open again so often that their age starts over many times, which holds all ages down. This is why prediction 6 came out as it did, as far as can be told from here; it was not tried apart.
* One walker, one share of walls, open cells drawn at random and not rooms and passages.
* Steps are counted and not computing time. Nearest and worth look over the whole map, the first of them at every step.

Tools: [cover.c](../experiments/native/cover.c); [cover.py](../experiments/native/cover.py), whose `check` follows every step of 144 small runs, 18 for each method: 144 good. Output: [out-cover.txt](../experiments/native/out-cover.txt).
