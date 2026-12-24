#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
for s in gen merge pilot;do g++ -std=c++17 -O3 -march=native "$s.cpp" -o "$d/$s"; done
unset PYTHONOPTIMIZE
python3 -B mkinput.py | "$d/gen" > "$d/ufile" 2> "$d/shapes.log"
"$d/merge" < "$d/ufile" > "$d/utrip" 2> "$d/triples.log"
(cd "$d" && sha256sum ufile utrip) | diff -u hashes.txt -
cat "$d/triples.log"
"$d/pilot" "$d/utrip" 1 < "$d/ufile" > "$d/results.txt" 2> "$d/full.log"
test ! -s "$d/results.txt"
diff -u full.log "$d/full.log"
tail -14 "$d/full.log"
