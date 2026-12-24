#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
src=$(realpath ../../adjacent)
(cd "$src";sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp matrices.py factor.py final.py cut.cpp expected5 "$d"
cd "$d"
g++ -std=c++17 -O3 -I"$src/frozen63" cut.cpp -o cut
python3 -B matrices.py five >jobs
test "$(wc -l <jobs)" = 87
./cut <jobs >out5 2>stats
grep -x '40655007 96' stats
cmp expected5 out5
python3 -B factor.py <out5 >counts
grep -Fx '[(-1, 4), (3, 30), (4, 6), (99, 56)]' counts
python3 -B final.py
python3 -B matrices.py five more >jobs
test "$(wc -l <jobs)" = 31
./cut <jobs >out 2>stats
grep -x '3654439 0' stats
test ! -s out
