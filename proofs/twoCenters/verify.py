from itertools import product
from pathlib import Path
import json,sys,math

if not __debug__: raise RuntimeError("Python assertions must be enabled")

def flip(a):
 return tuple((2-j if j<3 else j) for j in a)
def swap(a):
 return tuple((7-j if j>=3 else j)for j in [a[0],a[2],a[1]])
def code(a,b):
 return min((a,b),(b,a),(swap(a),swap(b)),(swap(b),swap(a)))
def root(a):
 return min(a,swap(a))

def normal(ST):
 E=ST['E']
 assert ST['n']==5 and ST['m']==12
 assert all(i==0 and 1<=j<=4 and r!=s and 0<=s<5 for i,j,r,s in E)
 assert sorted(r for i,j,r,s in E)==list(range(5))
 cols=sorted(j for i,j,r,s in E)
 assert set(cols)==set(range(1,5))
 u=next(j for j in cols if cols.count(j)==2)
 pairs={r:s for i,j,r,s in E if j==u}
 assert len(set(pairs.values()))==2
 top,=pairs.keys()-set(pairs.values())
 mid=pairs[top];low=pairs[mid]
 assert len({top,mid,low})==3
 values=[low,mid,top]+sorted(set(range(5))-{top,mid,low})
 R={values.index(r):values.index(s)for _,j,r,s in E if j!=u}
 assert set(R)=={0,3,4}
 return tuple(R[r]for r in(0,3,4))

def orbits():
 allstars=set(product([1,2,3,4],[0,1,2,4],[0,1,2,3]))
 assert len(allstars)==64
 ids={};canonical={}
 for ST in json.loads(Path('stars.json').read_text()):
  i=ST['i'];a=normal(ST)
  assert i not in ids and a in allstars and root(a)not in canonical
  ids[i]=a;canonical[root(a)]=i
 assert len(ids)==36 and set(canonical)==set(map(root,allstars))
 good={a for a in allstars if a[0]!=1}
 assert len(good)==48
 expected={code(a,b)for a in good for b in good}
 seen=set();jobs=[]
 for line in Path('jobs').read_text().splitlines():
  job=tuple(map(int,line.split()))
  i,r,s,t,x,y,z,j=job
  a,b=(r,s,t),flip((x,y,z))
  assert ids[i]==a and canonical[root(b)]==j
  assert a in good and b in good and code(a,b)not in seen
  seen.add(code(a,b));jobs.append(job)
 assert len(seen)==604 and seen==expected
 seen_jobs=set(jobs)
 global actual
 actual={}
 for line in Path('actual').read_text().splitlines():
  row=tuple(map(int,line.split()))
  job=row[:8]
  assert job in seen_jobs and job not in actual
  chosen=row[8:]
  assert len(chosen)==6
  assert code(tuple(job[1:4]),flip(job[4:7]))==code(chosen[:3],flip(chosen[3:]))
  if job[0]<51:assert chosen==job[1:7]
  actual[job]=(job[0],*chosen,job[-1])
 assert set(actual)==seen_jobs
 print('Verified 36 single stars, 2304 ordered pairs and 604 orbits')
 return jobs

A=[(-1,),(),(1,),(2,),(3,)]
def mul(*parts):
 out=[]
 for p in parts:
  for x in p:
   if out and out[-1]==-x:out.pop()
   else:out.append(x)
 return tuple(out)
def inv(w):
 return tuple(-x for x in reversed(w))
def active(job):
 b=[(),(1,)]
 for a,r in zip([0,3,4,7,8,9],job[1:7]):
  u=mul(inv(A[r]),A[a%5],b[a//5])
  if u in b or any(mul(w,u) in [(),(1,)]for w in A):return 0
  b.append(u)
 return 1
def check(job,fields):
 assert len(fields)==15
 integers=[int(u)for i,u in enumerate(fields)if i!=9]
 i,done,added,calls,trials,work,probes,opens,shorts,*counts=integers
 assert all(u>=0 for u in integers)
 assert i==job[0]and done==1 and opens==shorts==0
 assert added==active(actual[job]) and bool(calls)==bool(added)
 assert sum(counts)==calls and counts[0]>=added
 assert math.isfinite(float(fields[9])) and float(fields[9])>=0
 return integers

def read(path,jobs):
 v={};cpu=0;nodes=0;seeds=0
 for line in Path(path).read_text().splitlines():
  row=line.split();job=tuple(map(int,row[:8]))
  assert job not in v
  v[job]=check(job,row[8:])
  seeds+=v[job][2];nodes+=v[job][3];cpu+=float(row[17])
 assert set(v)==set(jobs)
 print('Verified',len(v),'jobs',seeds,'active',nodes,'nodes',round(cpu,2),'CPU seconds')
 return v

def collect(d,jobs):
 with (d/'results.log').open('w')as f:
  for job in jobs:
   name='.'.join(map(str,job))
   assert (d/(name+'.ok')).is_file(),name
   row=(d/(name+'.log')).read_text().split()
   check(job,row)
   print(*job,*row,file=f)
 return d/'results.log'

if __name__=='__main__':
 jobs=orbits()
 if '--inputs' in sys.argv:sys.exit(0)
 if len(sys.argv)==3 and sys.argv[1]=='--partial':
  d=Path(sys.argv[2])
  done={f.stem for f in d.glob('*.ok')};cpu=nodes=0
  for job in jobs:
   name='.'.join(map(str,job))
   if name not in done:continue
   row=(d/(name+'.log')).read_text().split()
   nodes+=check(job,row)[3]
   cpu+=float(row[9]);done.remove(name)
  assert not done
  print('Partial check only',len(list(d.glob('*.ok'))),'of',len(jobs),'completed',nodes,'nodes',round(cpu,2),'CPU seconds')
  sys.exit(0)
 if len(sys.argv)==3 and sys.argv[1]=='--collect':
  read(collect(Path(sys.argv[2]),jobs),jobs)
 else:
  base=read('results.log',jobs)
  if len(sys.argv)==2:assert base==read(collect(Path(sys.argv[1]),jobs),jobs)
