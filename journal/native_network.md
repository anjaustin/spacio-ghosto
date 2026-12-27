# A network whose links keep dropping: switches against routing

**Design, predictions and decision rules, written before the tool was written or anything in the test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

On square grids [the switches won](native_four.md) where the space changed after every pulse and the picture of all visits was wanted. A network is small and may change as often, but what is wanted is another thing: that each packet gets to its place. Nothing of this has been run before.

## The networks

Two kinds, not regular, of 16, 64 and 256 nodes, 20 of each. **Near**: points in a square, linked when close, about 6 links to a node, with the shortest missing links put in until all hang together. **Hub**: each new node links to 3 older ones, the more likely the more links they have. About 1 link in 5 is down. A change takes one link down or up again; one that would cut the network in two is not made. Every node knows which of its own links are up. One node, drawn, is where all packets go. These are made up, not real networks.

## Part A: getting there

Packets start at drawn nodes, one at a time, with one change after every K: 1, 4, 16, 64. 2,000 changes. The cost of a packet is everything sent: its hops, and the messages that keep a method's tables right.

| | |
|---|---|
| **Switches** | Each node points at one of its links and moves on to the next that is up with each packet. No tables, no messages |
| **Random** | A link drawn at each hop |
| **Fresh** | Shortest paths, always right. After a change every node whose distance is new tells its neighbours once, and the ends of a new link tell each other. No real protocol does it in less |
| **Rise** | Each node keeps a height, at first its distance. A packet goes to the lowest neighbour, and the node it leaves is lifted to one above that. Neighbours are told of a new height |
| **Mend** | The same, but the height is set to one above the lowest neighbour, up or down |

Messages are counted in two ways: one for each link that is up, as by wire; and one for all neighbours at once, as by radio.

## Part B: sharing the load

Here all methods know the right distances at no cost, and go only to neighbours one step nearer. They differ in which. Each link carries one packet each way in a unit of time, others wait. Packets come at random, at a rate that loads the busiest link to 0.7 on average were every split even. A change comes every 1, 16 or 256 units, for 20,000 units. A packet that waits at a link that goes down chooses again.

* **Switches**: the node's links in turn, those one step nearer. This is round-robin by packet, which routers have long had. A win for it would not be new.
* **Random** among them; **one path**, always the first; **shortest queue** among them, ties in turn.

Measured: the mean time from start to end over what the hops alone take, that is, the waiting.

## Predictions

1. In part A the switches cost more than fresh, by wire and by radio, in every setting. *Firm.*
2. They cost at least 10 times as much as the best rival at 256 in every setting. *Weak.*
3. They cost less than random in every setting. *Weak.*
4. Mend costs less than fresh by wire at K = 1 for every kind and size. *Weak.*
5. In part B the switches wait less than random in every setting. *Weak.*
6. Shortest queue waits less than the switches in every setting. *Weak.*

## Decision rules

* **A**: the switches have a use where they cost at least 20 in 100 less than the best of fresh, rise and mend, by wire or by radio.
* **B**: they have one where they wait at least 10 in 100 less than the best of the others.
* If neither holds anywhere, the first line of the results says that ordinary routing does the job as well or better, and the use is struck off.

## Results

*Run 26 December 2026. The text above is as committed in `d4c1b8b`: SHA-256 `17e30f8051067f284d7ac12b0f0bef508286d14f83d44d643f175c7a93abedbf` over its first 3,827 bytes.*

**Ordinary routing does the job as well or better in every setting, and the use is struck off.** To get packets there the switches cost 6.6 to 200 times as much as the best rival. To share the load they wait as long as the shortest queue, from 0.06 in 100 less to 2.1 in 100 more, where 10 in 100 less was asked.

| | Prediction | Result |
|---|---|---|
| 1 | Switches cost more than fresh everywhere | **Held.** 24 of 24, by wire and by radio. |
| 2 | At least 10 times the best rival at 256 | **Held.** 87 to 200 times. |
| 3 | Less than random everywhere | **Failed** in 12 of 24. They are within 1.6 in 100 of each other everywhere. |
| 4 | Mend under fresh by wire at K = 1 | **Held.** 6 of 6. |
| 5 | Switches wait less than random | **Held.** 18 of 18, by 0.4 to 10 in 100. |
| 6 | Shortest queue waits less than the switches | **Failed.** The same to three places in 9 of 18, less in 8, more in 1. |

Part A, sent for each packet, by wire; the last two columns are the switches over the best of fresh, rise and mend:

| Kind | Nodes | K | Switches | Random | Fresh | Rise | Mend | By wire | By radio |
|---|---|---|---|---|---|---|---|---|---|
| near | 16 | 1 | 42.9 | 43.3 | 6.17 | 4.42 | 5.28 | 9.7 | 10.6 |
| near | 16 | 4 | 43.5 | 43.8 | 3.59 | 3.23 | 3.52 | 13.5 | 14.0 |
| near | 16 | 16 | 43.7 | 43.7 | 2.94 | 2.91 | 2.95 | 15.0 | 15.4 |
| near | 16 | 64 | 43.7 | 43.7 | 2.78 | 2.83 | 2.79 | 15.7 | 15.9 |
| near | 64 | 1 | 285 | 290 | 9.89 | 8.25 | 9.04 | 34.6 | 40.3 |
| near | 64 | 4 | 286 | 287 | 6.40 | 6.33 | 6.41 | 45.1 | 50.1 |
| near | 64 | 16 | 286 | 286 | 5.53 | 5.80 | 5.57 | 51.7 | 53.4 |
| near | 64 | 64 | 286 | 286 | 5.32 | 5.65 | 5.33 | 53.8 | 54.3 |
| near | 256 | 1 | 2,373 | 2,347 | 21.5 | 18.0 | 19.7 | 131.8 | 162.3 |
| near | 256 | 4 | 2,380 | 2,374 | 14.3 | 14.2 | 14.4 | 168.2 | 189.7 |
| near | 256 | 16 | 2,382 | 2,382 | 12.5 | 13.1 | 12.6 | 191.3 | 198.2 |
| near | 256 | 64 | 2,381 | 2,383 | 12.0 | 12.9 | 12.0 | 198.5 | 200.3 |
| hub | 16 | 1 | 24.8 | 25.0 | 4.67 | 3.77 | 4.09 | 6.6 | 7.5 |
| hub | 16 | 4 | 25.1 | 25.2 | 2.64 | 2.55 | 2.60 | 9.8 | 10.8 |
| hub | 16 | 16 | 25.2 | 25.2 | 2.14 | 2.22 | 2.14 | 11.8 | 12.2 |
| hub | 16 | 64 | 25.2 | 25.2 | 2.01 | 2.13 | 2.01 | 12.5 | 12.7 |
| hub | 64 | 1 | 115 | 116 | 5.61 | 4.85 | 4.98 | 23.8 | 29.0 |
| hub | 64 | 4 | 116 | 116 | 3.37 | 3.39 | 3.30 | 35.0 | 38.6 |
| hub | 64 | 16 | 116 | 115 | 2.81 | 3.02 | 2.81 | 41.2 | 42.6 |
| hub | 64 | 64 | 116 | 116 | 2.67 | 2.92 | 2.67 | 43.3 | 43.7 |
| hub | 256 | 1 | 510 | 509 | 6.77 | 5.96 | 5.85 | 87.2 | 108.3 |
| hub | 256 | 4 | 510 | 509 | 4.18 | 4.29 | 4.10 | 124.4 | 137.4 |
| hub | 256 | 16 | 510 | 509 | 3.53 | 3.87 | 3.53 | 144.3 | 149.2 |
| hub | 256 | 64 | 510 | 510 | 3.37 | 3.75 | 3.37 | 151.3 | 152.6 |

Part B, units of waiting for each packet:

| Kind | Nodes | Units to a change | Switches | Shortest queue | Random | One path |
|---|---|---|---|---|---|---|
| near | 16 | 1 | 0.870 | 0.868 | 0.943 | 1.69 |
| near | 16 | 16 | 1.631 | 1.632 | 1.712 | 7.97 |
| near | 16 | 256 | 3.129 | 3.126 | 3.305 | 22.82 |
| near | 64 | 1 | 1.134 | 1.132 | 1.197 | 3.26 |
| near | 64 | 16 | 3.019 | 2.958 | 3.063 | 23.64 |
| near | 64 | 256 | 1.042 | 1.042 | 1.112 | 105.73 |
| near | 256 | 1 | 1.401 | 1.393 | 1.441 | 2.33 |
| near | 256 | 16 | 1.694 | 1.672 | 1.735 | 12.81 |
| near | 256 | 256 | 0.965 | 0.965 | 0.994 | 97.21 |
| hub | 16 | 1 | 1.015 | 1.014 | 1.129 | 1.83 |
| hub | 16 | 16 | 3.955 | 3.954 | 4.054 | 9.00 |
| hub | 16 | 256 | 14.620 | 14.620 | 14.695 | 61.38 |
| hub | 64 | 1 | 1.355 | 1.355 | 1.450 | 2.40 |
| hub | 64 | 16 | 6.649 | 6.649 | 6.678 | 14.88 |
| hub | 64 | 256 | 1.277 | 1.277 | 1.318 | 3.78 |
| hub | 256 | 1 | 2.629 | 2.629 | 2.757 | 10.18 |
| hub | 256 | 16 | 5.772 | 5.772 | 5.838 | 31.84 |
| hub | 256 | 256 | 1.345 | 1.345 | 1.362 | 146.57 |

## What it says

* **A packet that knows nothing of where it goes has to look for it.** The switches spread visits evenly over the whole network. That was the thing wanted on the grid, and here it is the thing to avoid.
* **Messages are cheap beside that.** Even with a change for every packet, keeping the distances right costs a few messages a packet.
* **Taking turns is here the same as the shortest queue.** Each queue is filled by one node only, and all packets take one unit. A throwaway count found the two choosing apart 7 times in 332,131 choices. So a node can have the shortest queue without looking at any. That is round-robin by packet, and not new.

## Limits

* Made-up networks, one place that all packets go to, and links that fail one at a time. The distances are free in part B.
* Packets of one size. With several sizes the shortest queue would have something to see that taking turns has not. Not tried.
* Packets of one flow may arrive out of order when each takes its own way; that is why routers often keep a flow on one path. Not counted here.
* No messages lost or late: a real protocol costs more than fresh does here, but the lead is 6.6 times at the least.
* The Python check covers part A, 20 of 20 the same. Part B has no second working out.

Tools: [network.c](../experiments/native/network.c), [network.py](../experiments/native/network.py). Output: [out-network.txt](../experiments/native/out-network.txt).
