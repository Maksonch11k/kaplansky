#!/usr/bin/env bash
set -euo pipefail
unset SEC PYTHONOPTIMIZE
cd "$(dirname "$0")"
src=$(realpath ../../adjacent)
(cd "$src";sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp ../four/matrices.py fast.cpp jobs.py add.cpp reduce7.py convert.py expected* "$d"
cd "$d"
g++ -std=c++17 -O3 -I"$src/frozen63" fast.cpp -o fast
sed '/^int main()/,$d' fast.cpp >cut.hpp
g++ -std=c++17 -O3 -I"$src/frozen63" add.cpp -o add
python3 -B jobs.py
./fast <all >full 2>stats
cmp stats expected_stats
./add <full >final 2>add_stats
cmp add_stats expected_add
python3 -B convert.py <final
sha256sum -c expected_sha
g++ -std=c++17 -O3 -DROWS=7 -DCOLS=10 -I"$src/frozen63" "$src/residual.cpp" -o residual
./residual <inputs |tee log
cut -d' ' -f1-8 log |cmp - expected_log

