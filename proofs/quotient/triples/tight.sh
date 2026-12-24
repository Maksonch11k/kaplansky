#!/usr/bin/env bash
set -euo pipefail
unset SEC PYTHONOPTIMIZE
cd "$(dirname "$0")"
src=$(realpath ../../adjacent)
(cd "$src";sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp test.cpp generate.py tight.py inputs8 expected8 "$d"
cd "$d"
g++ -std=c++17 -O3 -I"$src/frozen63" test.cpp -o test
python3 -B generate.py tight
./test <jobs >open
python3 -B tight.py
cmp inputs inputs8
g++ -std=c++17 -O3 -DROWS=7 -DCOLS=10 -I"$src/frozen63" "$src/residual.cpp" -o residual
./residual <inputs |tee log
cut -d' ' -f1-8 log |cmp - expected8
