#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
for s in tblock tchart; do
   g++ -std=c++17 -O3 "$s.cpp" -o "$d/$s"
done
{
  "$d/tblock" 2 7 4 > "$d/shapes"
  "$d/tchart" 150 4 < "$d/shapes"
  grep -F ' | 0:7 2:9 5:0 9:4' "$d/shapes"
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
