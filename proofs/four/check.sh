#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
sha256sum --quiet -c manifest.sha256
python3 -B check.py
if [[ ${1:-} == --full ]];then
 d=$(mktemp -d)
 trap 'rm -rf "$d"' EXIT
 lib=../noCommon/native
 if [[ ! -d "$lib" ]];then lib=../../noCommon/native;fi
 for s in ../six/classic.cpp ../five/sym.cpp split.cpp;do g++ -std=c++17 -O3 -march=native -I"$lib" "$s" -o "$d/$(basename "$s" .cpp)";done
 run_case(){
   local f=$1 n k b t _ program
   IFS=. read -r n k b t _ <<<"$(basename "$f")"
   if [[ $b == 0 ]];then program=classic;elif [[ $t == 0 ]];then program=sym;else program=split;fi
   "$d/$program" 0 "$k" "$n" "$b" "$t" >"$d/$(basename "$f")" 2>&1
   cat "$d/$(basename "$f")"
 }
 workers=${WORKERS:-1}
 [[ $workers =~ ^[1-9][0-9]*$ ]]
 pids=()
 for f in logs/*.log;do
   if (( ${#pids[@]}>=workers ));then wait "${pids[0]}";pids=("${pids[@]:1}");fi
   run_case "$f" &
   pids+=("$!")
 done
 for pid in "${pids[@]}";do wait "$pid";done
 python3 -B check.py "$d"
fi
