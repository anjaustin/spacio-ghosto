#!/bin/sh
# For journal/native_work.md. Usage: work.sh NET LAYOUT WORK PART SHARD SHARDS
#   NET and LAYOUT are the built tools, WORK a directory. PART is listed (the nets work.py wrote into WORK/nets), shook, interface, every, chains or shaken.
# Every line of output is what the net was, " :: ", and what `net --line` said of it.
set -u
net=$1 layout=$2 work=$3 part=$4 shard=$5 shards=$6
mkdir -p "$work"
gap() { printf 'counter c %s\ninput c.in at 0\n' "$1" > "$work/gap.$shard.net"; "$net" --line "$work/gap.$shard.net" | sed 's/.* gap \([0-9]*\) .*/\1/'; }
case $part in
listed)
    awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r line; do
        f=${line##* }
        echo "${line% *} :: $("$net" --line "$work/nets/$f")"
    done ;;
shook|interface) # for journal/native_contract.md and journal/native_interface.md: the nets of WORK/nets/list-shake or list-interface, each run again as often as its line says
    list=list-shake; [ "$part" = interface ] && list=list-interface
    awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/$list" | while read -r line; do
        f=${line##* }; what=${line% *}
        echo "$what :: $("$net" --shake "${what##* }" "$work/nets/$f")"
    done ;;
chains) # B: every ordered pair from 2 to 12, 2AB + 1 pulses, as close as both counters take them
    a=$((2 + shard))
    while [ $a -le 12 ]; do
        ga=$(gap $a)
        for b in 2 3 4 5 6 7 8 9 10 11 12; do
            gb=$(gap $b); s=$(( (gb + a - 1) / a )); [ $s -lt $ga ] && s=$ga
            k=$((2 * a * b + 1)); f="$work/chain.$shard.net"
            printf 'counter a %s\ncounter b %s\nwire a.carry -> b.in\ninput a.in at 0 every %s times %s\n' $a $b $s $k > "$f"
            echo "B $a $b $k $s :: $("$net" --line "$f")"
        done
        a=$((a + shards))
    done ;;
every) # for journal/native_interface.md: the nets of WORK/nets/list-interface with maybe pulses, each run again for every choice of them
    awk -v s="$shard" -v n="$shards" 'NR % n == s && ($1 == "H" || $1 == "N" || $1 == "T")' "$work/nets/list-interface" | while read -r line; do
        f=${line##* }; what=${line% *}
        echo "${what% *} every :: $("$net" --every "$work/nets/$f")"
    done ;;
shaken) # C: the 20,000 nets of the layout tool with every input a maybe, each run 3 more times shaken
    k=$shard
    while [ $k -lt 20000 ]; do
        f="$work/shaken.$shard.net"
        "$layout" text $k | sed 's/^input/maybe/' > "$f"
        echo "C $k :: $("$net" --shake 3 "$f")"
        k=$((k + shards))
    done ;;
esac
