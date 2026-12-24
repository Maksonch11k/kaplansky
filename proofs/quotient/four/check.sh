#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
src=$(realpath ../../adjacent)
(cd "$src";sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
cp matrices.py factor.py cut.cpp expected4 "$d"
cd "$d"
g++ -std=c++17 -O3 -I"$src/frozen63" cut.cpp -o cut
python3 -B matrices.py >jobs
test "$(wc -l <jobs)" = 12
./cut <jobs >out4 2>stats
grep -x '2014796 102' stats
cmp expected4 out4
python3 -B factor.py <out4 >counts
grep -Fx '[(2, 60), (3, 6), (99, 36)]' counts
