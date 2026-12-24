from collections import defaultdict
from statistics import median
from pathlib import Path
import json,sys
s=defaultdict(lambda:defaultdict(list))
source=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name('workers56.jsonl')
for line in source.read_text(encoding="utf-8-sig").splitlines():
 t=json.loads(line)
 s[t['n'],t['m'],t['version']][t['round']].append(t)
for (n,m,v),rounds in s.items():
 assert sorted(rounds)==[0,1,2]
 assert all(len(rr)==(8 if n==5 else 7) for rr in rounds.values())
 ids=[[r['i'] for r in rr] for rr in rounds.values()]
 assert ids[1:]==ids[:1]*2
 print(n,m,v)
 for k in ('ms','nodes','learned','matched','archived'):
  values=[round(sum(r[k] for r in rr),2) for rr in rounds.values()]
  print(' ',k,values,median(values))
