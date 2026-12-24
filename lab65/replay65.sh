#!/bin/bash
# Linux only. Fixed original inputs with three distinct Node-API contexts.
set -euo pipefail
cd "$(dirname "$0")"
target=$(mktemp -d "$PWD/results.XXXXXX")
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
export KAP_CLOSURES65=1 KAP_MINING65=2 KAP_PROJECT65=0 KAP_GAPS65=0 KAP_REQUIRE_NATIVE=1
export NODE_NO_WARNINGS=1
unset RESTART NOCATALOG FIRST COUNT
for v in ref local bank;do
  mkdir "$scratch/$v"
  cp -r ../engine ../transfer ../build.cjs ../package.json "$scratch/$v/"
  if [[ $v == ref ]];then
    cp -r native64 "$scratch/$v/native"
    (cd "$scratch/$v" && nice -n18 node build.cjs)
  else
    cp -r ../native "$scratch/$v/native"
  fi
done
for r in 1 2 3;do
  echo "Pass $r/3"
  VARIANTS=0,0,2 REVERSE=$((r-1)) nice -n18 node run.cjs stars "$scratch/ref" "$scratch/local" "$scratch/bank" >"$target/scale-$r.jsonl"
done
python3 -B - "$target" <<'PY'
import json,sys,statistics
from pathlib import Path
from statistics import median
t=[]
for j in range(1,4):
 rows=lambda f:[json.loads(s) for s in open(f)]
 file=f'scale-{j}.jsonl'
 old=rows(Path('logs')/file)
 now=rows(Path(sys.argv[1])/file)
 def counters(x):
  return tuple(x.get(k) for k in ['v','pos','digest','steps','jointNodes','byJoint','jointProbes','learn'])
 if len(now)!=771 or list(map(counters,old))!=list(map(counters,now)):raise SystemExit('counter mismatch')
 t.append([sum(x['cpu']for x in now if x['v']==v and not x.get('init'))/1000 for v in range(3)])
print(t)
a,b,c=map(median,zip(*t))
print('6.4 %.3f, local %.3f (%.4fx), bank %.3f (%.4fx)'%(a,b,a/b,c,a/c))
print(sys.argv[1])
PY
