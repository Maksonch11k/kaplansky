"""One v6.2.1 DFS per star, three runs of the separate F2 DFS."""
from pathlib import Path
from statistics import median
import json
if not __debug__:raise SystemExit("Enable assertions")
d=Path(__file__).resolve().parent
def read(f):return [json.loads(l)for l in (d/f).read_text().splitlines()]
import sys
folder=sys.argv[1] if len(sys.argv)>1 else 'dehn'
data=[]
for name,base,count in [('all','old62',12),('blind','blind62',8),('selected','selected62',32)]:
    rows=read(base+'.jsonl')
    trials=[read(f'{folder}/{name}-{r}.jsonl') for r in range(1,4)]
    orig=((d if name=='selected' else d.parents[2]/'joint64/tests')/(name+'.in')).read_text().splitlines()
    assert len(rows)==len(orig)==count and all(len(a)==count for a in trials)
    for k,line in enumerate(orig):
        n,m,i,degree,*edges=map(int,line.split())
        assert n==degree and 4*n==len(edges)
        old=rows[k]
        assert old['done'] and old['cursor'] is None and old['total']>0
        now=[r[k] for r in trials]
        for x in [old]+now:assert (x['n'],x['m'],x['i'])==(n,m,i) and x['cpu']>0
        for x in now:
            assert x['edges']==edges and x['excluded'] and x['open']==0
            assert x['nodes']>0 and x['reason']=='closed'
        assert len({(x['nodes'],x['probes']) for x in now})==1
        data.append((name,n,i,old['cpu'],[x['cpu']for x in now]))
        print(n,m,i,round(old['cpu'],4),round(median(data[-1][-1]),4),round(old['cpu']/median(data[-1][-1]),2))
assert len(set((x[1],x[2]) for x in data))==52
def total(name,rows):
    a=sum(x[3] for x in rows)
    b=[sum(x[4][r]for x in rows)for r in range(3)]
    wins=sum(x[3]>median(x[4])for x in rows)
    print(name,len(rows),'wins',wins,'time',round(a,4),list(map(lambda x:round(x,4),b)),
          'median speed',round(a/median(b),2),'slowest',round(a/max(b),2),
          'median by star',round(median(x[3]/median(x[4])for x in rows),2))
total('first20',data[:20])
total('new32',data[20:])
total('new16-6',data[20:36])
total('new16-7',data[36:])
total('all52',data)
total('new32>1',[v for v,y in zip(data[20:],read('selected62.jsonl')) if y['total']>1])
for k in ('all','blind',6,7):total(str(k),[v for v in data if k in v[:2]])
total('without #1269',[v for v in data[:20] if v[2]!=1269])
if folder=='dehn':
    checks=[]
    for r in range(1,4):
        rows=read(f'walk-{r}.jsonl')
        assert len(rows)==len(data)
        standalone=[x for f in ('all','blind','selected') for x in read(f'dehn/{f}-{r}.jsonl')]
        for v,x,y in zip(data,rows,standalone):
            assert (x['name'],x['n'],x['i'])==v[:3] and x['m']==y['m'] and x['edges']==y['edges']
            assert x['done'] and x['total']==1 and x['cpu']>=0
            if x['joint']:
                assert x['joint']==1 and x['nodes']==y['nodes'] and x['probes']==y['probes']
            else:assert x['nodes']==x['probes']==0
        checks.append(rows)
    joint=lambda z:[z[j]['joint'] for j in range(len(data))]
    assert joint(checks[0])==joint(checks[1])==joint(checks[2])
    print("Combined F2 roots",sum(joint(checks[0])),"of",len(data))
    comb=[(*v[:4],[t[k]['cpu']for t in checks])for k,v in enumerate(data)]
    total('combined20',comb[:20]);total('combined32',comb[20:]);total('combined52',comb)
    for n in (6,7):total(f'combined{n}',[v for v in comb if v[1]==n])
    total('combined>1',[v for v,y in zip(comb,read('old62.jsonl')+read('blind62.jsonl')+read('selected62.jsonl'))if y['total']>1])
