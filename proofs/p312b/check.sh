#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
for s in tblock tj sieve; do
   g++ -std=c++17 -O3 "$s.cpp" -o "$d/$s"
done
{
  python3 abelian.py
  cd "$d"
  ./tblock 4 10 >s4
  ./tblock 6 10 >s6
  cat s4 s6 | ./tj 14 >j14
  ./sieve <j14 >c14
  test ! -s c14
  sha256sum s4 s6 j14 c14
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
