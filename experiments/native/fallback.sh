#!/bin/sh
# For journal/native_fallback.md. Usage: fallback.sh BEFORE NOW WORK SHARD SHARDS
#   BEFORE and NOW are two builds of the net tool, WORK a directory with a list of nets in WORK/nets/list, the file last on each line.
# A line for each net: its form and file, then the whole line of each build, " || " between.
set -u
before=$1 now=$2 work=$3 shard=$4 shards=$5
awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r form f; do
    echo "$form $f || $("$before" --line "$work/nets/$f" 2>&1) || $("$now" --line "$work/nets/$f" 2>&1)"
done
