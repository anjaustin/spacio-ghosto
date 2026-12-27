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
