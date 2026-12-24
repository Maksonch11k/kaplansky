#!/usr/bin/env bash
# Run reproduce_double.sh before this script to repeat the auxiliary lemma.
set -euo pipefail
cd "$(dirname "$0")"
dir=${1:-$(mktemp -d)}
mkdir -p "$dir"
dir=$(realpath "$dir")
echo "Results in $dir"
if [[ -e "$dir/pieces" || -e "$dir/norm2.log" ]];then echo "Use a fresh directory" >&2;exit 1;fi
for name in lone klein split1013;do
 g++ -std=c++17 -O3 -Inative "$name.cpp" -o "$dir/$name"
done
python3 -B norm_inputs.py "$dir" >"$dir/config"
cmp logs/norm-config.log "$dir/config"
export V=0 C=1 W=1 MODE=3
awk '$3==3 && $2==2 {print $1}' logs/reroot.raw|while read -r h;do
 echo l$h
 nice -n16 "$dir/lone"<"$dir/n$h"
done >"$dir/norm2.log"
for h in 983 974 979 995 1003 968 998;do
 echo l$h
 nice -n16 "$dir/lone"<"$dir/n$h"
done >"$dir/norm3.log"
for h in 967 997 1010 1016;do
 echo l$h
 STOP=5 STEP=1 OFFSET=0 SEC=0 NF=7 nice -n16 "$dir/klein"<"$dir/n$h"
done >"$dir/klein.log"
bash split1013.sh "$dir/pieces" "$dir"
python3 -B verify_lone.py "$dir"
