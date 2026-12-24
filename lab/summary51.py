"""Sum medians of repeated runs between identical cursor boundaries."""
from collections import defaultdict
from statistics import median
import json
from pathlib import Path
import sys
groups=defaultdict(lambda:defaultdict(list))
base=Path(__file__).parent
files=sys.argv[1:] or [base/'tails-windows.jsonl',base/'comparison51.jsonl',base/'active51.jsonl']
for path in files:
 for line in Path(path).read_text(encoding='utf-8-sig').splitlines():
  r=json.loads(line)
  if 'version' not in r:
   r.update(version={'44':'4.4.0','5':'5.0.0','51':'5.1.0'}[r['name']],name='tails',index=r['i'],cuts=r['stat'].get('byTail',0),probes=r['stat'].get('tailProbes',0))
  groups[r['name'],r['n'],r['m'],r['version']][r['index']].append(r)
for key,series in groups.items():
 assert all(sorted(row['round'] for row in a)==[0,1,2] for a in series.values())
 def total(field):return sum(median(row[field] for row in a) for a in series.values())
 print(*key,len(series),round(total('ms'),2),total('nodes'),total('cuts'),total('probes'))
 if key[0] in ('tails','active'):
  print('  ',[(r[0]['i'],round(median(t['ms'] for t in r),1),median(t['nodes'] for t in r))for r in series.values()])
