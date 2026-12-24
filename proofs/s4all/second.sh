#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -O3 ports.cpp -o "$d/ports"
python3 -B tri.py >"$d/tri"
cmp "$d/tri" tri.log
python3 -B edges.py >"$d/edges"
cmp "$d/edges" edges.log
"$d/ports" 4 3 50 >"$d/results"
test ! -s "$d/results"
echo "Verified 48 moduli"
