#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
sha256sum --quiet -c manifest.sha256
dir=$(mktemp -d)
echo "Temporary directory $dir"
g++ -std=c++17 -O3 xcheck.cpp -o "$dir/audit"
"$dir/audit" catalogue/*.dat |python3 -B xcount.py
python3 -B audit.py
python3 -B combine.py logs >"$dir/join.dat"
lib=../noCommon/native
if [[ ! -d "$lib" ]];then lib=../../noCommon/native;fi
g++ -std=c++17 -O3 -march=native -I"$lib" checkjoin.cpp -o "$dir/join"
"$dir/join" <"$dir/join.dat"|tee "$dir/join.log"
cmp "$dir/join.log" logs/join.log
if [[ ${1:-} == --full ]];then
 g++ -std=c++17 -O3 -march=native -I"$lib" xpaired.cpp -o "$dir/solver"
 python3 -B tasks.py >"$dir/tasks"
 pids=()
 for ((i=0;i<${WORKERS:-1};++i));do bash runone.sh "$dir" & pids+=("$!");done
 for p in "${pids[@]}";do wait "$p";done
 python3 -B collect.py "$dir"
 cmp logs/components.raw "$dir/components.raw"
 awk '{$13=0;print}' logs/search.log >"$dir/a"
 awk '{$13=0;print}' "$dir/search.log" >"$dir/b"
 cmp "$dir/a" "$dir/b"
fi
