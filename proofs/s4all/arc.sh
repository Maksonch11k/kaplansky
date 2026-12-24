#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
unset SEC
sha256sum --quiet -c frozen63.sha256
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -DCOLS=12 -DROWS=6 -O3 -Ifrozen63 arc.cpp -o "$d/verify"
cp beta5.py job4.py arc_inputs.sha256 "$d"
(cd "$d" && python3 -B job4.py && sha256sum --quiet -c arc_inputs.sha256 && cat arc8 arc7 arc6 arc5 arc4 arc3 > all && test "$(wc -l < all)" = 486942)
"$d/verify" <"$d/all" | tee "$d/log"
cut -d' ' -f1-6 "$d/log" | cmp - expected_arc
echo "Verified 486942 input lines"
