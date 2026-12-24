import json
from pathlib import Path
for m in [24,28,30,32]:
 q=[]
 for name in ['cycles','final']:
  rows=[json.loads(path.read_text()) for path in sorted(Path('.').glob('pair-*-%d-%s.json'%(m,name)))]
  assert len(rows)==1+(m<30)
  assert len({r['checks'] for r in rows})==1
  assert all(r['status']=='excluded' and r['open']==0 and r['templates']==r['closed'] and not r['paused'] for r in rows)
  q.append([rows[0]['checks'],sum(r['seconds'] for r in rows)/len(rows)])
 x,y=q
 print('| 3×%d | %d | %d | %.3f | %.3f | %.3f× |'%(m,x[0],y[0],x[1],y[1],x[1]/y[1]))
for m in [22,24,26,28]:
 s,p=[json.loads(Path('%s-%d.json'%(nm,m)).read_text()) for nm in ['final-1','pool']]
 for k in ['templates','n','m','checks','open','closed','pairs','status','paused']:
  assert s[k]==p[k]
 assert p['issued']==p['finished']

import re
source=Path('../../../cycles/cycles.cpp').read_text()
for g in (5,6,7):
 part=source.split('if(g==%d){'%g)[1].split('preference[]=',1)[1].split('};',1)[0]
 codes=[int(x) for x in re.findall('[0-9]+',part)]
 costs=[]
 for line in Path('families-2-26.log').read_text().splitlines():
  if line.startswith('S '):
   h,code,cost=map(int,line.split()[1:])
   if h==g:costs.append((cost,code))
 assert codes==[code for cost,code in sorted(costs)]
