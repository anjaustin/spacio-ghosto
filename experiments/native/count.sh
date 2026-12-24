#!/bin/sh
# For journal/native_count.md. Usage: count.sh BEFORE NOW WORK SHARD SHARDS
#   BEFORE and NOW are two builds of the net tool, WORK a directory with the nets of count.py in WORK/nets.
# A line for each net: its form and file, what BEFORE said, what NOW said, and, where NOW laid it out the first way, NOW's runs of
# every choice of its maybe pulses and 20 shaken runs.
set -u
before=$1 now=$2 work=$3 shard=$4 shards=$5
said() { "$1" --line "$2" | sed 's/ parts .*//; s/ lines .*//; s/ tries .*//'; }
awk -v s="$shard" -v n="$shards" 'NR % n == s' "$work/nets/list" | while read -r form f; do
    was=$(said "$before" "$work/nets/$f"); is=$(said "$now" "$work/nets/$f")
    every=-; shaken=-
    case $is in *"safe always"*)
        every=$("$now" --every "$work/nets/$f" 2>&1 | sed 's/.* | every-choice/every-choice/')
        shaken=$("$now" --shake 20 "$work/nets/$f" 2>&1 | sed 's/.* | shaken/shaken/') ;;
    esac
    echo "$form $f | $was | $is | $every | $shaken"
done
