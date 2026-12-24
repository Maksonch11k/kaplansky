#!/usr/bin/env bash
# Independent enumeration of the 23 initial colourings of the Petersen graph.
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -f -- "$d/oracle" "$d/geometry" "$d/helper.cpp" "$d/ordered"; rmdir -- "$d"' EXIT
g++ -std=c++17 -O2 -pthread -I../native order_test.cpp -o "$d/oracle"
"$d/oracle"
g++ -std=c++17 -O2 -pthread -I../native -DTINY_LAB cycles.cpp -o "$d/geometry"
python3 -B petersen_check.py "$d/geometry" full
sed 's/#if !defined(TINY_LAB) \&\& !defined(CYCLES64_NO_ORDER)/#if !defined(CYCLES64_NO_ORDER)/' cycles.cpp > "$d/helper.cpp"
g++ -std=c++17 -O2 -pthread -I. -I../native -DTINY_LAB "$d/helper.cpp" -o "$d/ordered"
python3 -B petersen_check.py "$d/ordered"
(cd ../lab/results64/order; python3 -B results.py)
