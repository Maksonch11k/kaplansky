#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$1
while read -r i a b c r s t j;do
 f="$d/$i.$a.$b.$c.$r.$s.$t.$j"
 if [[ -f "$f.ok" ]];then continue;fi
 if ! mkdir "$f.lock" 2>/dev/null;then continue;fi
 echo "$i $a $b $c" | R="$r" S="$s" T="$t" "$d/anchor" 0 > "$f.log"
 awk 'NR==1{if($2!=1||$8!=0||$9!=0)exit 1}END{if(NR!=1)exit 1}' "$f.log"
 touch "$f.ok";rmdir "$f.lock"
done < jobs
