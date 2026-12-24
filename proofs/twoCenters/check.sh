#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
sha256sum --quiet -c manifest.sha256
python3 -B verify.py
if [[ ${1:-} == --full ]];then
 workers=${WORKERS:-1}
 [[ $workers =~ ^[1-9][0-9]*$ ]]
 d=$(mktemp -d)
 echo "Working directory $d"
 g++ -std=c++17 -O3 -march=native -Inative -include src/guard.hpp src/anchor.cpp -o "$d/anchor.base"
 cp -r src native six "$d/"
 patch -s -d "$d" -p1 < fast.patch
 sed 's/++work\[k\];/++work[k];if(k>=10)return;/' "$d/src/anchor.cpp" > "$d/src/pilot.cpp"
 for f in pilot anchor;do
   g++ -std=c++17 -O3 -march=native -I"$d/native" -include "$d/src/guard.hpp" "$d/src/$f.cpp" -o "$d/$f.fast"
 done
 python3 -B rotate.py "$d/pilot.fast" < jobs > "$d/actual"
 cmp actual "$d/actual"
 cp dispatch "$d/anchor"
 chmod +x "$d/anchor"
 pids=()
 for ((i=0;i<workers;++i));do bash run.sh "$d" & pids+=("$!");done
 for pid in "${pids[@]}";do wait "$pid";done
 python3 -B verify.py "$d"
fi
