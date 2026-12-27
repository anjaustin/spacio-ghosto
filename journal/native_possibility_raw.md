# What else can the switches do? — Application brief

**26 December 2026 · RAW · [Lincoln Manifold Method](https://github.com/anjaustin/lmm/tree/55719c0a2308d1a3f29ca656ed7b6287be33bca2) · [Constraints](native_possibility_nodes.md)**

A sensor has just finished a burst. The clock has stopped. A technician can read the switches once. Which contacts fired? Was a signal early? Did two instruments agree often enough to use one as a reference? The answers have very different sizes: a set of contacts, one timestamp, a count, perhaps one decision bit. How much of the answer could already be in the switches that routed the burst?

The obvious implementation logs every event and asks a processor afterwards. That is an excellent control. It also leaves a question open: does a sender ever need to make the log? The [merger experiment](native_mergers.md) supplied input totals to the decoder. A contact with permission to fire only once is a special case. The input edge might still hold evidence of the contact even when another pulse passed through it.

Another candidate is a cable tester. Send the same pattern down two paths. The receiver needs a delay estimate, an error count and a warning if several delays fit equally well. An earlier [six-switch detector](../reports/What%20a%20switch%20grid%20remembers.md#a-timing-test-with-six-switches) tests one prescribed delay. How many delays can one event test? Can one stream be compared with several references without the sender preparing a different answer for each comparison?

Repeated mergers can disappear from the reading. That looks dangerous for a recorder. For statistics the desired answer may be precisely the sum of many identical effects. Can the location of a meeting select its arithmetic weight? Can a threshold be set before the data arrive? Can a second measurement start from the result of the first?

There are reasons to be skeptical. The clock may be doing most of the encoding. A missing input might pass for a match. The cost of distributing a reference might dominate the switches. A processor can compare two packed words cheaply. Previous [distribution, circuit and simulation comparisons](../README.md#what-it-is-good-for) already rule out several easy performance stories. Require a working interface, an ordinary alternative and a case that breaks each attractive claim.
