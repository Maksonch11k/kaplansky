#!/usr/bin/env python3
"""Verify inputs, outputs, independent replay and group counts before reporting CPU medians."""
from pathlib import Path
import math,sys,hashlib,statistics as S,json,random
def digest(x):
 return hashlib.sha256(json.dumps(x,separators=(',',':')).encode()).hexdigest()
tasks=json.load(open('data/stars.json'));train=json.load(open('data/train.json'))
key=lambda t:(t['n'],t['m'],t['i'])
assert len(tasks)==len(set(map(key,tasks)))==256 and not(set(map(key,tasks))&set(map(key,train)))
assert len(train)==350
def load(path,v=0):
 a=[z for z in map(json.loads,open(path)) if z['v']==v]
 init=a.pop(0)
 assert init['init'] and init['digest']==digest(tasks) and len(a)==len(tasks)
 for j,(r,t) in enumerate(zip(a,tasks)):
  assert r['pos']==j and r['digest']==digest(t) and key(t)==key(r)
  assert r['steps']==r['calls']==1 and r['cpu']>=0 and not r.get('jointStopped')
  assert bool(r.get('byJoint'))==bool(r.get('jointNodes'))
 return init,a
def shape(r):return [r.get(k,0) for k in ('byJoint','jointNodes','jointProbes','learn')]
raw=load('logs/reference.jsonl')[1]
files=sorted(p for p in Path('logs').glob('scale-*.jsonl') if len(p.read_text().splitlines())==771)
assert 1<=len(files)<=3
data=[[load(f,v) for v in range(3)] for f in files]
main=[a for _,a in data[0]]
for rr in data:
 for v,(init,run) in enumerate(rr):
  assert list(map(shape,run))==list(map(shape,main[v]))
  assert [t.get('byJoint',0) for t in run]==[t.get('byJoint',0)for t in raw]
assert list(map(shape,main[0]))==list(map(shape,raw))
for f in sorted(Path('logs').glob('release-*.jsonl')):
 if len(f.read_text().splitlines())!=257:continue
 assert list(map(shape,load(f)[1]))==list(map(shape,main[2])),f
 print('matched release',f)
a,b,c=main
stats=c[-1]['learn']; assert [stats[j]for j in [3,4,5,6,7]]==list(map(int,open('logs/certificates').read().split()))[:5]
seen=0;slots=0;hits=0
for line in open('logs/audit.nodes'):
 pos,n,i,nodes,probes,h,stored,L,H=map(int,line.split())
 row=c[pos];seen+=1;slots+=L;hits+=H
 assert [n,i,nodes,probes,h,stored,slots,hits]==[row['n'],row['i'],row['jointNodes'],row['jointProbes'],*(row['learn'][j]for j in [3,8,14,15])]
assert seen==sum(x.get('byJoint',0)for x in c)==195
print('entries, confirmed transfers, uses of A rules, proof saves',seen,stats[3],stats[15],stats[8])
def runsum(rr,ids,what='cpu',init=False):
 return [round((sum(a[k][what] for k in ids)+(i[what] if init else 0))/1e3,6)for i,a in rr]
def report(tag,ids,withinit=False):
 vals=[runsum(r,ids,init=withinit)for r in data]
 t=[S.median(x) for x in zip(*vals)]
 wall=[S.median(x) for x in zip(*(runsum(r,ids,'ms',withinit) for r in data))]
 def sumstat(name):return [sum(a[k].get(name,0)for k in ids)for a in main]
 def delta(j):return sum(c[k]['learn'][j]-(c[k-1]['learn'][j] if k else 0)for k in ids)
 print(tag,'count',len(ids),'CPU',*[round(x,3)for x in t], 'speed',*[round(x,4)for x in (t[0]/t[1],t[0]/t[2],t[1]/t[2])],'wall',*[round(x,3)for x in wall])
 print('nodes',*sumstat('jointNodes'),'probes',*sumstat('jointProbes'),'eligible / used / prev / cross-size / local',*[delta(i)for i in [2,3,4,5,15]])
 if tag=='all' or withinit:print('raw',vals)
 return t
N=range(len(tasks))
report('all',N);report('with-init',N,True)
for n in [6,7,8]:report(str(n),[k for k in N if tasks[k]['n']==n])
for j in range(4):report('part'+str(j+1),range(64*j,64*(j+1)))
# Resample entire input stars inside each size, keeping all paired times together.
if len(data)==3:
 rng=random.Random(6517)
 rows=[[tuple(S.median(q[v][1][i]['cpu']for q in data)for v in [0,1,2]) for i,t in enumerate(tasks)if t['n']==n] for n in (6,7,8)]
 ratios=[[],[],[]]
 for _ in range(5000):
  T=[sum(c)for c in zip(*(row for group in rows for row in rng.choices(group,k=len(group))))]
  for a1,(j,k) in zip(ratios,[(0,1),(0,2),(1,2)]):a1.append(T[j]/T[k])
 for v,z in enumerate(ratios):
  z.sort();print('sensitivity',v,round(z[125],4),round(S.median(z),4),round(z[4874],4))
 flat=[z for g in rows for z in g]
 print('wins +10%, losses -10%, >1.5x, max CPU',sum(x>1.1*z for x,y,z in flat),sum(z>1.1*x for x,y,z in flat),sum(x>1.5*z for x,y,z in flat),max(flat))

