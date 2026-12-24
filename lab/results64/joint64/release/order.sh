#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
d=$(cd "$here/../../../.." && pwd)
out=$(mktemp -d)
echo "Results $out"
for mode in base final; do
  mkdir -p "$out/$mode/native" "$out/$mode/joint64/src"
  cp "$d"/native/*.hpp "$out/$mode/native/"
  cp "$d"/joint64/src/{proof.cpp,batch.hpp,adjust.hpp} "$out/$mode/joint64/src/"
done
patch --fuzz=0 -R -p1 -d "$out/base" < "$here/order.patch"
for mode in base final; do
  g++ -std=c++17 -O3 -I"$out/$mode/native" "$out/$mode/joint64/src/proof.cpp" -o "$out/$mode/proof"
done
cat "$here"/../{8x8,square2,square3}.in >"$out/all.in"
for tag in final1 base1 base2 final2; do
  nice -n18 "$out/${tag%?}/proof" 30000000 <"$out/all.in" >"$out/$tag.abba"
done
for mode in final base; do
  nice -n18 "$out/$mode/proof" 30000000 <"$here/independent.in" >"$out/$mode.ind"
done
python3 -B "$here/order.py" "$out"
