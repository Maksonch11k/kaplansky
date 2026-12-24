"""Verify input identities, old checkpoints, selection and independent runs."""
from pathlib import Path
import json
from statistics import median
if not __debug__:raise SystemExit('Run without -O')
d=Path(__file__).resolve().parent
def read(p):return [json.loads(l)for l in (d/p).read_text().splitlines()]
def inputs(p):return [list(map(int,l.split()))for l in (d/p).read_text().splitlines()]
def key(a):return a['n'],a['m'],a['i']
def verifySelection(name,num,heavy,sample):
    raw=inputs(f'selection/{name}.in')
    screen=read(f'selection/{name}.screen')
    assert len(raw)==len(screen)==num
    assert len(set(key(v)for v in screen))==num
    for x,y in zip(raw,screen):
        assert tuple(x[:3])==key(y) and 0<y['total']<=129
    pending=[x for x,y in zip(raw,screen) if y['total']>128]
    assert len(pending)==heavy
    selected=[pending[(2*j+1)*heavy//(2*sample)]for j in range(sample)]
    assert inputs(f'{name}.in')==selected
    if name=='5x14':
        assert inputs('short.in')==[x for x,y in zip(raw,screen) if y['total']<=128]
verifySelection('8x8',14840,8503,24)
verifySelection('5x14',89,40,40)
def valid(x):
    assert x['cpu']>0 and x['total']>0
    assert x['done']==(x['cursor'] is None)
    if not x['done']:
        c=x['cursor']
        assert c['v']==4 and len(c['hash'])==64 and c['path']
def data(name):
    if name in ('all','blind'):
        rows=inputs(d.parents[2]/'joint64/tests'/f'{name}.in')
    else:rows=inputs(name+'.in')
    fn={'all':'old62','blind':'blind62','selected':'selected62'}.get(name,name+'-62')
    ref=read(fn+'.jsonl')
    if name=='5x14':
        combined=sum([read(f'cursor/old-{i}.jsonl')for i in range(3)],[])
        by={key(v):v for v in combined}
        assert len(by)==len(combined)==len(ref)==40
        finished=sum([read(f'cursor/finish-{i}.jsonl')for i in range(4)],[])
        last={key(v):v for v in finished}
        assert len(last)==len(finished)==40
        assert read('cursor/90.jsonl')==[by[key(x)] for x in ref]
        for j,x in enumerate(ref):
            valid(x)
            z=by[key(x)]
            assert z['before']==x
            if x['done']:assert all(z[k]==v for k,v in x.items())
            else:assert x['cpu']>=24 and z['cpu']>x['cpu'] and z['total']>x['total']
            y=last[key(x)]
            assert y['before']==z and y['done'] and y['cursor'] is None
            if z['done']:assert all(y[k]==v for k,v in z.items() if k!='before')
            else:assert z['cpu']>=90 and y['cpu']>z['cpu'] and y['total']>z['total']
            ref[j]=y
    assert len(ref)==len(rows)
    out=[]
    for row,x in zip(rows,ref):
        valid(x)
        n,m,i,k,*edges=row
        assert key(x)==(n,m,i) and k==n and len(edges)==4*n
        assert x['done']
        out.append((name,x,edges))
    return out
def load(*names):return sum([data(k)for k in names],[])
def validate(records,log):
    assert len(log)==len(records)
    for (name,old,edges),new in zip(records,log):
        assert new['name']==name and key(new)==key(old) and new['edges']==edges
        assert new['done'] and new['cpu']>=0 and new['total']>0
        if new['joint']:assert new['joint']==new['total']==1 and new['nodes']>0
        elif new['nodes']:raise AssertionError(key(new))
def compare(label,records,trials):
    assert records
    for log in trials:validate(records,log)
    counts=lambda q:[(v['total'],v['nodes'],v['probes'],v['joint']) for v in q]
    for q in trials:assert counts(q)==counts(trials[0])
    done=sum(x['done']for _,x,_ in records)
    cpu=sum(x['cpu']for _,x,_ in records)
    times=[sum(v['cpu']for v in log)for log in trials]
    wins=sum(median(z['cpu']for z in results)<v['cpu']for (_,v,_),results in zip(records,zip(*trials)))
    print(label,f'6.2.1 {done}/{len(records)}',f'6.4 {len(records)} joint={sum(x["joint"] for x in trials[0])}',
          f'wins={wins}',round(cpu,4),[round(x,4)for x in times],
          'speed' if done==len(records) else 'lower bound',round(cpu/median(times),3),'worst',round(cpu/max(times),3))
def sub(label,records,trials,pred):
    use=[j for j,(n,v,e) in enumerate(records) if pred(n,v)]
    compare(label,[records[j]for j in use],[[q[j]for j in use]for q in trials])
walk=load('all','blind','selected')
for folder,reps in [('r33',2),('r35',3),('r36',3),('current',3)]:
    z=[read(f'{folder}/walk-{r}.jsonl')for r in range(1,reps+1)]
    compare(folder+' 52',walk,z)
    sub(folder+' 32',walk,z,lambda n,v:n=='selected')
    if folder=='current':
        for a in (6,7):sub(f'{a} rows',walk,z,lambda n,v:v['n']==a)
        sub('old>1',walk,z,lambda n,v:v['total']>1)
broad=load('8x8','5x14')
rest=load('extra','short')
for name in ('8x8','5x14'):
    q=[read(f'r35/{name}-{r}.jsonl')for r in (1,2,3)]
    compare(f'r35 {name}',data(name),q)
allrows=walk+broad+rest
assert len(set(key(x)for _,x,_ in allrows))==len(allrows)==169
combined=[read(f'current/walk-{r}.jsonl')+read(f'current/broad-{r}.jsonl')+read(f'current/rest-{r}.jsonl')for r in (1,2,3)]
compare('all runs',allrows,combined)
for name in ('8x8','5x14','short','extra'):
    sub(name,allrows,combined,lambda n,v:n==name)
sub('5x14 k4',allrows,combined,lambda n,v:n in ('5x14','short'))
sub('5x14 total',allrows,combined,lambda n,v:v['n']==5)


for n in (5,6,7,8):
    sub(f'all {n} rows',allrows,combined,lambda name,v:v['n']==n)
print('median over 169 stars',median(y['cpu']/median(a[j]['cpu']for a in combined)for j,(_,y,_)in enumerate(allrows)))
engine=read('current/worker.jsonl')
expected={key(v) for _,v,_ in allrows}
assert len(engine)==169 and {key(v) for v in engine}==expected
assert all(x['done'] and x['calls']>0 and x['total']>0 for x in engine)
assert sum(x['joint']for x in engine)==100 and all(not x['stopped']for x in engine)
print('Real workers, 169 completed, calls',sum(x['calls']for x in engine),'seconds',sum(x['wallMs']for x in engine)/1000)
for sample,count,slow,rank3 in [('5x14',213,109,51),('6x12',2076,1067,528)]:
    rows=inputs(f'selection/{sample}.hi')
    cases=inputs(f'selection/{sample}.meta')
    results=read(f'selection/{sample}.full')
    assert len(rows)==len(cases)==len(results)==count
    for j,(row,case,x) in enumerate(zip(rows,cases,results)):
        assert row[:3]==case[:3]==list(key(x)) and x['i']==j and x['total']<=129
        assert case[3]==max(row[5::4])+1
    assert sum(x['total']>128 for x in results)==slow
    assert sum(x['total']>128 and case[3]==5 and case[5]==3 for case,x in zip(cases,results))==rank3
    print(sample,count,'screen',slow,'k5 rank3',rank3)
second=data('square2')
assert len(second)==16 and not expected.intersection(key(x)for _,x,_ in second)
assert len({key(x)for _,x,_ in second})==16
screen={key(x) for x in read('selection/8x8.screen') if x['total']>128}
assert all(key(x) in screen for _,x,_ in second)
secondLogs=[read(f'current/square2-{i}.jsonl')for i in range(1,4)]
compare('8x8 additional',second,secondLogs)
compare('all 185',allrows+second,[a+b for a,b in zip(combined,secondLogs)])

remaining=data('remaining')
extraLogs=[read(f'current/remaining-{i}.jsonl')for i in range(1,4)]
totalCases=allrows+second+remaining
trialSets=[a+b+c for a,b,c in zip(combined,secondLogs,extraLogs)]
assert len({key(x)for _,x,_ in totalCases})==len(totalCases)==190
assert len(remaining)==5 and all(x['n']==5 for _,x,_ in remaining)
rank2={tuple(row[:3])for row in inputs('selection/5x14.meta') if row[5]==2}
assert len(rank2)==96 and rank2=={key(x)for _,x,_ in totalCases if x['n']==5}
compare('all 190',totalCases,trialSets)
for n in (5,6,7,8):
    sub(f'all 190 n={n}',totalCases,trialSets,lambda name,v:v['n']==n)
print('median over 190 stars',median(y['cpu']/median(a[j]['cpu']for a in trialSets)for j,(_,y,_)in enumerate(totalCases)))
print('speedups >=20',sum(y['cpu']>=20*median(a[j]['cpu'] for a in trialSets) for j,(_,y,_)in enumerate(totalCases)))
live=read('current/workerfull.jsonl')
assert len(live)==190 and {key(v)for v in live}=={key(x)for _,x,_ in totalCases}
assert all(x['done'] and x['calls']>0 and x['total']>0 for x in live)
assert {key(v)for v in live if v['joint']}=={key(v)for v in trialSets[0] if v['joint']}
print('Workers',len(live),'calls',sum(v['calls']for v in live),'stops',sum(v['stopped']for v in live),
      'seconds',sum(v['wallMs']for v in live)/1000,'longest',max(v['wallMs']for v in live)/1000)


windows=read('current/windows.jsonl')
assert len(windows)==len(live)==190
for a,b in zip(windows,live):
    assert key(a)==key(b)
    assert a['done'] and a['joint']==b['joint'] and not a['stopped'] and not b['stopped']
    assert a['calls']==b['calls']==1 and a['total']==b['total']
print('Windows verified',len(windows),'longest',max(v['wallMs']for v in windows)/1000)

# This round also covers 160 previously unused starts on 8 by 8.
import subprocess,sys
subprocess.run([sys.executable,'-B',str(d/'square.py')],check=True)
release=[read(f'release/run-{r}.jsonl')for r in (1,2,3)]
order=[read(f'release/order-{r}.jsonl')for r in (1,2,3)]
squares=load('square4','square3','8x8','square2')
ext=squares[:160]
assert len(squares)==200 and len({key(x)for _,x,_ in totalCases+ext})==350
before=[read(f'square4-before-{r}.jsonl')+read(f'square3-before-{r}.jsonl')for r in (1,2,3)]
for label,records,series in [('Release 190',totalCases,release),('Earlier 160',ext,before),('New 160',ext,[t[:160]for t in order]),('Square 200',squares,order)]:
    compare(label,records,series)
for n in (5,6,7,8):
    sub(f'Release n={n}',totalCases,release,lambda name,v:v['n']==n)
for name in ['square3','square4']:
    sub(name+' before',ext,before,lambda k,v:k==name)
    sub(name+' now',squares,order,lambda k,v:k==name)
def work(x):return (x['total'],x['nodes'],x['probes'],x['joint'])
assert all(work(x)==work(y)for x,y in zip(trialSets[0],release[0])if x['n']!=8)
assert {key(x):work(x) for x in release[0] if x['n']==8}=={key(x):work(x)for x in order[0][160:]}
newall=totalCases+ext
sums=[a+b[:160]for a,b in zip(release,order)]
compare('Release 350',newall,sums)
for rows,logs in [(totalCases,release),(squares,order),(newall,sums)]:
    ratios=[v['cpu']/median(a[j]['cpu']for a in logs)for j,(_,v,_)in enumerate(rows)]
    print('Release stats',len(rows),'median',round(median(ratios),5),'wins',sum(t>1 for t in ratios),'at least 20',sum(t>=20 for t in ratios),'slowest',round(min(ratios),5))
    print('joint',sum(t['joint']for t in logs[0]),'base seconds',round(sum(v['cpu']for _,v,_ in rows),6),'new',[round(sum(v['cpu']for v in z),6)for z in logs])
newWork={key(x):(x['total'],x['joint']) for x in sums[0]}
for name in ['linux','windows']:
    log=read(f'release/{name}.jsonl')
    assert len(log)==len(newWork)==350 and {key(x)for x in log}==set(newWork)
    assert all(x['done']and x['calls']>0 and x['total']>0 for x in log)
    assert all((x['total'],x['joint'])==newWork[key(x)] for x in log if not x['stopped'])
    for s in [log[:190],log]:
        print('real worker',name,len(s),sum(x['joint']for x in s),sum(x['stopped']for x in s),sum(x['calls']for x in s),round(sum(x['wallMs']for x in s)/1000,3),round(max(x['wallMs']for x in s)/1000,3))

serial=[read(f'release/all-{r}.jsonl')for r in (1,2,3)]
compare('Serial 350',newall,serial)
for s in serial:assert list(map(work,s))==list(map(work,sums[0]))
for n in (5,6,7,8):
    sub(f'Serial n={n}',newall,serial,lambda name,v:v['n']==n)
for j,k in [(0,190),(190,286),(286,350),(0,350)]:
    chosen=newall[j:k]
    seq=[a[j:k] for a in serial]
    if k-j!=350:compare(f'Serial {k-j}',chosen,seq)
    ratios=[v['cpu']/median(a[i]['cpu']for a in seq)for i,(_,v,_)in enumerate(chosen)]
    print('Serial',k-j,'median',round(median(ratios),5),'wins',sum(t>1 for t in ratios),'at least 20',sum(t>=20 for t in ratios),'slowest',round(min(ratios),5))
def record(j):
    old=newall[j][1]
    new=median(a[j]['cpu'] for a in serial)
    return (new-old['cpu'],key(old),old['cpu'],new)
print('Largest time regression',max(record(j)for j in range(len(newall))))
print('Largest time saving',min(record(j)for j in range(len(newall))))
sub('Serial first 40 squares',totalCases,[a[:190]for a in serial],lambda name,v:v['n']==8)
sub('Serial hash-selected 32',totalCases,[a[:190]for a in serial],lambda name,v:name=='selected')
print('Serial medians by size')
for n in [5,6,7,8]:
    js=[j for j,(_,v,_)in enumerate(newall)if v['n']==n]
    rr=[newall[j][1]['cpu']/median(a[j]['cpu']for a in serial)for j in js]
    print(n,len(js),round(median(rr),4),sum(t>=20 for t in rr))

