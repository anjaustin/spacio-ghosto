# Splitting live traffic: switches against weighted round-robin

**Design, predictions and decision rules, written 26 December 2026 before the tools were written or anything in the test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[Working out odds by counting](native_odds.md) ended with two uses that might be left for this machine: hardware, and a stream that is there anyway and has to be split. This tests the second in software, against what is used now. If the switches do no better than weighted round-robin, there is no reason to use them for it.

## Exploration, declared

It earns no credit as a result. In a throwaway program request number k found its exit from a column of 16 switches from k alone, by the number of ones at the low end of k: right in 1,000,000 of 1,000,000. With one shared counter it took 1.9 ns a request on one thread and 25 to 28 ns over all on eight.

## The methods

A destination i has a whole weight w; q is the sum.

* **Column.** Exit e of a column of m switches takes 1 in 2^(e+1), and the last exit the 1 in 2^m left over. Every exit is given to one destination. So q = 2^m, and only weights whose binary digits do not clash, but for one spare unit, can be had. Request k leaves by the exit its number gives.
* **Tree.** A binary tree of the same switches with 2^m leaves, the least 2^m not under q. The first w1 leaves are the first destination's, and so on; a request at a leaf nobody has goes in again. Any weights. It is the same switch, but not a grid of this machine.
* **Round-robin.** Smooth weighted round-robin, as nginx does it: every destination gains its weight, the one that has most is taken, ties to the first, and pays q.
* **Random.** Each request drawn by weight.

All but random repeat after q requests, so each can be a table of q places.

## What is measured

**A. Evenness**, in Python, one request at a time. 200 drawn lists a column can have (m from 3 to 7; 2 to 8 destinations, no more than m + 1) and 200 drawn lists of any weights (2 to 8 destinations, weights 1 to 16). The **unevenness** of a list is the most that any destination's count, in any run of consecutive requests of any length, is off its share. For random, the same over the first 100,000 requests.

**B. Waiting.** For every list, 200,000 requests at random times (exponential gaps), each destination serving one at a time in a fixed time in inverse proportion to its weight, nine tenths busy. The mean wait, in units of the mean gap; the same arrival times for every method.

**C. Speed**, in C, on 1, 2, 4 and 8 threads of an Apple M4, 2^22 requests a thread, each by a call that is not inlined. Weights 8, 4, 2, 1, 1. Median of nine; time over all requests of all threads.

| | Number | Choice |
|---|---|---|
| C1 | shared counter | column, from the number |
| C2 | blocks of 64 for each thread | column, from the number |
| C3 | shared counter | table of the round-robin |
| C4 | blocks of 64 | table of the round-robin |
| C5 | none | round-robin worked out live, under a lock |
| C6 | none | random, a generator for each thread |

Every total of C1 to C5 is checked: each destination has its exact share when the requests are a multiple of q.

**D. What blocks cost.** 8 workers with blocks of 64, the next request each time to a drawn worker, 100,000 requests, on every list of part A. The unevenness from the start: the most any destination's count is off its share after any number of requests.

## Predictions

1. Column, tree and round-robin give every destination exactly w in every q. *Firm.*
2. Random is at least 20 times as uneven as each of them in every list. *Weak.*
3. Round-robin is no more uneven than the column in at least 90 in 100 lists, and than the tree in at least 90 in 100. *Weak.*
4. Waiting: each of the three beats random in every list. *Weak.* Column and tree are within 5 in 100 of round-robin in at least 90 in 100 lists. *Weak.*
5. C1 and C3 are within 20 in 100 of each other on one thread, and C2 and C4 on every number of threads. *Weak.*
6. C1 and C3 are slower over all on eight threads than on one. *Firm.*
7. C2 and C4 are at least 3 times as fast over all on eight threads as on one. *Weak.*
8. C5 is slower than C2 and C4 on every number of threads. *Firm.*
9. D: never over 9 times the unevenness of the list. *Firm*: what has been sent is all the blocks up to some number, less a piece of at most 8.

## Decision rules

* The switches have a use here only if the column or the tree is less uneven than round-robin in more than half its lists, or waits less in more than half by over 5 in 100, or C2 is faster than C4 by more than 10 in 100 on eight threads.
* If none of those holds, the first line of the results says that weighted round-robin does the job as well or better, and the use is struck off.
* If only the speed rule holds, the claim is about a formula in place of a table, for the weights a column can have.

## Results

*Run 26 December 2026 on an Apple M4. The text above is as committed in `918cd40`: SHA-256 `961065462b9f61c77bdf9abc563eaae709ebd6ff4e6770c002ca4c66c4fcec51` over its first 4,974 bytes.*

**Weighted round-robin does the job as well or better, and the use is struck off.** None of the three rules above holds: the column is less uneven in 53 of 200 lists and the tree in none, neither waits less by over 5 in 100 in any list, and the formula is not faster than the table.

| | Prediction | Result |
|---|---|---|
| 1 | The three are exact | **Held.** 400 of 400 lists. |
| 2 | Random at least 20 times as uneven | **Held.** 52 times at the least. |
| 3 | Round-robin no more uneven in 90 of 100 lists | **Failed for the column, held for the tree.** Column: 147 of 200, that is 73 in 100. Tree: 200 of 200. |
| 4 | All three wait less than random; column and tree within 5 in 100 of round-robin in 90 of 100 | **First half held**, 400 of 400. **Second held for the column**, 194 of 200, **and failed for the tree**, 56 of 200: the tree waits longer in the other 144. |
| 5 | Formula and table within 20 in 100 | **Held** in the run kept. In a second run C2 was 21 in 100 slower than C4 on one thread and took 1.9 times as long on two. |
| 6 | One shared counter is slower over all on eight threads | **Held.** 2.0 to 33.5 ns, and 1.9 to 27.0. |
| 7 | Blocks at least 3 times as fast on eight threads as on one | **Failed.** 1.7 times, both. |
| 8 | Live round-robin under a lock is the slowest | **Held.** 12.6 to 53.1 ns, against 0.7 to 1.4 with blocks. |
| 9 | Blocks: never over 9 times the list's own unevenness | **Held.** 8.0 times at the most. |

| Medians over 200 lists | Uneven | Mean wait | Uneven with 8 workers in blocks |
|---|---|---|---|
| Column | 1.31 | 3.83 | 6.59 |
| Round-robin, same lists | 1.00 | 3.82 | 4.00 |
| Random, same lists | 245.8 | 15.85 | |
| Tree | 1.95 | 4.14 | 6.38 |
| Round-robin, same lists | 1.33 | 3.71 | 4.80 |
| Random, same lists | 255.5 | 20.51 | |

| ns a request, over all threads | 1 | 2 | 4 | 8 |
|---|---|---|---|---|
| C1 column, shared counter | 2.03 | 5.66 | 15.90 | 33.52 |
| C2 column, blocks | 1.40 | 0.79 | 0.92 | 0.84 |
| C3 table, shared counter | 1.94 | 5.43 | 16.10 | 26.99 |
| C4 table, blocks | 1.39 | 0.73 | 0.92 | 0.80 |
| C5 live round-robin, lock | 12.61 | 53.11 | 42.55 | 34.59 |
| C6 random | 1.65 | 0.84 | 0.67 | 0.40 |

Outputs: [lists](../experiments/native/out-split-lists.txt), [speed](../experiments/native/out-split-speed.txt), [a second run of it](../experiments/native/out-split-speed-second.txt). Tools: [split.py](../experiments/native/split.py), whose `check` finds the column and the unevenness the same the long way in 300 of 300, and [split.c](../experiments/native/split.c).

## What it says

* **Being regular is what helps, and the switches are not alone in it.** Against random, any of the three cuts the mean wait to about a quarter or less. Round-robin does it for any weights.
* **What did help is not the machine's.** Numbers handed out in blocks, and a table worked out once, are some 40 times as fast on eight threads as round-robin under a lock. That is so for the round-robin table as much as for the column.

## Limits

* One set of weights for the speeds, and one machine. Whole programs were not measured: a choice that takes 1 or 2 ns is lost in the cost of a request.
* Waiting is a model: fixed service times, arrivals at random, nine tenths busy, and no destination that slows down or fails.
* Nothing here is about hardware.
