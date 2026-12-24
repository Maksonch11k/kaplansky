#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dir=$(mktemp -d)
echo "Independent outputs in $dir"
cp balance.py audit_cycles.py "$dir/"
(cd "$dir"; python3 -B balance.py; python3 -B audit_cycles.py)
cmp five.txt "$dir/five.txt"
for name in unsorted raw5; do
  g++ -O3 -std=c++17 -I../../native "$name.cpp" -o "$dir/$name"
  "$dir/$name" <five.txt >"$dir/$name.log"
done
grep '^4 x 14 families 2178 nodes 4673140 cpu ' "$dir/unsorted.log"
grep '^4 x 15 families 2838 nodes 12640730 cpu ' "$dir/unsorted.log"
grep '^321 nodes .* total 883573 cpu ' "$dir/raw5.log"
