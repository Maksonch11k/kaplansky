"""Recompute the Windows timings from the per-interval logs."""
from pathlib import Path
from statistics import median
import json
from itertools import groupby

def load(name,lines=False):
    s=Path(__file__).with_name('v5-'+name+('.jsonl' if lines else '.json')).read_text()
    return [json.loads(k) for k in s.splitlines()] if lines else json.loads(s)['out']

def report(tag,rows):
    data=list(rows)
    before,after=map(sum,zip(*data))
    print('%-23s %4d %10.3f %10.3f  %7.3fx  faster %3d  >=10x %3d  median %.2f'%
          (tag,len(data),before,after,before/after,sum(x>y for x,y in data),
           sum(x>=10*y for x,y in data),median(x/y for x,y in data)))

def run():
    for name,base in [('thin','46'),('classic','pilot')]:
        data=load(name,True)
        for t in data:
            assert not t['open'] and t['v'] in (base,'5')
        order=lambda t:(t['n'],t['m'],t['mode'])
        for (n,m,mode),group in groupby(sorted(data,key=order),order):
            rows=list(group)
            def value(k,v):
                return median(sum(x[k] for x in rows if x['round']==i and x['v']==v) for i in range(3))
            a,b=value('ms',base),value('ms','5')
            ids={t['i'] for t in rows}
            assert len({(t['v'],t['i'],t['round']) for t in rows})==len(rows)==len(ids)*6
            print(base,mode,n,m,len(ids),round(a,2),round(b,2),round(a/b,3),value('tests',base),value('tests','5'))
    for tag in ('fronts','long','original','words'):
        data=load(tag)
        def pair(t):
            if tag in ('fronts','long'):
                assert all(not x['stats']['open'] for s in ('before','after') for x in t[s])
                return tuple(median(x['ms'] for x in t[s]) for s in ('before','after'))
            return (t['before'],t['after'])
        if tag in ('fronts','long'):
            for base in ('46','5-off'):
                report(tag+' '+base,(pair(t) for t in data if t['base']==base))
        elif tag=='words':
            for part in ('root','suffix'):
                report(tag+' '+part,(pair(t) for t in data if t['part']==part))
        else:
            report(tag,map(pair,data))
        if tag!='words':
            for n,m in sorted({(t['n'],t['m']) for t in data}):
                if n==m or n>=65:
                    report(tag+' '+str(n)+'x'+str(m),(pair(t) for t in data if (t['n'],t['m'])==(n,m)))
    rows=load('holdout',True)
    items=[]
    for k,g in groupby(sorted(rows,key=lambda t:(t['spec'],t['n'],t['m'],t['interval'])),lambda t:(t['spec'],t['n'],t['m'],t['interval'])):
        a=list(g)
        assert len(a)==3 and all(not x[t]['open'] for x in a for t in ('v46','v5'))
        items.append((k,tuple(median(x[t]['ms'] for x in a) for t in ('v46','v5'))))
    report('holdout + extra',(p for k,p in items))
    for n in sorted({k[1] for k,p in items}):
        report('holdout + extra n='+str(n),(p for k,p in items if k[1]==n))
if __name__=='__main__':
    run()
