from pathlib import Path
from collections import Counter,defaultdict
import sys
p=Path(sys.argv[1])if len(sys.argv)>1 else Path('logs')
v=defaultdict(list)
for l in (p/'components.raw').read_text().splitlines():
 name,l=l.split(' ',1)
 n,s,t,m,*a=map(int,l.split())
 k=tuple(sorted(Counter(i for i in [s,t]if i>=0).values()))
 v[n,m.bit_count()//2,k].append(l)
assert max(n for n,ell,k in v if ell==2)<=3
stats=Counter()
for i,L in sorted(v.items()):
 n,e,k=i
 for j,Q in sorted(v.items()):
  if j<i:continue
  m,f,r=j
  if n+m!=10 or e+f!=6 or tuple(sorted(k+r))not in [(1,1),(2,)]:continue
  a,b=n+sum(k),m+sum(r)
  for t,l in enumerate(L):
   for u,q in enumerate(Q):
    if i==j and t>u:continue
    print(l,q) if a>=b else print(q,l)
    stats[k+r, (max(a,b)-2*(f if a>=b else e))]+=1
print(stats,file=sys.stderr)
