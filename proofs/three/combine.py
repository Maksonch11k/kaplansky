from pathlib import Path
from collections import Counter,defaultdict
from itertools import product
import sys
p=Path(sys.argv[1])if len(sys.argv)>1 else Path('logs')
v=defaultdict(list)
for l in (p/'components.raw').read_text().splitlines():
 name,l=l.split(' ',1)
 n,s,t,q,m,*a=map(int,l.split())
 L=[1+[s,t,q].count(i) for i in range(n)]
 v[n,sum(L),m.bit_count()//2].append(' '.join(map(str,[n,m,*L,*a])))
keys=sorted(v)
stats=Counter()
def go(N,K,E,j=0,prefix=()):
 if N==K==E==0:
  rows=sorted(prefix,key=lambda k:-(k[1]+2*k[2]))
  for w in product(*(v[i]for i in rows)):
   print(len(rows),*w)
   stats[tuple(rows)]+=1
  return
 for idx in range(j,len(keys)):
  n,k,e=keys[idx]
  if n>N or k>K or e>E:continue
  go(N-n,K-k,E-e,idx,prefix+(keys[idx],))
go(9,12,6)
for s in stats:print(s,stats[s],file=sys.stderr)
print('tot',sum(stats.values()),file=sys.stderr)
