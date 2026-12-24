#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dst=${1:-$(mktemp -d ./verify.XXXXXXXX)}
mkdir -p "$dst"
echo "$dst"
sha256sum -c source.sha256 >/dev/null
python3 -B verify.py narrow
g++ -O3 -std=c++17 -DNDEBUG -Inative solver.cpp -o "$dst/check"
unset COST PAUSE PRE
export dst
one(){
 local z=$1 i=$2 f="$dst/$1-$2" res=0
 if [[ -f "$f.status" ]] && [[ $(cat "$f.status") == 0 ]] && [[ -f "$f.bin" && ! -s "$f.bin" ]] && grep -q '^k .* left 0 .* done 1$' "$f.log";then return;fi
 nice -n 16 "$dst/check" "$z" "narrow-$z.txt" "$i" 48 "$f.bin" 2>"$f.log" || res=$?
 echo "$res" > "$f.status"
 echo "$z $i $(grep '^k ' "$f.log" || echo FAIL)"
 ((res==0)) && [[ ! -s "$f.bin" ]] && grep -q '^k .* left 0 .* done 1$' "$f.log"
}
export -f one
for ((i=0;i<48;++i));do for z in 29327 28894 31307 32530; do echo "$z $i";done;done | xargs -P "${WORKERS:-5}" -n2 bash -c 'one "$@"' _
for z in 28894 29327 31307 32530; do
 for ((i=0;i<48;++i));do
   f="$dst/$z-$i"
   test "$(cat "$f.status")" = 0 && test -f "$f.bin" && test ! -s "$f.bin" && grep -q '^k .* left 0 .* done 1$' "$f.log" || exit 1
 done
done
