#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sha256sum --quiet -c manifest.sha256
lib=../noCommon/native
if [[ ! -d "$lib" ]];then lib=../../noCommon/native;fi
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
g++ -std=c++17 -O3 -march=native -I"$lib" classic.cpp -o "$d/solver"
for i in {7..2};do
 "$d/solver" 0 "$i" 6 > "$d/$i.log" 2>&1
 cat "$d/$i.log"
 for f in logs/"$i".log "$d/$i.log";do
  awk -v k="$i" 'NR==1{if($5!=k||$6!="complete"||$9!=0)exit 1;$10=0}NR==2{if($1!="shorts"||$2!=0)exit 1}{print}END{if(NR!=2)exit 1}' "$f" > "$d/$(basename "$(dirname "$f")").txt"
 done
 cmp "$d/logs.txt" "$d/$(basename "$d").txt"
done
