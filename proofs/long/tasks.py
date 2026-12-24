from pathlib import Path
from itertools import combinations
def jobs():
 for n in range(10,0,-1):
  for ell in ([6] if n==10 else [2,3,4]):
   e=2*n-ell
   if e<0 or e>14:continue
   marks=[] if n==10 else [(-1,-1)]+[(s,-1)for s in range(n)]
   marks.extend((s,s)for s in range(n))
   marks.extend(combinations(range(n),2))
   for h in range(3):
    f=Path(f'catalogue/o-{n}-{e-h}.dat')
    if not f.exists():continue
    for s,p in marks:
     if h>(0 if p<0 else 2 if s==p else 1):continue
     yield n,e,s,p,h
if __name__=='__main__':
 for t in jobs():print(*t)
