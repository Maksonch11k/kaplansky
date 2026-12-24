#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
for s in tblock tchart tj sieve; do
   g++ -std=c++17 -O3 "$s.cpp" -o "$d/$s"
done
{
  "$d/tblock" 2 9 > "$d/two"
  "$d/tchart" 140 < "$d/two"
  "$d/tblock" 4 7 > "$d/four"
  "$d/tj" < "$d/four" > "$d/triples"
  "$d/sieve" < "$d/triples" > "$d/colors"
  cd "$d"
  sha256sum two four triples colors
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
