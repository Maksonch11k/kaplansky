#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
dst=${1:-$(mktemp -d ./recheck.XXXXXXXX)}
mkdir -p "$dst"
echo "$dst"
g++ -O3 -std=c++17 -DNDEBUG -Inative trie.cpp -o "$dst/check"
for p in 0 1 2 3;do
(
 for i in "$p" "$((p+4))" "$((p+8))" "$((p+12))";do
  for z in 28894 29327;do
   f="$dst/$z-$i"
   res=0
   nice -n 10 "$dst/check" "$z" "$z.txt" "$i" 16 "$f.bin" 2>"$f.log" || res=$?
   echo "$res" > "$f.status"
   grep '^k ' "$f.log" || true
   if ((res));then echo "Check $f.log"; fi
  done
 done
) &
done
wait
for z in 28894 29327; do
 for ((i=0;i<16;++i));do
   f="$dst/$z-$i"
   test "$(cat "$f.status")" = 0 && test ! -s "$f.bin" && grep -q '^k .* left 0 .* done 1$' "$f.log" || exit 1
 done
done
