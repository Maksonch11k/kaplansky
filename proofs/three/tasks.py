from functools import lru_cache
@lru_cache(None)
def possible(n,ell,m):
 if n==0:return ell==m==0
 for a in range(1,n+1):
  for b in range(1,min(ell,a+1)+1):
   for j in range(m+1):
    if b==1 and (a!=3 or j!=3):continue
    if 2*a-b>a*(a-1)//2+(0 if j<2 else j):continue
    if possible(n-a,ell-b,m-j):return True
 return False
from pathlib import Path
from itertools import combinations_with_replacement
from collections import Counter
def jobs():
 for n in range(9,0,-1):
  for ell in ([6] if n==9 else [1,2,3,4,5]):
   e=2*n-ell
   if e<0 or e>12:continue
   for h in range(4):
    if not Path(f'catalogue/o-{n}-{e-h}.dat').exists():continue
    for s,p,q in combinations_with_replacement(range(0 if n==9 else -1,n),3):
     c=Counter(i for i in (s,p,q)if i>=0)
     if ell==1 and sorted(c.values())!=[1,1,1]:continue
     if h>(2 if any(j>=2 for j in c.values())else len(c)*(len(c)-1)//2):continue
     if n<9 and not possible(9-n,6-ell,3-sum(c.values())):continue
     yield n,e,s,p,q,h
if __name__=='__main__':
 for t in jobs():print(*t)
