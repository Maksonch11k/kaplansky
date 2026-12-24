#!/usr/bin/env bash
set -euo pipefail
unset SEC PYTHONOPTIMIZE
cd "$(dirname "$0")"
src=$(realpath ../../../adjacent)
(cd "$src";sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp ../../four/{factor,matrices}.py ../../seven/fast.cpp class6.py check.py jobs expected* trial.patch "$d"
cd "$d"
g++ -std=c++17 -O3 -I"$src/frozen63" fast.cpp -o fast
./fast <jobs >open9 2>stats
cmp stats expected_stats
python3 -B class6.py <open9
sha256sum -c expected_sha
patch -o trial.cpp "$src/residual.cpp" <trial.patch
g++ -std=c++17 -O3 -DROWS=6 -DCOLS=6 -I"$src/frozen63" trial.cpp -o trial
./trial <inputs >log
cut -d' ' -f1-8 log |cmp - expected_log
python3 -B check.py
