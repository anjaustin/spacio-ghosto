#!/bin/sh
# For journal/native_net.md. Usage: net.sh NET LAYOUT WORK PART [SHARD]
#   NET and LAYOUT are the built tools, WORK a directory for the nets. PART is counters, chains, nets, from or python.
# Every line of output is what `net --line` said of one net, after what the net was.
set -u
net=$1 layout=$2 work=$3 part=$4 shard=${5:-0}
mkdir -p "$work"
gap() { printf 'counter c %s\ninput c.in at 0\n' "$1" > "$work/gap.$shard.net"; "$net" --line "$work/gap.$shard.net" | sed 's/.* gap \([0-9]*\) .*/\1/'; }
case $part in
counters) # N from 2 to 256, in ten shards: 2N + 3 pulses, or as many as 576 ticks hold at the counter's own spacing
    n=$((2 + shard))
    while [ $n -le 256 ]; do
        g=$(gap $n); k=$((2 * n + 3)); most=$((576 / g)); [ $k -gt $most ] && k=$most
        f="$work/counter.$n.net"
        printf 'counter c %s\ninput c.in at 0 times %s\n' $n $k > "$f"
        echo "counter $n pulses $k $("$net" --line "$f")"
        n=$((n + 10))
    done ;;
chains) # every ordered pair from 2 to 12, shard by A: 2AB + 1 pulses or as many as fit
    a=$((2 + shard))
    while [ $a -le 12 ]; do
        ga=$(gap $a)
        for b in 2 3 4 5 6 7 8 9 10 11 12; do
            gb=$(gap $b); s=$(( (gb + a - 1) / a )); [ $s -lt $ga ] && s=$ga
            k=$((2 * a * b + 1)); most=$((560 / s)); [ $k -gt $most ] && k=$most
            f="$work/chain.$a.$b.net"
            printf 'counter a %s\ncounter b %s\nwire a.carry -> b.in\ninput a.in at 0 every %s times %s\n' $a $b $s $k > "$f"
            echo "chain $a $b pulses $k every $s $("$net" --line "$f")"
        done
        a=$((a + 10))
    done ;;
nets) # the 20,000 nets of the layout tool, in ten shards
    k=$shard
    while [ $k -lt 20000 ]; do
        f="$work/net.$shard.net"
        "$layout" text $k > "$f"
        echo "random $k $("$net" --line "$f")"
        k=$((k + 10))
    done ;;
from) # added after the first run: N from 2 to 256 started two short of N, five pulses, so that every counter is seen to carry
    n=$((2 + shard))
    while [ $n -le 256 ]; do
        f="$work/from.$n.net"; k=$((n - 2))
        printf 'counter c %s from %s\ninput c.in at 0 times 5\n' $n $k > "$f"
        echo "from $n start $k pulses 5 $("$net" --line "$f")"
        n=$((n + 10))
    done ;;
python) # the first 300 nets, and every tenth counter and chain, as programs for layout.py
    k=0
    while [ $k -lt 300 ]; do "$layout" text $k > "$work/py.net"; "$net" --dump "$work/py.net" | grep '^case'; k=$((k + 1)); done
    n=2
    while [ $n -le 256 ]; do
        printf 'counter c %s from %s\ninput c.in at 0 times 5\n' $n $((n - 2)) > "$work/py.net"; "$net" --dump "$work/py.net" | grep '^case'
        printf 'counter a %s\ncounter b 3\nwire a.carry -> b.in\ninput a.in at 0 times 8\n' $n > "$work/py.net"; "$net" --dump "$work/py.net" | grep '^case'
        n=$((n + 10))
    done ;;
esac
