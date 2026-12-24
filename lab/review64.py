"""Validate matched runs. All times are measurements, never proof premises."""
from pathlib import Path
import collections as co, json, statistics as stats
R=Path(__file__).resolve().parent/'results64'
D=R/'integrated'
def lines(file):
    return [json.loads(x) for x in file.read_text().splitlines() if x.strip()]
def pair(label,rows,count,rounds):
    assert len(rows)==count*rounds
    data=[{} for _ in range(rounds)]
    for v in rows:
        a,b=v['oldRun'],v['nowRun']
        assert v['old']=='6.2.1' and v['now']=='6.4.0'
        assert a['input']==b['input'] and not (a['open'] or b['open'])
        j=(v['set'],v['index'],v['n'],v['m'],a['input'])
        item=data[v['round']]
        assert j not in item
        item[j]=(a,b)
    for row in data:assert row.keys()==data[0].keys() and len(row)==count
    def total(k,side):
        return stats.median(sum(x[side][k] for x in row.values()) for row in data)
    cpu=[total('cpu',i) for i in [0,1]]
    wins=sum(stats.median(row[j][0]['cpu'] for row in data)>stats.median(row[j][1]['cpu'] for row in data) for j in data[0])
    fmt=lambda k:f"{total(k,0):.0f}/{total(k,1):.0f}"
    print(f"{label:13} {count:2}  {cpu[0]:10.2f}/{cpu[1]:9.2f} {cpu[0]/cpu[1]:7.2f}x  nodes {fmt('nodes')}  direct {fmt('directTrials')}  faster {wins}/{count}")
mixed=lines(D/'mixed.jsonl')
pair('mixed',mixed,73,3)
for n,m in sorted({(v['n'],v['m']) for v in mixed}):
    part=[v for v in mixed if (v['n'],v['m'])==(n,m)]
    pair(f'{n}x{m}',part,len(part)//3,3)
trees=lines(D/'fullparts.jsonl')
pair('trees', [v for v in trees if v['set']=='trees64'],45,2)
pair('progressions',[v for v in trees if v['set']=='ap64'],36,2)
hold=lines(D/'hold.jsonl')
pair('7x10 hold',[v for v in hold if v['n']==7],8,1)
pair('6x12 hold',[v for v in hold if v['n']==6],8,1)
pair('6x12 no #3',[v for v in hold if v['n']==6 and v['index']!=3],7,1)
fresh=lines(R/'fresh.jsonl')
pair('fresh',fresh,64,2)
for n in (6,7):
    pair(f'fresh {n}',[v for v in fresh if v['n']==n],32,2)
pair('repeated',lines(R/'repeated/mixed.jsonl'),73,3)
again=lines(R/'repeated/hold.jsonl')
pair('repeat 7',[v for v in again if v['n']==7],8,1)
pair('repeat 6',[v for v in again if v['n']==6],8,1)
pair('rep6 no #3',[v for v in again if v['n']==6 and v['index']!=3],7,1)
workers=lines(D/'workers.jsonl')
for i in [0,1]:
    def get(version):
        rows=[x for x in workers if x['round']==i and x['version']==version]
        assert len(rows)==30
        return {(x['source'],x['i'],x['n'],x['m']):x['ms'] for x in rows}
    x,y=get('6.2.1'),get('6.4.0')
    assert len(x)==30 and x.keys()==y.keys()
    print('worker',i,*[round(sum(time.values()),2) for time in (x,y)],round(sum(x.values())/sum(y.values()),2))
for size,file in [(4096,'reduce64.jsonl'),(8192,'reduce8192.jsonl')]:
    rows=lines(R/file)
    assert len(rows)==24
    for stage in dict.fromkeys(r['stage'] for r in rows):
        tests=[r for r in rows if r['stage']==stage]
        assert len(tests)==4 and len({(r['sha'],r['count'],r['ok']) for r in tests})==1
        a,b=[stats.mean(r['ms'] for r in tests if r['version']==v) for v in ('6.2.1','6.4.0')]
        print('reducer',size,stage,round(a,2),round(b,2),round(a/b,2))
generation=lines(R/'generations.jsonl')
assert len(generation)==8 and len({(v['rows'],v['deleted'],v['sha']) for v in generation})==1
assert generation[0]['deleted']==6853
assert {r['sha'] for r in rows if r['stage'].startswith('systems')}=={generation[0]['sha']}
for name in ['workers','miss']:
    seq=lines(R.parent/'hints'/(name+'.jsonl'))
    assert len({(v['hash'],v['db'],v['shortened'],v['removed']) for v in seq})==1
    assert seq[0]['removed']==6853 and seq[0]['shortened']==5305
    for k in ['ms','elapsed']:
        a,b=[stats.mean(r[k] for r in seq if r['enabled']==v) for v in (False,True)]
        print('hints',name,k,round(a,2),round(b,2),round(a/b,2))
for name in ('nomemo','win27-w','r27-3-28-w'):
    rows=[json.loads(f.read_text()) for f in D.glob(name+'*.json')]
    assert len(rows)>=2
    for r in rows:
        assert r['status']=='excluded' and r['closed']==r['templates']==4 and not r['open'] and not r['paused']
        if 'jobs' in r:
            assert r['issued']==r['finished']==sum(r['jobs']) and r['peakQueue']<=4*r['workers']
    if name=='nomemo':
        assert len({(r['checks'],r['pairs']) for r in rows})==1
print('Audit OK')
print('Additional interval runs, release build')
final=R/'joint64/current'
for file,count,rounds in (('mixed',73,3),('trees',45,2),('fresh',64,2)):
    match=lines(final/(file+'.jsonl'))
    pair('v64 '+file,match,count,rounds)
    if file=='fresh':
        for n in (6,7):pair(f'v64 fresh {n}',[v for v in match if v['n']==n],32,2)
