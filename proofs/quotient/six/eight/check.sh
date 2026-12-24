#!/usr/bin/env bash
set -euo pipefail
unset SEC PYTHONOPTIMIZE
cd "$(dirname "$0")"
src=$(realpath ../../../adjacent)
(cd "$src";sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp ../../four/{factor,matrices}.py ../../seven/fast.cpp classify.py class16.py finish.py refine.py filter.cpp jobsA jobsB expected* stage.patch "$d"
cd "$d"
g++ -std=c++17 -O3 -I"$src/frozen63" fast.cpp -o fast
sed '/^int main()/,$d' fast.cpp >cut.hpp
g++ -std=c++17 -O3 -I"$src/frozen63" filter.cpp -o filter
patch -o stage.cpp "$src/residual.cpp" <stage.patch
g++ -std=c++17 -O3 -DROWS=6 -DCOLS=6 -I"$src/frozen63" stage.cpp -o stage
cat jobsA jobsB >jobs
for id in A B; do
    mkdir "$id"
    (
        cd "$id"
        ../fast <"../jobs$id" >raw
        python3 -B ../classify.py <raw
        ../stage <inputs >branches 2>stats
        python3 -B ../refine.py <branches >pruned
        ../filter <pruned >final
    )
done
cat A/final B/final >final
python3 -B class16.py <final
python3 -B finish.py
sha256sum -c expected_sha
g++ -std=c++17 -O3 -DROWS=6 -DCOLS=12 -I"$src/frozen63" "$src/residual.cpp" -o residual
./residual <remain >log
cut -d' ' -f1-8 log |cmp - expected_log

