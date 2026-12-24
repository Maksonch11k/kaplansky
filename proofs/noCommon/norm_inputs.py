from pathlib import Path
from itertools import permutations
import sys
from general import norm,inv,mul
dest=Path(sys.argv[1])
for count,l in enumerate(open('logs/reroot.raw')):
 h,r,k,n,out,*p=map(int,l.split())
 if k!=3:continue
 assert n==4 and r in (2,3)
 edges,p=p[:4*n],p[4*n:]
 words=[]
 while p:
  length=p.pop(0)
  words.append(tuple(p[:length]));p=p[length:]
 A=words[:5];B=words[5:8];R=words[8:]
 assert set([()]+[(i+1,)for i in range(r)])<=set(A)
 if r==2 and not R:A,B=norm(A,B)
 D={}
 for i,j in permutations(range(5),2):D.setdefault(mul(inv(A[j]),A[i]),[]).append((i,j))
 K=list(D);E={e:k for k,w in enumerate(K)for e in D[w]}
 assert max(map(len,D.values()))<=2 and len(K)<=20
 assert max(map(len,A+B+K+R))<32
 print(count,h,r,k,0,len(K),len(R))
 with open(dest/('n%d'%h),'w')as f:
  print(count,len(K),0,r,k,len(R),file=f)
  for w in A+B+R+K:print(len(w),*w,file=f)
  print(*(E.get((i,j),20)for i in range(5)for j in range(5)),file=f)
  print(*(K.index(inv(d))for d in K),file=f)
  print(n,*edges,file=f)
