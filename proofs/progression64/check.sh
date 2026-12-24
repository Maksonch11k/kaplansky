#!/usr/bin/env bash
set -euo pipefail
unset PYTHONOPTIMIZE
cd "$(dirname "$0")"
sha256sum --quiet -c manifest.sha256
root=$PWD
d=$(mktemp -d)
echo "Temporary directory $d"
for p in t3s unlinked; do
    g++ -std=c++17 -O3 -I../rectangle -I../noCommon/native "$p.cpp" -o "$d/$p"
done
cd "$d"
python3 -B "$root/small.py"
python3 -B "$root/disconnected.py"
python3 -B "$root/check.py" "$root/connected.log"
./unlinked <unlinked.in |tee replay.log
cmp replay.log "$root/unlinked.log"
if [[ ${1:-} == --full ]];then
    K=${2:-1}
    [[ "$K" =~ ^([1-9]|[12][0-9]|3[012])$ ]] || exit 1
    for ((j=0; j<K; ++j)); do
        awk -v j="$j" -v k="$K" '$1%k==j' small >"in$j"
        ./t3s 15000000 <"in$j" >"out$j" &
        pid[j]=$!
    done
    for ((j=0; j<K; ++j)); do wait "${pid[j]}"; done
    cat out* |sort -n >connected.log
    python3 -B "$root/check.py" connected.log
fi
