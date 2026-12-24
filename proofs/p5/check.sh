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
  for j in 1 2 3 4 5 6; do
    c=$((10-j))
    if [[ $j = 6 ]]; then c=2; fi
    ./tblock "$j" "$c" > "s$j"
    ./tchart 150 < "s$j" > "r$j"
  done
  cat r1 r2 r3
  cat s3 s4 s5 s6 | ./tj >joint
  ./sieve <joint >colors
  sha256sum s? r? joint colors
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
