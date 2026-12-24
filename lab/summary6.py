from collections import defaultdict
from pathlib import Path
import json,sys
data=defaultdict(list)
src=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).with_name('workers6.jsonl')
for line in src.read_text('utf-8-sig').splitlines():
 t=json.loads(line)
 data[t['round'],t['n'],t['version']].append(t)
print('round n version count ms nodes hits matched early cold subsets trialHits sampled writes saved metrics')
for key,rows in data.items():
 assert len(rows)==(8 if key[1]==5 else 7)
 print(*key,len(rows),*[round(sum(r[f] for r in rows),2) for f in ('ms','nodes','hits','matched','early','cold','subsets','trialHits','sampled','writes','saved')],rows[-1].get('bank',{}))
