#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
for s in tblock tchart multi; do
   g++ -std=c++17 -O3 "$s.cpp" -o "$d/$s"
done
{
  for j in {5..14}; do
    for v in 1 2 3; do
       if ((j%2==0 && v!=2)); then continue; fi
       c=$((9-j%2-v))
       echo "case $j $v $c"
       "$d/tblock" "$v" "$c" "$j" > "$d/shapes"
       "$d/tchart" 180 "$j" < "$d/shapes"
    done
  done
  python3 -B lattice.py > "$d/in"
  "$d/multi" < "$d/in" > "$d/rem"
  cd "$d"
  wc -l in rem
  LC_ALL=C sort -u rem
} 2>&1 | tee "$d/log"
cmp "$d/log" expected.log
