#!/bin/sh
# For journal/native_search.md.
#   search.sh BEFORE NOW WORK SHARD SHARDS
#     BEFORE and NOW are two builds of the net tool, WORK a directory with a list of nets in WORK/nets/list, the file last on each
#     line. A line for each net: its form and file; the whole line of each build; and for each build, where it laid the net out the
#     second way, what its 20 shaken runs gave. " || " between.
#   search.sh truth TOOL WORK LIST SHARD SHARDS
#     for the nets of LIST: how many choices of delays work, each written onto the wires so that TOOL makes one run and does not
#     search. With 1 or 2 wires every choice is run. With more, only the last wire's delay is varied, the others being 1, so a count
#     of 0 does not say there is none.
set -u
if [ "$1" = truth ]; then
    tool=$2 work=$3 list=$4 shard=$5 shards=$6 tmp=$work/truth.$5.net
    awk -v s="$shard" -v n="$shards" 'NR % n == s' "$list" | while read -r form f; do
        wires=$(grep -c '^wire' "$work/nets/$f"); works=0 tried=0
        if [ "$wires" -le 2 ]; then how=every firsts=$(seq 1 64); else how=some firsts=1; fi
        [ "$wires" -eq 1 ] && firsts=1
        for d in $firsts; do for e in $(seq 1 64); do
            awk -v d="$d" -v e="$e" -v n="$wires" '/^wire/ {k++; print $0 " delay " (k == n ? e : k == 1 ? d : 1); next} {print}' "$work/nets/$f" > "$tmp"
            tried=$((tried + 1)); case $("$tool" --line "$tmp" 2>&1) in "net ok"*) works=$((works + 1)) ;; esac
        done; done
        echo "$form $f works $works of $tried $how"
    done
    rm -f "$tmp"
    exit 0
fi
before=$1 now=$2 work=$3 shard=$4 shards=$5
shaken() { # tool, net, its line
    case $3 in *"safe from-this-start"*) "$1" --shake 20 "$2" 2>&1 | sed 's/.* | shaken/shaken/' ;; *) echo - ;; esac
}
awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r form f; do
    b=$("$before" --line "$work/nets/$f" 2>&1); a=$("$now" --line "$work/nets/$f" 2>&1)
    echo "$form $f || $b || $a || $(shaken "$before" "$work/nets/$f" "$b") || $(shaken "$now" "$work/nets/$f" "$a")"
done
