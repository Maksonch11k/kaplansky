#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out=${1:?output directory}
dir=${2:?binary directory}
mkdir -p "$out"
for j in {0..47};do
 if [[ -e "$out/$j.log" ]];then continue;fi
 if ! mkdir "$out/$j.lock" 2>/dev/null;then continue;fi
 echo "$j"
 V=0 C=1 W=1 MODE=3 STOP=5 STEP=48 OFFSET=$j SEC=0 NF=7 nice -n 16 "$dir/split1013" <"$dir/n1013" >"$out/$j.tmp"
 grep -q '^abel ' "$out/$j.tmp"
 if grep -Eq 'incomplete|opens [1-9]|empty [1-9]' "$out/$j.tmp";then exit 1;fi
 mv "$out/$j.tmp" "$out/$j.log"
 rmdir "$out/$j.lock"
done
