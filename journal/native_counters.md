# Which counters a bare rectangle holds

**26 December 2026** · [Overview and applications](../reports/What%20a%20switch%20grid%20remembers.md) · [Recovering mergers](native_mergers.md) · [Reproduce the checks](#checks)

A bare grid has no wires. Take the all-zero field as the origin. Let each pulse finish, or let pulses overlap while preserving every arrival. The [merger calculation](native_mergers.md#how-the-counter-arithmetic-records-losses) gives the correction when two arrivals become one.

**The number of independent binary counters is the length of the shorter side.** Together they use exactly as many bits as there are switches. To add two switch patterns, add at each site, keep the parity, and **for each pair of ones, carry one north and one east**. Discard carries off the grid. One pass in row order from the south-west suffices.

The distinction between a counter and a physical column matters. A 6 by 63 has five 64-bit counters and one 58-bit counter. Add one row and it has six 64-bit counters, each advanced by its own south port. Add another row and it has five 64-bit counters and one 70-bit counter.

| Grid | Counter widths in bits, largest first |
|---|---|
| 2 by 3 | 4, 2 |
| 3 by 3 | 4, 4, 1 |
| 3 by 4 | 5, 4, 3 |
| 4 by 4 | 5, 5, 3, 3 |
| 6 by 6 | 9, 9, 7, 7, 2, 2 |
| 6 by 10 | 14, 14, 9, 9, 7, 7 |
| 6 by 32 | 33, 33, 32, 32, 31, 31 |
| 8 by 8 | 12, 12, 10, 10, 6, 6, 4, 4 |

An entry $b$ means addition modulo $2^b$. Run [counters.py](../experiments/native/counters.py) with any two positive sides:

```sh
python3 -B -S experiments/native/counters.py 6 10
```

```text
6x10: 2^14 x 2^14 x 2^9 x 2^9 x 2^7 x 2^7
```

Here `x` separates independent counters. Each wraps on its own. Only their sizes are canonical; there can be many ways to assign the counter values to a particular switch field. The [general calculation](#a-calculation-for-any-two-sides) needs only the two side lengths.

[What a bare grid does](native_grid.md#which-numbers-a-grid-holds) counted small cases. [Rectangles](native_rect.md#rule-one-the-number-system-of-a-bare-w-by-h-grid) gave the polynomial, the Smith matrix and a fitted table for width 3. It [left that table unproved and width 6 without a closed form](native_rect.md#the-number-system-of-a-bare-rectangle). The [rotor-routing notes](../research_notes/Computing%20with%20cellular%20routing/rotors.md#does-the-west-edge-generate-every-field-and-what-scalable-programming-claims-follow) give the group and boundary precedents. Below are direct mathematical proofs for the rectangle, plus separate computational checks. These arguments have not been formalized in Lean.

## From the switch rule to a number

Write $W,H$ for width and height. Site $(x,y)$ is $x$ steps east and $y$ steps north of the south-west corner. It holds the bit at position $x+Wy$, with position zero the least significant. A pulse takes the direction selected by the old bit and flips it. Off the north or east edge, the pulse leaves.

Let $X$ mean a step east and put $Y=2-X$ for a step north. Work in

$$
R=\mathbb Z[X]/(X^W,(2-X)^H).
$$

At site $(x,y)$ put $p=X^xY^y$, with value zero off either far edge. Read a state by summing **$(X-1)p$ for each switch holding one**. A pulse at this site adds $p$:

* A zero flips to one and sends north. The reading changes by $(X-1)p=p-Yp$.
* A one flips to zero and sends east. The change is $-(X-1)p=p-Xp$.

Along the path, each subtraction cancels the next addition. The last subtraction is zero. The same cancellation applies to any drained run preserving multiplicities.

**Why every state is a different number.** Modulo $X^W$, the coefficients of the polynomials $X^i(2-X)^H$, $0\le i<W$, are all the relations we need: every multiple is an integer combination of these rows. Their matrix is triangular with diagonal $2^H$. Thus its lattice has index $2^{WH}$. The south ports add $1,X,\ldots,X^{W-1}$, which span the quotient. In a finite group even negative multiples can be obtained by repeated positive additions. From zero these ports therefore reach every reading. There are exactly $2^{WH}$ states, so the reading is bijective. This proves both reachability and the absence of any extra relations.

Transport ordinary addition back through this bijection. Two copies of a site's weight equal the sum of its two successors' weights since $X+Y=2$. This proves the carry rule above. A pulse on a blank field sets a vertical line of ones from its entry through the top. **Adding that same line to any field reproduces the pulse**, even if its actual path turns east.

As an additive group $R$ is a product of cyclic groups whose orders are powers of two. Modulo 2 it is $\mathbb F_2[X]/(X^{\min(W,H)})$, since $Y=X$ there. Each nontrivial cyclic factor contributes one dimension. Thus the number of counters is exactly $\min(W,H)$, and only a line gives a single counter. Interchanging $X$ and $Y$ interchanges the sides.

In symbols, with $m=\min(W,H)$ and the positive widths $b_i$ sorted from smallest to largest,

$$
G_{W,H}=(R,+)\cong\prod_{i=1}^{m}\mathbb Z/2^{b_i}\mathbb Z,
\qquad \sum_i b_i=WH .
$$

The multiplication in $R$ describes weights and translations in space. The machine operation justified here is **addition**. The product decomposition describes the additive group; multiplying counter coordinates independently need not reproduce polynomial multiplication.

**How long until a port comes round?** The south-west pulse adds the ring element 1. If $N$ copies of 1 give zero, multiplying by any element shows that $N$ copies of that element also give zero. So the order of this pulse is the size of the largest counter. For a pulse at $(x,y)$ use the largest counter of the $(W-x)$ by $(H-y)$ rectangle: that pulse stays inside this smaller rectangle until it exits, and starts at its south-west corner.

## Reading and adding by hand

On a 2 by 3 grid, $X^2=0$ and $(2-X)^3=8-12X=0$. Multiplying the second relation by $X$ gives $8X=0$. Choose the [earlier experiment's coordinates](../experiments/native/out-rect-group.txt#L1-L11) in a counter modulo 16 and one modulo 4:

| Pulse | Weight | Adds (mod 16, mod 4) |
|---|---|---|
| Site 0, south-west | $1$ | (1, 0) |
| Site 1, south-east | $X$ | (6, 1) |
| Site 2, west middle | $2-X$ | (12, 3) |
| Site 4, north-west | $(2-X)^2$ | (12, 0) |

The first two assignments satisfy both relations and generate all 64 pairs. A **switch** at site 0 weighs $X-1$, or (5, 1); a switch at site 3 weighs $(X-1)X(2-X)=-2X$, or (4, 2). With only those switches on, the field reads (9, 3). Now send one pulse into site 0.

```text
site numbers     before     pulse on blank     sum
   4 5             0 0           1 0            0 0
   2 3             0 1     +     1 0      =     0 0
   0 1             1 0           1 0            0 1
```

The pulse goes east, north, then east out, flipping sites 0, 1 and 3. The field now weighs $-X$, or (10, 3), as predicted by adding (1, 0). The vertical line under “pulse on blank” can be added by the same carry rule even though the path taken on the actual start was different.

### Combining and undoing work

The following sweep accepts **signed** integer coefficients in the switch basis. For ordinary addition initialize `work[s]` with the sum of the two switch bits at site `s`. For subtraction use their difference.

```text
for s in south-west row order:
    q, bit[s] = divmod(work[s], 2)        # floor division; remainder 0 or 1
    if north neighbour exists: work[north] += q
    if east neighbour exists:  work[east]  += q
```

For example, `divmod(-1, 2)` gives `(-1, 1)`. In languages with division toward zero, adjust negative odd values. Each step preserves the represented group element because two copies have exactly the same weight as one copy at each successor. Once swept, the field is binary and uniqueness fixes the answer.

If two independent batches start from the same field $B$ and finish at $A$ and $C$, the combined loss-free result is $A+C-B$. Use the sweep once on the three signed bit arrays. This subtracts the starting field counted twice. For more batches sum the displacements from $B$, then add $B$ once. Count each batch once: duplicate delivery counts twice. Making a new **timed** run by superimposing the launches could introduce mergers that neither batch had.

The [physical inverse of an isolated pulse](native_reverse.md#a-mirror-backward-is-forward-twice-over) is complement, pulse at the same port, complement. Knowing only a final value does not reveal the sequence to undo. A field calculation also does not withdraw an exit that another component has already observed.

## When every south port gets its own counter

Keep $W$ fixed. Write the counter widths in decreasing order, padding with zeros to length $W$. Subtract $H$ from **every** entry. This vector has least period

$$
P_W=2^{\max_{1\le k<W}(k+\nu_2(k))},\qquad P_1=1,
$$

where $\nu_2(k)$ counts the factors of two in a nonzero integer. Moreover **the $W$ south ports are independent counters of $H$ bits each exactly when $P_W$ divides $H$**.

To see this, let $S$ shift coefficients one place, dropping the last, and $M_H=(2I-S)^H$. Then $M_H/2^H$ is triangular with ones on the diagonal. It has integer entries precisely when $2^k$ divides $\binom{H}{k}$ for every $1\le k<W$. In that case its inverse also has integer entries. The relations reduce to $2^H$ times the individual basis vectors. Conversely, if all $W$ counters have $H$ bits, every entry of the relation matrix is divisible by $2^H$ by Smith form.

Write $s=\nu_2(H)$. For $1\le k\le 2^s$,

$$
\nu_2\binom{H}{k}=s-\nu_2(k).
$$

In $\binom{H}{k}=(H/k)\prod_{j=1}^{k-1}(H-j)/j$, each $H-j$ has as many factors of two as $j$. If $2^s<W$, take $k=2^s$ to get an odd coefficient, which fails the test. Otherwise the formula covers every required $k$ and the test is exactly $P_W\mid H$.

Now $M_{H+P_W}=M_H M_{P_W}$, and $M_{P_W}$ is $2^{P_W}$ times an invertible integer matrix. Every width increases by exactly $P_W$. A shorter positive period would take an all-equal list to another all-equal list less than $P_W$ rows later, which the test rules out.

### Widths used by the runtime

The periods for widths 1, 2, 3 and 6 are **1, 2, 8 and 64**. These are periods in the **height of the grid**. They differ from the number of pulses needed to return a fixed grid to its initial state.

Consequently **every single rectangle filling all 384 runtime sites** has independent south ports: one 384-bit counter, two 192-bit counters, three 128-bit counters or six 64-bit counters. The counter values are the coefficients of the reading polynomial modulo $2^H$. A single port can still flip switches in several columns.

On 6 by 64, for example, the six coefficients of $1,X,\ldots,X^5$ fit in six unsigned 64-bit words. A south pulse at $x$ increments word $x$. A west pulse one row above the corner adds $2-X$: add two to word 0 and subtract one from word 1, each with wraparound. To write any six values from blank, use each value as the number of pulses at its south port. [The checker](../experiments/native/counters_check.c) uses `sg_count` one port per call because the library also bounds total visits per site within a call. Reading the raw 384 switches as six consecutive machine words would give a different representation.

Width 1 gives $H$ bits. Width 2 gives $H,H$ for even $H$ and $H+1,H-1$ for odd $H$. For width 3 write $H=8q+r$ and add $8q$ to each entry in the corresponding row. Discard zero-bit slots **after** adding. The period proof reduces the [earlier fitted rule](native_rect.md#rule-one-the-number-system-of-a-bare-w-by-h-grid) to eight calculations.

| $r$ | Base widths | $r$ | Base widths |
|---:|---|---:|---|
| 0 | 0, 0, 0 | 4 | 5, 4, 3 |
| 1 | 3, 0, 0 | 5 | 7, 4, 4 |
| 2 | 4, 2, 0 | 6 | 8, 6, 4 |
| 3 | 4, 4, 1 | 7 | 8, 8, 5 |

For **width 6**, write $H=16q+r$ with $-7\le r\le8$. Set $a$ to 0, 2, 1, 2 respectively for $q\bmod 4$ equal to 0, 1, 2, 3. Look up $|r|$ below. If $r<0$, reverse the row and negate each entry. Add $H$ to all six entries and discard zeros.

| Absolute remainder | Offsets |
|---:|---|
| 0 | $a,\ a,\ 0,\ 0,\ -a,\ -a$ |
| 1 | $5,\ a-1,\ -1,\ -1,\ -1,\ -1-a$ |
| 2 | 4, 4, −2, −2, −2, −2 |
| 3 | 5, 3, 1, −3, −3, −3 |
| 4 | 4, 4, 0, 0, −4, −4 |
| 5 | 4, 3, 2, −1, −3, −5 |
| 6 | 3, 3, 1, 1, −4, −4 |
| 7 | 4, 2, 1, 0, −2, −5 |
| 8 | 3, 3, 0, 0, −3, −3 |

For example $63=16\cdot4-1$, so $a=0$ and the offsets are $1,1,1,1,1,-5$. The table is a finite calculation: its offsets repeat after 64 by construction, and `counters.py check` compares every residue against the following general rule.

## A calculation for any two sides

Let $m$ be the shorter side and $n$ the longer. Let $s(j)$ count the ones in the binary expansion of $j$ and put $F(j)=\nu_2(j!)=j-s(j)$, including $F(0)=0$. The identity follows by counting multiples of $2,4,8,\ldots$ in the factorial.

Start with an empty set $A$ of used column indices. For $t=n,n+1,\ldots,n+m-1$, take the **minimum** over unused $j$ in $0,\ldots,m-1$ of

$$
F(t)-F(j)+s(t-j)+
\sum_{p\in A}\bigl(\nu_2(j-p)-\nu_2(t-p)\bigr).
$$

Record that minimum as the next counter width, **smallest first**, and add a minimizing $j$ to $A$. Any tie works. For 6 by 10, taking the leftmost tie selects columns $4,5,2,3,0,1$ and gives $7,7,9,9,14,14$ bits. Keeping a running sum for each unused column takes $O(m^2)$ integer operations and $O(m)$ stored integers. No factorials or integers of $n$ bits need to be built.

### Why the minimum works

We may divide by odd integers throughout: they act invertibly on any finite group of order a power of two. Use the first $m$ coefficients of $X^i(X-2)^n$ as the relation rows, starting at $i=0$. Keep the full polynomials for the argument.

Build monic rows $Q_i$ of degree $n+i$. Begin with $Q_0=(X-2)^n$. In each row choose an unused pivot column where the coefficient has the fewest factors of two. To make $Q_{i+1}$, shift $Q_i$ by multiplying by $X$, then clear the earlier pivots in order, including the one just chosen. To clear column $p$ subtract its current coefficient times the row that chose $p$, divided by that row's pivot.

If the last pivot has valuation $b$, the shift keeps every one of the first $m$ coefficients divisible by $2^b$. The normalized earlier rows have only odd denominators in those columns, so each clearing step preserves this divisibility. Thus the pivot valuations are nondecreasing, and the multiplier of each earlier row before normalization has odd denominator. No row can vanish in the first $m$ columns: that would give a polynomial of degree below $n+m$ divisible by both $X^m$ and $(X-2)^n$.

These are invertible row operations over fractions with odd denominator: each new row is the corresponding original monic row plus a combination of earlier ones. In pivot order the result is upper triangular. Each pivot divides its whole row, so column operations remove everything above the diagonal. The pivot valuations are therefore the Smith exponents.

For an explicit coefficient, let $D=X\,d/dX$, so $D$ multiplies coefficient $j$ by $j$. At step $i$ put $t=n+i$. Then

$$
Q_i=\left(\prod_{p\in A}\frac{D-p}{t-p}\right)(X-2)^t,
\qquad
[X^j]Q_i=(-2)^{t-j}\binom{t}{j}\prod_{p\in A}\frac{j-p}{t-p}.
$$

Indeed, this polynomial is monic, each of the $i$ operators reduces the multiplicity at 2 by at most one, and the earlier pivot coefficients vanish. These properties determine the row uniquely: the difference would be a combination of earlier rows vanishing at all their pivots. Taking valuations gives exactly the minimum rule.

The same coefficients specify **counter coordinates** if desired. In pivot order divide each row by its pivot to form a unit upper triangular matrix $U$. Put the reading's coefficients in the same order and multiply that row vector by $U^{-1}$. Reduce coordinate $i$ modulo $2^{b_i}$ for its pivot width $b_i$; odd denominators use their modular inverses. This works because the relation rows in that order are a diagonal matrix times $U$. For $W>H$ exchange $X,Y$ in the reading as well as the relations.

## Squares, adjacent sides and pairs

If $n=m$ or $n=m+1$, counter $k$ from the **smallest**, $1\le k\le m$, has

$$
b_k=1+F(n+k-1)-F(m-k).
$$

To see this, choose columns from right to left. At step $i=k-1$ let $c=m-1-i$ and $\delta=n-m$. The coefficient formula gives, for $0\le d\le c$,

$$
\frac{[X^{c-d}]Q_i}{[X^c]Q_i}
=(-2)^d\binom{c}{d}\prod_{\ell=0}^{d-1}\frac{k+\ell}{2k+\delta+\ell}.
$$

For $\delta=0$ or 1, every even denominator is twice a distinct numerator factor. The powers of two out front cover those twos. The ratio has odd denominator after cancellation, so $c$ is a valid minimum. At $c$ the valuation is

$$
B+F(n+i)-F(c)-F(B)+F(i)+F(i+\delta)-F(B-1),\qquad B=2i+1+\delta.
$$

Using $F(2j)=F(2j+1)=j+F(j)$ gives the stated formula. On a square the gap $b_{k+1}-b_k$ is $\nu_2(m+k)+\nu_2(m-k)$. It vanishes whenever $m,k$ have opposite parity. Even squares have equal pairs throughout. Odd squares start with one 1-bit counter, then equal pairs.

**In fact any two even sides give pairs.** For $W=2a,H=2b$, put $z=1-X$, a unit because $X$ is nilpotent. Set $u=2-z-z^{-1}$. Then $u=-X^2/z$ and $4-u=Y^2/z$. The ring is

$$
\left(\mathbb Z[u]/(u^a,(4-u)^b)\right)[z]/(z^2-(2-u)z+1).
$$

The substitution is reversible: the quadratic gives $z^{-1}=2-u-z$, and $X=1-z$. The quadratic is monic, so as an additive group this consists of two copies of the coefficient ring, on the basis $1,z$. Every counter size occurs an even number of times.

## Can a change of counters make all the switches binary digits?

For a line, yes, choosing the sign appropriately. If both sides exceed one, **no choice of independent counters makes every switch an XOR of fixed binary digits**. Here the same choice of coordinates is used for the whole field, with zero at the blank field.

Suppose the map from counter bits to switches were linear over $\mathbb F_2$. Its inverse would be linear too. For distinct single-switch states, adding them gives their bitwise XOR by the carry rule. Their counter readings must therefore add exactly as XOR. In a $b$-bit counter two words can do that only if they have no set bit in common below the top bit: ordinary sum minus XOR is twice their bitwise AND.

There are $WH-m$ positions below top bits across all counters. Each can belong to at most one single-switch state. Thus at least $m$ such states would use only top bits and have order two. But doubling a single switch produces its north and east neighbours, with off-grid neighbours omitted. Only the north-east corner doubles to zero. This forces $m=1$.

## Checks

From the full checkout, with Python 3, Make and a C compiler. The first command checks the arithmetic alone. Passing the executable adds the state census and `sg_count` comparison. Keep assertions enabled in both languages.

```sh
python3 -B -S experiments/native/counters.py check
make build/libsg.a
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude experiments/native/counters_check.c build/libsg.a -ldl -lpthread -o build/counters_check
python3 -B -S experiments/native/counters.py check build/counters_check
```

These are exploratory cross-checks. The [recorded summary](../experiments/native/out-counters.txt) includes the C program's diagnostics and the Python comparison.

* **Single pulses.** [The C checker](../experiments/native/counters_check.c) follows south-port pulses on every oriented rectangle of at most 20 sites, including widths the runtime does not build. From zero it reached all **9,751,690 states on 66 shapes**. All **70,605,150 south-port transitions** agreed with adding a column of ones by carries. The search also tracks the doubled pulse sequence at every vertex, checking consistency on every edge. If $K_t$ states are zero after $t$ doublings, $\log_2(K_t/K_{t-1})$ counts the factors of at least $t$ bits. All 66 resulting lists agreed with the calculation.
* **Full runtime grid.** On 6 by 64, `sg_count` gave 64 different states for all subsets of the six south ports receiving $2^{63}$ pulses apiece. Repeating each subset restored zero. All 10,000 drawn states read as six words and written back from zero agreed, as did 10,000 additions of six drawn 64-bit words. The C checker uses a fixed seed, `0x123456789abcdef`. This is a batch calculation; the test did not step $2^{64}$ pulses.
* **Arithmetic.** Both complete periods at widths 3 and 6 agreed with the general rule, as did the square and adjacent-side formulas for shorter sides 1 through 64. On 480 shapes the checker also tested the total size, period shifts, equal-width criterion and, where applicable, pairing. All 103 lists in [the earlier Smith calculation](../experiments/native/out-rect-bare.txt) agreed. The finite checks supplement the arguments above.
