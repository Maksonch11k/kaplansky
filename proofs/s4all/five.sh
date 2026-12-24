#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
unset SEC
sha256sum --quiet -c frozen63.sha256
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -DCOLS=10 -DROWS=7 -O3 -Ifrozen63 fiveblocks.cpp -o "$d/verify"
cp beta5.py job5.py "$d"
(cd "$d" && python3 -B job5.py && cat five6 five5 five4 five3 five2 > all && test "$(wc -l < all)" = 93536)
"$d/verify" <"$d/all" | tee "$d/log"
cut -d' ' -f1-6 "$d/log" | cmp - expected511
echo "Verified 93536 inputs"
