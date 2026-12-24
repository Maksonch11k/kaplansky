from k import *
from itertools import combinations_with_replacement
from functools import lru_cache
def norm(y):
 return min(tuple(sorted(mul(i,inv(j))for i in y))for j in y)
@lru_cache(None)
def data():
 A={}
 for f,m in [(special,8),(clusters,9-len(seed))]:
    A[f]=dict()
    for y,u,v in f(m):
        a=(len(y),len(u),len(v))
        assert a[2]>=4
        if sum(a[1:])>=18:continue
        k=norm(y)
        A[f].setdefault(a,{})[k]=(u,v)
 return A
@lru_cache(None)
def cases():
 d=data(); c=d[clusters];s=d[special]
 R=[]
 for r in (3,4):
  for a in s:
   for b in combinations_with_replacement(sorted(c),r-1):
    m,u,v=map(sum,zip(a,*b))
    if m!=10 or u!=v:continue
    for i in range(-1,6 if r==4 else 0):
     if i<0:q=[[(special,a)]]+[[(clusters,z)]for z in b]
     else:
       j,k=list(__import__('itertools').combinations(range(4),2))[i]
       q=[[(special,a)]]+[[(clusters,z)]for z in b];q[j]+=q.pop(k)
     if max(sum(x+y for _,(w,x,y) in k)for k in q)>=u:continue
     R.append(q)
 return R
if __name__=="__main__":
 print(len(cases()))
 for n in (3,4):
    print(n,Counter((f==special,a,len(data()[f][a]))for q in cases()if len(q)==n for c in q for f,a in c))

