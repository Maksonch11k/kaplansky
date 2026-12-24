from pathlib import Path
from collections import Counter
import sys
if not __debug__:raise SystemExit('assertions needed')
folder=Path(sys.argv[1])
graphs={}
for data in Path('catalogue').glob('o-*.dat'):
 n,e=map(int,data.stem.split('-')[1:])
 graphs[n,e]=len(data.read_text().splitlines())
expected={(n,e,s)for n,e in graphs for s in range(-1 if n<11 else 0,n)}
cases={}
for l in (folder/'search.log').read_text().splitlines():
 n,e,s,done,trials,hits,finals,z,opens,sec,*vis=l.split()
 k=int(n),int(e),int(s)
 assert done=='1'and opens=='0'and k not in cases
 assert len(vis)==int(n) and vis[0]=='1' and vis[-1]==finals
 cases[k]=int(finals),float(sec),int(z)
assert expected==cases.keys()
partials=Counter();S=[];T=[];r=Counter()
for l in (folder/'components.raw').read_text().splitlines():
 n,s,m,*pairs=map(int,l.split())
 assert len(pairs)==4*n-m.bit_count()
 assert n<11 and -1<=s<n
 assert sorted(pairs)==[i for i in range(4*n)if not(m>>i&1)]
 partials[n,len(pairs)//2,s]+=1
 r[s>=0,n,m.bit_count()]+=1
 (S if s>=0 else T).append((n,m.bit_count(),l))
for k,(f,*_)in cases.items():
 if k[0]<11:assert partials[k]==f
assert set(partials)<=expected
assert {n for a,n,m in r if m==4}=={1}
ct=Counter()
for n,m,l in S:
 for k,h,b in T:
  if n+k==11 and m+h==12:
   assert n<=3 or k==1
   ct[n,k]+=1
   print((l if n>k else b),(b if n>k else l))
assert ct=={(3,8):372,(10,1):16,(2,9):16,(1,10):322}
print('tasks',len(cases),'graphs',sum(graphs.values()),'sec',sum(p[1]for p in cases.values()),'connected',sum(p[0]for k,p in cases.items()if k[0]==11),'pairs',ct,file=sys.stderr)
