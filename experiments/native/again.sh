#!/bin/sh
# For journal/native_interface.md, and the tool as that entry committed it. Usage: again.sh RUN
#   The tool of journal/native_count.md and later lays more nets out without running them and writes fewer links, so four of these
#   comparisons no longer say "same"; count.py earlier is the comparison for it.
#   RUN holds what net.sh and work.sh wrote, one file a shard: counters.*.txt, chains.*.txt, from.*.txt and nets.*.txt from net.sh;
#   work-chains.*.txt, shaken.*.txt, listed.*.txt and shook.*.txt from work.sh. Each is compared, sorted, with the output kept here.
set -u
run=$1 here=$(dirname "$0")
same() { # NAME, lines of the new run on stdin, FILE and optional pattern of the kept lines
    LC_ALL=C sort > "$run/new"
    if [ $# -eq 3 ]; then grep "$3" "$2" | LC_ALL=C sort > "$run/kept"; else LC_ALL=C sort "$2" > "$run/kept"; fi
    if cmp -s "$run/new" "$run/kept"; then echo "same $1 $(wc -l < "$run/new" | tr -d ' ')"; else echo "DIFFERENT $1"; fi
}
cat "$run"/counters.*.txt | same net-counters "$here/out-net-counters.txt"
cat "$run"/chains.*.txt | same net-chains "$here/out-net-chains.txt"
cat "$run"/from.*.txt | same net-from "$here/out-net-from.txt"
cat "$run"/nets.*.txt | same net-nets "$here/out-net-nets.txt"
cat "$run"/work-chains.*.txt | same work-chains "$here/out-work-chains.txt"
cat "$run"/shaken.*.txt | same work-shaken "$here/out-work-shaken.txt"
cat "$run"/listed.*.txt | grep '^[AFG] ' | same work-listed-A-F-G "$here/out-work-listed.txt" '^[AFG] '
cat "$run"/listed.*.txt | grep '^D ' | same contract-shares "$here/out-contract-shares.txt"
cat "$run"/shook.*.txt | grep '^S ' | same contract-shook-S "$here/out-contract-shook.txt" '^S '
rm -f "$run/new" "$run/kept"
