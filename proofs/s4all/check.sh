#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
g++ -std=c++17 -O3 ports.cpp -o "$d/ports"
"$d/ports" 3 4 30 >"$d/log"
cmp "$d/log" e3
wc -l "$d/log"
