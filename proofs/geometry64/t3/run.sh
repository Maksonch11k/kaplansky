#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dst=${1:-$(mktemp -d ./verify.XXXXXXXX)}
mkdir -p "$dst"
echo "$dst"
sha256sum -c source.sha256 >/dev/null
python3 -B verify259.py dense259
g++ -O3 -std=c++17 -DNDEBUG -Inative trie.cpp -o "$dst/check"
one(){
 local z=$1 i=$2 f="$dst/$1-$2" res=0
 if [[ -f "$f.status" ]] && [[ $(cat "$f.status") == 0 ]] && [[ -f "$f.bin" && ! -s "$f.bin" ]] && grep -q '^k .* left 0 .* done 1$' "$f.log";then return;fi
 nice -n 12 "$dst/check" "$z" "dense259-$z.txt" "$i" 48 "$f.bin" 2>"$f.log" || res=$?
 echo "$res" > "$f.status"
 echo "$z $i $(grep '^k ' "$f.log" || echo FAIL)"
 ((res==0)) && [[ ! -s "$f.bin" ]] && grep -q '^k .* left 0 .* done 1$' "$f.log"
}
workers=${WORKERS:-5}
# Alternate cores so one expensive class cannot delay all the rest
for ((p=0;p<workers;++p)); do (
 for ((k=p;k<96;k+=workers)); do
    if ((k%2==0));then z=28894;else z=29327;fi
    one "$z" "$((k/2))" || exit 1
 done
) & done
wait
for z in 28894 29327; do
 for ((i=0;i<48;++i));do
   f="$dst/$z-$i"
   test "$(cat "$f.status")" = 0 && test -f "$f.bin" && test ! -s "$f.bin" && grep -q '^k .* left 0 .* done 1$' "$f.log" || exit 1
 done
done
