from pathlib import Path
import sys
from itertools import permutations, product, combinations
from collections import Counter
folder=Path(sys.argv[1])if len(sys.argv)>1 else Path('logs')
def orbit_count(f,t):
 first={(1,0),(2+f,1+f)}
 transformations=[(a,b)for a in permutations(range(5))for b in (0,1)if {(a[e[b]],a[e[1-b]])for e in first}==first]
 assert len(transformations)==4
 def act(e,a,b):
  if b:e=e[2:]+e[:2]
  return tuple(a[i]for i in e)
 options=sorted((i,j,k,l)for i,j,k,l in product(range(5),repeat=4)
     if i not in (1,2+f)and k not in (0,1+f)and i!=j and j!=l and k!=l)
 total=0;reps=set()
 for s in combinations(options,t):
  if len({v[0]for v in s})<t or len({v[2]for v in s})<t:continue
  total+=1
  reps.add(min(tuple(sorted(act(e,a,b)for e in s))for a,b in transformations))
 return total,reps
reports={}
for line in (folder/'double.log').read_text().splitlines():
 if line.startswith('elapsed'):continue
 f,t,_,a,_,m,_,c,_,b,_,d,_,u=line.split()
 assert a=='4' and u=='0'
 reports[int(f),int(t)]=int(m),int(c),int(b),int(d)
raw=(folder/'double.raw').read_text().splitlines()
assert len(raw)==1018
for f,t in product(range(2),(1,2,3)):
 a,reps=orbit_count(f,t)
 m,c,b,d=reports[f,t]
 assert (a,len(reps))==(m,c)
 count=Counter()
 for l in raw:
  typ,r,k,n,out,*z=map(int,l.split())
  if (typ,k)!=(f,t+2):continue
  assert n==2*t+2 and z[:8]==[0,1,1,0,0,1,2+f,1+f]
  s=[]
  for i in range(t):
   u,w,x,y,v,b1,p,q=z[8+8*i:16+8*i]
   assert u==0 and v==1 and w==b1==i+2
   s.append((x,y,p,q))
  reps.remove(tuple(s));count[r]+=1
 assert count==Counter({2:b,3:d})
 print('form',f,'common',t,'tested',a,'representatives',c,'survived',b+d)
kept={int(l.split()[0])for l in (folder/'reroot.raw').read_text().splitlines()if int(l.split()[2])>=4}
status=(folder/'reroot.log').read_text().splitlines()
assert len(status)==len(raw)
for i,l in enumerate(status):
 h,r,k,p,s=map(int,l.split())
 assert h==i and r==int(raw[i].split()[1]) and k==int(raw[i].split()[2])
 assert 1<=p<=120
 if k>=4:assert (s>=0)==(i in kept)
covered={int(l.split()[0])for l in (folder/'commute-covers.log').read_text().splitlines()}&kept
start=(folder/'cert.raw').read_text().splitlines()
result=(folder/'cert.log').read_text().splitlines()
assert len(start)==len(result)==676
assert len(covered)==22 and len(kept)==698
todo=kept-covered;total=Counter();calls=Counter()
for row,line in zip(start,result):
 h,r,k,c,t,m,o,s,time=line.split()
 assert row.split()[:3]==[h,r,k] and o==s=='0' and int(c)>0
 todo.remove(int(h));total[int(k)-2]+=float(time);calls[int(k)-2]+=int(c)
assert not todo
print('confirmed',len(start),'calls',dict(calls),'sum of wall times',dict(total))
