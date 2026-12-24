#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -O3 abelian.cpp -o "$d/abelian"
"$d/abelian" | python3 abelian.py | tee "$d/log"
cmp "$d/log" abelian.log
