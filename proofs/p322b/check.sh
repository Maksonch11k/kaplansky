#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
for s in tblock tj sieve; do
   g++ -std=c++17 -O3 "$s.cpp" -o "$d/$s"
done
{
  cd "$d"
  for j in 3 4 5 6 7 8 9; do
     c=$((12-j))
     if [[ $j = 3 ]]; then c=5; fi
     if [[ $j = 4 ]]; then c=6; fi
     ./tblock "$j" "$c" >"s$j" 2>stats
  done
  cat s? | ./tj 18 >j18
  ./sieve <j18 >c18
  test ! -s c18
  sha256sum s? j18 c18
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
