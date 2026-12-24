#!/usr/bin/env bash
set -euo pipefail
unset PYTHONOPTIMIZE
cd "$(dirname "$0")"
sha256sum --quiet -c manifest.sha256
d=$(mktemp -d)
trap 'rm -rf -- "$d"' EXIT
python3 -B profiles.py >"$d/input"
g++ -std=c++17 -O3 -I../../rectangle -I../../noCommon/native fullfour.cpp -o "$d/fullfour"
"$d/fullfour" <"$d/input" >"$d/run.log"
python3 -B check.py "$d/input" "$d/run.log"
sha256sum "$d/run.log" |cut -d' ' -f1 |cmp - expected.sha256
echo 'OK'
