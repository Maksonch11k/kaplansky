#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/src"
d=$(mktemp -d)
trap 'rm -f -- "$d/solver"; rmdir -- "$d"' EXIT
"${CXX:-g++}" -std=c++17 -O3 -I../../native proof.cpp -o "$d/solver"
"$d/solver" "${1:-30000000}"
