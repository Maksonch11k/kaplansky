from pathlib import Path
import sys
from tasks import jobs
from collections import Counter
d=Path(sys.argv[1])
r=Counter();done=0;z=Counter();times=0
with open(d/'search.log','w')as f,open(d/'components.raw','w')as g:
 for task in jobs():
  name='.'.join(map(str,task))
  a=d/(name+'.ok')
  assert a.exists(),task
  line=a.with_suffix('.err').read_text().splitlines();_,plans,_,nodes=line[0].split()
  x=line[1].split()
  n,e,s,p,q,h=task
  assert [n,s,p,q,h,1]==list(map(int,x[:6]))and x[10]=='0'
  done+=1;times+=float(x[11])
  print(n,e,*x[1:],plans,nodes,file=f)
  if n==9:
   z[tuple(sorted(Counter([s,p,q]).values()))]+=int(x[8])
   continue
  for l in a.with_suffix('.out').read_text().splitlines():
   b=list(map(int,l.split()))
   assert b[:4]==[n,s,p,q]
   assert b[4].bit_count()==4*n-2*e
   r[n,2*n-e,tuple(sorted(Counter(i for i in [s,p,q]if i>=0).values()))]+=1
   print(name,l,file=g)
print('done',done,times,z)
