from k import *
from itertools import combinations_with_replacement
from functools import lru_cache
def norm(y):
 return min(tuple(sorted(mul(i,inv(j))for i in y))for j in y)
def triangle(S):
 return any(mul(t,s) in S and mul(v,s) in S for s in S for t,v in [(inv(T),V),(T,inv(V))])
def score(a):
 m,u,v=a
 return (m-u//2,m,v)
@lru_cache(None)
def data():
 A={}
 for f,m in [(special,9),(clusters,8)]:
    A[f]=dict()
    for y,u,v in f(m):
        a=(len(y),len(u),len(v))
        assert a[2]>=4
        if sum(a[1:])>=22 or len(v)>=2*(12-len(y)):continue
        if len(seed)==2 and triangle(y):continue
        k=norm(y)
        A[f].setdefault(a,{})[k]=(u,v)
 return A
@lru_cache(None)
def cases():
 d=data(); c=d[clusters];s=d[special]
 R=[]
 for r in (3,4,5):
  for a in s:
   for b in combinations_with_replacement(sorted(z for z in c if z[0]<=14-a[0]-r),r-1):
    m,u,v=map(sum,zip(a,*b))
    if m!=12 or u!=v:continue
    if len(seed)==2 and any(score(z)>score(a)for z in b):continue
    seq=[(special,a)]+[(clusters,z)for z in b]
    def partitions(j,q):
      if len(q)+r-j<3:return
      if j==r:yield q;return
      yield from partitions(j+1,q+[[seq[j]]])
      for k in range(len(q)):
          yield from partitions(j+1,q[:k]+[q[k]+[seq[j]]]+q[k+1:])
    for q in partitions(1,[[seq[0]]]):
     if max(sum(x+y for _,(w,x,y) in k)for k in q)>=u:continue
     R.append(q)
 return R
if __name__=="__main__":
 print(len(cases()))
 for n in (3,4,5):
    p={(f,a)for q in cases()if len(q)==n for c in q for f,a in c}
    print(n,sum(len(q)==n for q in cases()),len(p),sum(len(data()[f][a])for f,a in p))

