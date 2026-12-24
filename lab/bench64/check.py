"""Recompute the reported timing balance and queue event from raw timestamps."""
from pathlib import Path
import json
root=Path(__file__).parent
def read(file):
 return [json.loads(x)for x in (root/file).read_text().splitlines()]
def close(a,b):
 assert abs(a-b)<0.06,(a,b)
verified=0
for name in ['matrix','wide','wide62','history','queue','sat','cap64','newqueue','newhistory']:
 for r in read(name+'.jsonl'):
  close(r['workers']+r['boundary']+r['waiting'],r['pool'])
  close(r['incoming']+r['dispatch']+r['transit'],r['waiting'])
  close(100*r['workers']/r['pool'],r['occupied'])
  close(100*r['cpu']/r['pool'],r['threadCPU'])
  close(100*r['run']/r['pool'],r['nativePct'])
  assert r['restore']+r['run']+r['callback']+r['setup']<=r['walk']+0.1
  assert r['saveWait']+r['reduceWait']<=r['waiting']+0.1
  if name=='matrix':continue
  prefix=name if name in ['wide','wide62','cap64'] else name+r['which']
  a=json.loads((root/(prefix+'.0.json')).read_text())
  log=a['log']
  assert sum(p['tests']for p in log)==r['checks']
  close(sum(p['end']-p['begin']for p in log),r['workers'])
  close(sum(p['cpu']for p in log),r['cpu'])
  for k in ['run','setup','restore','walk','callback']:
   close(sum(p[k]for p in log),r[k])
  for k in ['save','reduce']:
   close(sum(e['end']-e['begin']for e in a['events']if e['kind']==k),r[k])
  prev={}; gaps=[]
  for p in log:
   if p['tid']in prev:gaps.append((prev[p['tid']],p['begin']))
   prev[p['tid']]=p['end']
  close(sum(b-a for a,b in gaps),r['waiting'])
  for k in ['save','reduce']:
   close(sum(max(0,min(e['end'],y)-max(e['begin'],x))for e in a['events'] if e['kind']==k for x,y in gaps),r[k+'Wait'])
  verified+=1
a=json.loads((root/'cap64.0.json').read_text())
i=next(i for i,p in enumerate(a['log'])if p['saturated'])
p=a['log'][i];q=a['log'][i+1]
assert p['parts']==[[20,0,41584,4096]]and q['parts'][0][0]==20 and q['replays']==1
event=next(e for e in a['events']if e['kind']=='save'and e['begin']>=p['end'])
assert q['begin']<event['begin']<event['end']<q['end']
print('timing balance OK, raw logs:',verified,'gap, save delay, save time in ms:',*(round(v,2)for v in [q['begin']-p['end'],event['begin']-p['end'],event['end']-event['begin']]))
