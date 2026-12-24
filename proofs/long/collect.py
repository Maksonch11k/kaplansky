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
  n,e,s,p,h=task
  assert [n,s,p,h,1]==list(map(int,x[:5]))and x[9]=='0'
  done+=1;times+=float(x[10])
  print(n,e,*x[1:],plans,nodes,file=f)
  if n==10:
   z[s==p]+=int(x[7])
   continue
  for l in a.with_suffix('.out').read_text().splitlines():
   b=list(map(int,l.split()))
   assert b[:3]==[n,s,p]
   assert b[3].bit_count()==4*n-2*e
   r[n,2*n-e,tuple(sorted(Counter(i for i in [s,p]if i>=0).values()))]+=1
   print(name,l,file=g)
print('done',done,times,z)
