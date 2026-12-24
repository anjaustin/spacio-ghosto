#!/bin/sh
# For journal/native_flip.md.
#   flip.sh BEFORE NOW WORK SHARD SHARDS
#     BEFORE and NOW are two builds of the net tool, WORK a directory with the nets of flip.py in WORK/nets. A line for each net: its
#     form and file; what BEFORE said, and where it laid the net out the first way its runs of every choice of the maybe pulses and
#     its 20 shaken runs; then the same three for NOW.
#   flip.sh same BEFORE NOW DIR LIST
#     for the nets of DIR named last on each line of LIST: how many lines of the two builds differ, and how many each lays out the
#     first way.
set -u
if [ "$1" = same ]; then
    before=$2 now=$3 dir=$4 list=$5 lines=0 differ=0 was=0 is=0
    for f in $(awk '{print $NF}' "$list"); do
        a=$("$before" --line "$dir/$f" 2>&1); b=$("$now" --line "$dir/$f" 2>&1)
        lines=$((lines + 1)); [ "$a" = "$b" ] || differ=$((differ + 1))
        case $a in *"safe always"*) was=$((was + 1)) ;; esac
        case $b in *"safe always"*) is=$((is + 1)) ;; esac
    done
    echo "lines $lines differ $differ first-way-before $was first-way-now $is"
    exit 0
fi
before=$1 now=$2 work=$3 shard=$4 shards=$5
three() { # tool, net
    full=$("$1" --line "$2" 2>&1)
    said="$(echo "$full" | sed 's/ parts .*//; s/ lines .*//; s/ tries .*//; s/ line .*//') $(echo "$full" | grep -o 'as-one-at-a-time [a-z]*')"
    every=-; shaken=-
    case $said in *"safe always"*)
        every=$("$1" --every "$2" 2>&1 | sed 's/.* | every-choice/every-choice/')
        shaken=$("$1" --shake 20 "$2" 2>&1 | sed 's/.* | shaken/shaken/') ;;
    esac
    printf '%s | %s | %s' "$said" "$every" "$shaken"
}
awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r form f; do
    echo "$form $f | $(three "$before" "$work/nets/$f") | $(three "$now" "$work/nets/$f")"
done
