#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
src=$(realpath ../../adjacent)
(cd "$src";sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp bip5.cpp test.cpp generate.py rank23.py expected "$d"
cd "$d"
g++ -std=c++17 -O3 bip5.cpp -o bip5
g++ -std=c++17 -O3 -I"$src/frozen63" test.cpp -o test
{
 ./bip5|tail -1
 python3 -B rank23.py
 python3 -B generate.py
 ./test <jobs
} | tee log
cmp log expected
