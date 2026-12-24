#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -f -- "$d/solver" "$d/oracle" "$d/moves" "$d/rewrite" "$d/boundary"; rmdir -- "$d"' EXIT
cxx=${CXX:-g++}
"$cxx" -std=c++17 -O3 -I../native src/proof.cpp -o "$d/solver"
"$cxx" -std=c++17 -O2 -I../native -Isrc tests/moves.cpp -o "$d/moves"
cat tests/all.in tests/blind.in ../lab/results64/joint64/{selected,5x14,8x8,extra}.in | "$d/moves" >&2
"$cxx" -std=c++17 -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I../native -Isrc tests/oracle.cpp -o "$d/oracle"
"$d/oracle" >&2
"$cxx" -std=c++17 -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I../native -Isrc tests/boundary.cpp -o "$d/boundary"
"$d/boundary" >&2
"$cxx" -std=c++17 -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I../native -Isrc tests/rewrite.cpp -o "$d/rewrite"
"$d/rewrite" >&2
python3 -B tests/validate.py "$d/solver"
