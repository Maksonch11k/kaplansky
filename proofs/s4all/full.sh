#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
unset SEC
bash check.sh
sha256sum --quiet -c frozen63.sha256
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -DCOLS=12 -O3 -Ifrozen63 blocks.cpp -o "$d/verify"
for args in "4 4 0 0" "2 2 3 0" "3 2 1 1"; do
    echo "$args" | "$d/verify"
done | tee "$d/log"
cut -d' ' -f1-14 "$d/log" | cmp - expected
echo "Verified three configurations"
