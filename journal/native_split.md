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
