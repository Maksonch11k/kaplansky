#!/usr/bin/env bash
# Run only in Linux, using a fresh temporary directory.
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -f -- "$d/check" "$d/geometry" "$d/order"; rmdir -- "$d"' EXIT
g++ -O1 -std=c++17 -pthread -I../native check.cpp -o "$d/check"
python3 -B check.py "$d/check"
g++ -O2 -std=c++17 -pthread -I../native order_test.cpp -o "$d/order"
"$d/order"
g++ -O2 -std=c++17 -pthread -DNDEBUG -DTINY_LAB -I../native cycles.cpp -o "$d/geometry"
python3 -B geometry.py "$d/geometry"
python3 -B petersen.py "$d/geometry"
python3 -B cycle4.py
cmp cycle5_id.hpp pentagon/cycle5_id.hpp
python3 -B pentagon/check.py
(cd pentagon/longer; python3 -B inverse.py; python3 -B verify.py)
if [[ "${1:-}" = --nauty ]]; then
  for n in 11 12 13; do nauty-geng -ct -d3 -D4 "$n" | python3 -B pentagon/angle.py "$n"; done
fi
python3 -B check_full.py "$PWD/search64"
