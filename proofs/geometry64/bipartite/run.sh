#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dst=$(mktemp -d ./recheck.XXXXXXXX)
echo "$dst"
g++ -O3 -std=c++17 -DNDEBUG -I../t0to2/native bipartite.cpp -o "$dst/check"
for i in 0 1 2;do
 (res=0; "$dst/check" "$i" 3 "$dst/$i.bin" 2> "$dst/$i.log" || res=$?; echo "$res" > "$dst/$i.status") &
done
wait
python3 -B check.py "$dst"
