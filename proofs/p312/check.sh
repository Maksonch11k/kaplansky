#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
for s in tblock tchart tj sieve; do
   g++ -std=c++17 -O3 "$s.cpp" -o "$d/$s"
done
{
  cd "$d"
  ./tblock 2 10 >s2
  ./tchart 150 <s2 >r2
  test ! -s r2
  ./tblock 4 10 >s4
  ./tj 12 <s4 >joint
  ./sieve <joint >colors
  sha256sum s2 s4 joint colors
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
