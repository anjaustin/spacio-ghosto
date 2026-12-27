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
