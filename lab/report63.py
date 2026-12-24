"""Recompute the grouped measurements in RESULTS_RU.md from the raw records."""
from collections import defaultdict
from pathlib import Path
from statistics import median
import json,sys
base=Path(__file__).parent
def read(name):
    for line in (base/(name+'63.jsonl')).read_text().splitlines():
        yield json.loads(line)
def compare(series):
    for group,rounds in series.items():
        counts=[len(r[0]) for r in rounds.values()]
        assert len(set(counts))==1 and all(len(r[0])==len(r[1]) for r in rounds.values())
        def both(field):
            return [median(sum(t.get(field,0) for t in r[i]) for r in rounds.values()) for i in [0,1]]
        a,b=both('ms')
        print(group, len(rounds),counts[0],*(round(v,2) for v in [a,b,a/b]),*both('nodes'),*both('directTrials'))
def group():
    return defaultdict(lambda:defaultdict(lambda:[[],[]]))
def shape(x):
    return str(x['n'])+'x'+str(x['m'])
data=group()
individual=group()
extended='--extended' in sys.argv
audit='--audit' in sys.argv
for x in read('auditWin' if audit else 'extendedWin' if extended else 'pairedWin' if '--windows' in sys.argv else 'paired'):
    assert x['oldRun']['input']==x['nowRun']['input']
    for i,side in enumerate(('oldRun','nowRun')):
        v=x[side]
        assert not v['open']
        for target,key in [(data,shape(x)),(data,'all'),(individual,(x['set'],x['index'],shape(x)))]:
            target[key][x['round']][i].append(v)
print('suite rounds intervals ms_old ms_new speedup nodes_old nodes_new direct_old direct_new')
compare(data)
out=[]
for k,rounds in individual.items():
    a,b=[median(r[i][0]['ms'] for r in rounds.values()) for i in [0,1]]
    out.append((a/b,k,a,b,rounds[0][0][0]['nodes'],rounds[0][1][0]['nodes']))
print('total',len(out),'slower',sum(x[0]<1 for x in out),'median ratio',round(median(x[0] for x in out),3))
print('slowest and fastest',sorted(out)[:3],sorted(out)[-3:])
if audit or extended or '--windows' in sys.argv:sys.exit(0)
for name in ['workers','full','reduce']:
    if not (base/(name+'63.jsonl')).exists():continue
    print(name)
    data=group()
    hashes=defaultdict(set)
    for x in read(name):
        i=['6.2.1','6.3.0'].index(x['version'])
        assert not x.get('open',0)
        if name=='reduce':
            hashes[x['stage']].add((x['sha'],x['ok'],x.get('deleted')))
            keys=[x['stage']]
        else:
            keys=[shape(x)]
            if name=='workers':keys.extend([x['source'],'all'])
        for key in keys:
            data[key][x['round']][i].append(x)
    compare(data)
    for k,H in hashes.items():
        print(k,'distinct outputs',len(H),sorted((ok,d) for _,ok,d in H))
