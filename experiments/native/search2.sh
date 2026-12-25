#!/bin/sh
# For the red team of journal/native_search.md. Usage: search2.sh BEFORE NOW WORK SHARD SHARDS
#   BEFORE and NOW are two builds of the net tool, WORK a directory with a list of nets in WORK/nets/list, the file last on each line.
# A line for each net: its form and file; the whole line of each build; and, where NOW lays the net out, what NOW says of 20 shaken
# runs, with its exit code. " || " between.
set -u
before=$1 now=$2 work=$3 shard=$4 shards=$5
awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r form f; do
    b=$("$before" --line "$work/nets/$f" 2>&1); a=$("$now" --line "$work/nets/$f" 2>&1)
    case $a in "net ok"*) s=$("$now" --shake 20 "$work/nets/$f" 2>&1); sx=$?; s="$(echo "$s" | sed 's/.* | shaken/shaken/') exit $sx" ;; *) s=- ;; esac
    echo "$form $f || $b || $a || $s" | tr '\n' ' '; echo
done
