#!/bin/sh
# For journal/native_starts.md. Usage: starts.sh BEFORE NOW WORK SHARD SHARDS
#   BEFORE and NOW are two builds of the net tool, WORK a directory with a list of nets in WORK/nets/list, the file last on each line.
# A line for each net: its form and file; the whole line of each build; and, where NOW ran every start, what NOW --starts says of
# them, which runs each one through the tool's clock and the runtime. " || " between.
set -u
before=$1 now=$2 work=$3 shard=$4 shards=$5
awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r form f; do
    b=$("$before" --line "$work/nets/$f" 2>&1); a=$("$now" --line "$work/nets/$f" 2>&1)
    case $a in *" starts "*) e=$("$now" --starts "$work/nets/$f" 2>&1 | sed 's/.* | every-start/every-start/'; ) ;; *) e=- ;; esac
    echo "$form $f || $b || $a || $e"
done
