#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
if [[ -d ../noCommon/native ]]; then fallback=../noCommon/native; else fallback=../../../../dense_6x10/general_turbo64_lab/proofs/noCommon/native; fi
native=${NATIVE:-$fallback}
t=$(mktemp -d)
out=${1:-$t/results}
mkdir "$out"
echo "Build $t  logs $out"
nice -n18 g++ -std=c++17 -O3 -I"$native" force.cpp -o "$t/force"
pids=()
for j in 0 1 2;do
  awk -v j="$j" '(NR-1)%3==j' k4.in > "$t/in$j"
  nice -n18 "$t/force" 30000000 <"$t/in$j" > "$out/part$j.log" 2>"$out/part$j.err" &
  pids+=("$!")
done
echo "${pids[@]}" > "$out/pids"
fail=0
for pid in "${pids[@]}";do wait "$pid" || fail=1;done
python3 -B check.py "$out"
exit "$fail"
