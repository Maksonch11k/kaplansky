#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
unset SEC PYTHONOPTIMIZE
sha256sum --quiet -c frozen63.sha256
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -DROWS=5 -DCOLS=12 -O3 -Ifrozen63 residual.cpp -o "$d/verify"
python3 -B jobs.py | "$d/verify" | tee "$d/log"
awk 'NF!=9 || $7!=0 || $8!=0 {exit 1}' "$d/log"
cut -d' ' -f1-8 "$d/log" | cmp - expected
