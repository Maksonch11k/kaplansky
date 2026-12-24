"""Recheck digests, timings and packet accounting on the release build."""
import json
from pathlib import Path
from statistics import median
if not __debug__:raise SystemExit('Run without -O')
root=Path(__file__).resolve().parent
def read(name):return [json.loads(l)for l in (root/(name+'.jsonl')).read_text().splitlines()]
def show(key,a,b):
    print(key,round(a,2),round(b,2),round(a/b,3))
data=read('reduce')
assert len(data)==24
for stage in sorted({v['stage']for v in data}):
    r=[v for v in data if v['stage']==stage]
    assert len({(x['sha'],x['ok'],x['count'])for x in r})==1
    assert {(x['version'],x['round'])for x in r}=={(v,i)for v in ('6.2.1','6.4.0')for i in range(2)}
    show(stage,*[median(x['ms']for x in r if x['version']==v)for v in ('6.2.1','6.4.0')])
for case in ('hints','miss'):
    r=read(case)
    assert len(r)==(4 if case=='hints' else 2)
    assert len({(x['hash'],x['db'],x['changed'],x['total'])for x in r})==1
    assert all(x['removed']==x['total']==6853 and x['shortened']==x['changed']==5305 and x['miss']==(case=='miss')for x in r)
    for k in ('ms','elapsed'):
        show(case+' '+k,*[median(x[k] for x in r if x['enabled']==v)for v in (False,True)])
def samples(root,test=0):
    r=[json.loads(line)for line in (root/'dispatch.jsonl').read_text().splitlines()]
    if test:
        assert len(r)==8
        r=r[(test-1)*4:test*4]
        assert all(x['size']=='8x8'for x in r)
    else:assert len(r)==18
    seen=set()
    for x in r:
        name='r-'+(str(test)+'-' if test else '')+('q'if x['min']else x['size'])+'-'+x['which']+'.'+str(x['pass'])+'.json'
        assert name not in seen;seen.add(name)
        z=json.loads((root/name).read_text())
        packets=z['log']
        assert len(packets)==x['packets'] and sum(v['tests']for v in packets)==x['checks']
        assert all(v['begin']<=v['end']<=v['recv']and v['send']<=v['begin'] for v in packets)
        pool=(max(v['end']for v in packets)-min(v['begin']for v in packets))*x['w']
        occupied=sum(v['end']-v['begin']for v in packets)
        cpu=sum(v['cpu']for v in packets)
        tids={v['tid']for v in packets}
        assert len(tids)==x['w']
        elapsed=0
        for tid in tids:
            lane=[v for v in packets if v['tid']==tid]
            elapsed+=sum(b['begin']-a['end']for a,b in zip(lane,lane[1:]))
        for field,value in [('pool',pool),('occupied',100*occupied/pool),('threadCPU',100*cpu/pool),('waiting',elapsed)]:
            assert abs(x[field]-value)<.015,(name,field,value,x[field])
        assert abs(x['waiting']+x['boundary']+x['workers']-x['pool'])<.05
        assert x['saveWait']+x['reduceWait']<=x['waiting']+.02
    for name in (['8x8'] if test else ['5x14','6x12','7x10','8x8','6x10']):
        for i in range(1 if name=='6x10' else 2):
            q=sorted([x for x in r if x['pass']==i and x['size']==name],key=lambda x:x['which'])
            assert [x['which']for x in q]==['62','64']
            print(name,i,*[(x['occupied'],x['threadCPU'],x['waiting'],x['saveWait'],x['endPending'])for x in q])
print('previous')
samples(root/'prior')
print('current')
samples(root)

for i in (1,2):
    print('post',i)
    samples(root/'post',i)
