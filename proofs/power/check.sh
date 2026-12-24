#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
sha256sum --quiet -c manifest.sha256
dir=$(mktemp -d)
echo "Temporary directory $dir"
lib=../noCommon/native
if [[ ! -d "$lib" ]];then lib=../../noCommon/native;fi
g++ -std=c++17 -O3 -march=native -I"$lib" audit.cpp -o "$dir/audit"
python3 -B forms.py >"$dir/forms"
"$dir/audit" <"$dir/forms"|tee "$dir/results"
cmp results.log "$dir/results"
