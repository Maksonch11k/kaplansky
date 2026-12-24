#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dir=$1
while read -r n e s p h;do
 f="$dir/$n.$e.$s.$p.$h"
 if [[ -f "$f.ok" ]];then continue;fi
 if ! mkdir "$f.lock" 2>/dev/null;then continue;fi
 "$dir/solver" "$n" "$s" "$p" "$h" 0 < "catalogue/o-$n-$((e-h)).dat" > "$f.out" 2>"$f.err"
 awk 'NR==2{if($5!=1||$10!=0)exit 1}END{if(NR!=2)exit 1}' "$f.err"
 touch "$f.ok"
 rmdir "$f.lock"
done <"$dir/tasks"
