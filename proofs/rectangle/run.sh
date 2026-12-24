#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
dir=${1:-$(mktemp -d)}
mkdir -p "$dir"
dir=$(realpath "$dir")
echo "Results in $dir"
if [[ -f "$dir/search.log" ]];then echo "Use a fresh directory" >&2;exit 1;fi
lib=../noCommon/native
if [[ ! -d "$lib" ]];then lib=../../noCommon/native;fi
for name in xtrie join;do
 g++ -std=c++17 -O3 -march=native -I"$lib" "$name.cpp" -o "$dir/$name"
done
export LC_ALL=C
for path in catalogue/*.dat;do
 name=${path##*/o-}; n=${name%-*}; e=${name##*-};e=${e%.dat}
 start=-1;if [[ "$n" == 11 ]];then start=0;fi
 "$dir/xtrie" "$n" "$start" "$((n-1))" 0 <"$path" >>"$dir/components.raw" 2>"$dir/progress"
 awk -v e="$e" '$1!="graphs"{sub(/^([0-9]+)/,$1" "e);print}' "$dir/progress" >>"$dir/search.log"
done
python3 -B merge.py "$dir" >"$dir/join.dat"
"$dir/join" <"$dir/join.dat" |tee "$dir/join.log"
