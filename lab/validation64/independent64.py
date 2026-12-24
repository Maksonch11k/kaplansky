"""Validate all cases and report the ratio of median total wall times."""
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path
from statistics import median
import json, sys

def digest(value):
    return sha256(json.dumps(value,separators=(',',':')).encode()).hexdigest()

def summarize(log,detail):
    with Path(log).open() as f:
        first=json.loads(next(f))
    source=next(p for p in Path(__file__).parent.glob('independent*64.json')
                if digest(json.loads(p.read_text())[first['index']])==first['input'])
    intervals=json.loads(source.read_text())[0]['from'] is None
    suite=json.loads(source.read_text())
    counts=Counter((x['n'],x['m']) for x in suite)
    assert counts=={(n,m):(3 if intervals else 5) for n in (8,10,12) for m in (n,n+2)}
    assert len({(x['n'],x['m'],x['i']) for x in suite})==len(suite)
    rows=defaultdict(dict)
    trials=defaultdict(list)
    binaries=set()
    for line in Path(log).read_text().splitlines():
        x=json.loads(line)
        i=x['index']
        t=suite[i]
        assert x['input']==digest(t) and all(t[k]==x[k] for k in ('n','m','i'))
        for c in (t['from'],t['until']):
            if c is not None:
                assert c['v']==4 and c['hash']==digest(['turbo4',t['n'],t['m'],t['E'],True,c['path']])
        if intervals:
            assert t['from'] is None
        else:
            lo=t['from']['path'][:]
            lo[-1]+=1
            assert lo==t['until']['path']
        for k in ('oldRun','nowRun'):
            r=x[k]
            assert r['ms']>0 and r['nodes']==r['stats']['tests'] and not r['stats']['open']
        binaries.add(tuple(x[k] for k in ('old','now','oldAddon','nowAddon','node')))
        row=rows[x['round']]
        assert i not in row
        row[i]=x
        trials[i].append(x)
    assert len(binaries)==1 and sorted(rows)==list(range(len(rows)))
    assert all(len(r)==len(suite) for r in rows.values())
    print(log,'rounds',len(rows),'count',len(suite))
    print('size   old_ms new_ms speed   old_nodes new_nodes  wins singletons')
    for dims in [*counts,None]:
        cases=[i for i,t in enumerate(suite) if dims is None or (t['n'],t['m'])==dims]
        def totals(k,metric):
            return median(sum(row[i][k][metric] for i in cases) for row in rows.values())
        old,now=[totals(k,'ms') for k in ('oldRun','nowRun')]
        nodes=[totals(k,'nodes') for k in ('oldRun','nowRun')]
        wins=single=0
        report=[]
        for i in cases:
            a,b=[median(t[k]['ms'] for t in trials[i]) for k in ('oldRun','nowRun')]
            wins+=a>b
            single+=all(t['nowRun']['nodes']==1 for t in trials[i])
            report.append((i,a,b,a/b))
        print('%6s %7.1f %7.1f %6.2fx %8g %8g %d/%d %d'%('all' if dims is None else '%dx%d'%dims,old,now,old/now,*nodes,wins,len(cases),single))
        if detail and dims:
            for i,a,b,r in report:print('   %2d %8.3f %8.3f %6.2fx'%(i,a,b,r))
        if dims is None:
            print('CPU ms',*[round(totals(k,'cpu'),2) for k in ('oldRun','nowRun')])
            print('round speed',*[round(sum(x['oldRun']['ms'] for x in row.values())/sum(x['nowRun']['ms'] for x in row.values()),3) for row in rows.values()])

if __name__=='__main__':
    if not __debug__: raise RuntimeError('Assertions required')
    for name in sys.argv[1:]:
        if name!='--detail': summarize(name,'--detail' in sys.argv)
