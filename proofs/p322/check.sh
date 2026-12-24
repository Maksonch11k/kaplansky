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
  ./tblock 3 5 >s3
  ./tblock 4 6 >s4
  ./tblock 5 7 >s5
  ./tblock 6 6 >s6
  ./tblock 7 5 >s7
  ./tblock 8 4 >s8
  ./tblock 9 3 >s9
  for j in 12 14 16; do
    cat s? | ./tj "$j" >"j$j"
    ./sieve <"j$j" >"c$j"
    test ! -s "c$j"
  done
  sha256sum s? j?? c??
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
