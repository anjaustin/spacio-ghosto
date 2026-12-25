#!/bin/sh
# For journal/native_cut.md. Usage: cut.sh BEFORE NOW WORK SHARD SHARDS
#   BEFORE and NOW are two builds of the net tool, WORK a directory with a list of nets in WORK/nets/list, the file last on each line.
# A line for each net: its form and file; the whole line of each build; what NOW says of 20 shaken runs; and, where the starts are
# few enough to run each, what NOW --starts says of them. " || " between; each tool's exit code after what it said.
set -u
before=$1 now=$2 work=$3 shard=$4 shards=$5
awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r form f; do
    b=$("$before" --line "$work/nets/$f" 2>&1); a=$("$now" --line "$work/nets/$f" 2>&1)
    case $a in "net ok"*)
        s=$("$now" --shake 20 "$work/nets/$f" 2>&1); sx=$?; s="$(echo "$s" | sed 's/.* | shaken/shaken/') exit $sx"
        e=$("$now" --starts "$work/nets/$f" 2>&1); ex=$?; e="$(echo "$e" | sed 's/.* | every-start/every-start/') exit $ex" ;;
    *) s=- e=- ;; esac
    echo "$form $f || $b || $a || $s || $e" | tr '\n' ' '; echo
done
