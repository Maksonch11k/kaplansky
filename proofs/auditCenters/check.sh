#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
base=../twoCenters
bash "$base/check.sh"
sha256sum --quiet -c manifest.sha256
python3 -B verify.py
if [[ ${1:-} != --full ]];then exit 0;fi
d=$(mktemp -d)
echo "Temporary build in $d"
cp -r "$base"/{native,six,src} "$d/"
patch -s -d "$d" -p1 < disable.patch
g++ -std=c++17 -O3 -march=native -I"$d/native" -include "$d/src/guard.hpp" "$d/src/anchor.cpp" -o "$d/verify"
python3 -B audit.py "$d/verify" "$d/log" compare
