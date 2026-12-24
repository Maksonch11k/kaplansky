#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
target=${1:-$(mktemp -d)}
mkdir -p "$target"
echo "Results in $target"
for unit in double reroot commute_verify recheck;do
 g++ -std=c++17 -O3 -Inative "$unit.cpp" -o "$target/$unit"
done
"$target/double" >"$target/double.raw" 2>"$target/double.log"
"$target/reroot" <"$target/double.raw" >"$target/reroot.raw" 2>"$target/reroot.log"
"$target/commute_verify" <"$target/double.raw" >"$target/commute-covers.log"
python3 -B assemble.py "$target"
for f in double.raw reroot.raw reroot.log commute-covers.log cert.raw;do
 cmp "logs/$f" "$target/$f"
done
if [[ ${SEEDS_ONLY:-0} == 1 ]];then echo "C++ inputs verified";exit 0;fi
"$target/recheck" <"$target/cert.raw" >"$target/cert.log" 2>"$target/cert.time"
python3 -B verify_double.py "$target"
