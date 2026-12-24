from functools import lru_cache
from math import comb
from itertools import product
from pathlib import Path
import sys
@lru_cache(None)
def allgraphs(counts,e):
 if e==0:return 1
 if e<0 or 2*e>sum(i*f for i,f in enumerate(counts,1)):return 0
 c=list(counts)
 d=next(i for i,v in enumerate(c)if v)
 c[d]-=1
 ways=0
 for a in product(*(range(min(d+1,t)+1)for t in c)):
  k=sum(a)
  if k>d+1 or k>e:continue
  u=c.copy();w=1
  for i,t in enumerate(a):
   w*=comb(c[i],t);u[i]-=t
   if i:u[i-1]+=t
  ways+=w*allgraphs(tuple(u),e-k)
 return ways
def total(n,e):return allgraphs((0,0,0,n),e)
@lru_cache(None)
def connected(n,e):
 return total(n,e)-sum(comb(n-1,k-1)*connected(k,p)*total(n-k,e-p)for k in range(1,n)for p in range(e+1))
seen={}
for line in sys.stdin:
 n,e,count,labeled=map(int,line.split())
 assert connected(n,e)==labeled,(n,e,count,labeled,connected(n,e))
 assert (n,e)not in seen
 seen[n,e]=count
for n in range(1,10):
 for ell in ([6,7,8,9]if n==9 else [1,2,3,4,5,6]):
  e=2*n-ell
  if e<0 or e>12:continue
  assert bool(connected(n,e))==bool(seen.get((n,e)))
print('all',len(seen),'catalogues verified,',sum(seen.values()),'connected graph representatives')
