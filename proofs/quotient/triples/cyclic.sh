#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -O3 portsC.cpp -o "$d/ports"
python3 -B cyclic.py >"$d/check"
cmp "$d/check" expectedC
for triple in '27 7 6 2' '27 11 5 2' '3 91 4 2' '23 7 5 3' '23 11 5 3'; do
    "$d/ports" $triple >"$d/result" 2>"$d/progress"
    test ! -s "$d/result"
    echo "Verified $triple"
done
