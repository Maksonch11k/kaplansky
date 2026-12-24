#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset SEC
src=../adjacent
(cd "$src"; sha256sum --quiet -c frozen63.sha256)
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -DROWS=7 -DCOLS=10 -O3 -I"$src/frozen63" "$src/residual.cpp" -o "$d/verify"
python3 -B in.py | "$d/verify" | tee "$d/log"
cut -d' ' -f1-8 "$d/log" | cmp - expected
