#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -O3 ports7.cpp -o "$d/ports"
python3 -B seven.py >"$d/seven"
cmp "$d/seven" seven.log
"$d/ports" 15 2 24 >"$d/15"
"$d/ports" 23 2 32 >"$d/23"
test ! -s "$d/15"
test ! -s "$d/23"
echo "Verified 23+31 moduli"
