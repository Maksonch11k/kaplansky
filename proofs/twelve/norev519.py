import sys
from dirs import gen,diff,Counter,mem,subgroups,permutations,cases,data
from itertools import product
from functools import lru_cache
C,D=cases(),data()
def full(s):
 y=next(iter(s))
 return gen([diff(x,y) for x in s])==(1,0,1)
@lru_cache(None)
def deg(atom):
 f,a=atom
 return {(1+full(u),1+full(v)) for u,v in D[f][a].values()}
def ind(b,p):
 return max(min(d[p] for d in deg(k)) for k in b)
@lru_cache(None)
def options(f,a):
 return list(D[f][a].values())
@lru_cache(None)
def allocations(n,k):
 return [(i,)+l for i in range(n+1) for l in allocations(n-i,k-1)] if k else [()] if n==0 else []
def matrices(q):
 r=len(q)
 assert all(len(b)==1 for b in q)
 def rec(i,V,M):
    if i==r:
        yield M;return
    f,a=q[i][0]
    for b in allocations(a[1],r):
       if b[i] or any(t>w for t,w in zip(b,V)) or any(t and u[i]for t,u in zip(b,M)):continue
       if sum(t>0 for t in b)<ind(q[i],0):continue
       if sum(t[i]>0 for t in M)+sum(t==0 for t in b[i+1:])<ind(q[i],1):continue
       yield from rec(i+1,tuple(w-t for t,w in zip(b,V)),M+[b])
 yield from rec(0,tuple(b[0][1][2]for b in q),[])
def good(q,r):
 return all(ind(b,0)+ind(b,1)<r for b in q) and all(sum(ind(b,p) for b in q)<=r*(r-1)//2 for p in (0,1))
@lru_cache(None)
def parts(A):
 d={diff(x,y) for S in A for x in S for y in S}
 D=subgroups(d)
 D.pop((1,0,1),None)
 Q={}
 for h in D:
    T=[]
    for S in A:
        k=[]
        for x in S:
            for a in k:
                if mem(h,diff(x,a[0])):a.append(x);break
            else:k.append([x])
        T.append(tuple(tuple(a)for a in k))
    Q.setdefault(tuple(tuple(sorted(map(len,k)))for k in T),set()).add(tuple(T))
 return Q
def assign(B,M):
 def genrow(b,m):
    for p in permutations(b):
        if tuple(map(len,p))==tuple(t for t in m if t):
            it=iter(p)
            yield tuple(next(it) if t else () for t in m)
 for b in B:
    yield from product(*(genrow(x,y)for x,y in zip(b,M)))
def fingerprint(T):
    A=[s for row in T for s in row if len(s)>1]
    d=[Counter(diff(x,y)for x in s for y in s if x!=y)for s in A]
    return tuple(sorted(tuple(v[g]for v in d)for g in set().union(*d)))
def tr(A):return tuple(zip(*A))
def checks(r):
 for i,q in enumerate([q for q in C if len(q)==r]):
    if not good(q,r):continue
    M=list(matrices(q))
    if not M:continue
    l=0;t=0
    for A in product(*(options(*b[0]) for b in q)):
       U,V=[parts(tuple(tuple(sorted(a[p]))for a in A))for p in (0,1)]
       for m in M:
          z=tuple(tuple(sorted(t for t in u if t))for u in m)
          z1=tuple(tuple(sorted(t for t in u if t))for u in tr(m))
          if z not in U or z1 not in V:continue
          l+=1
          X={fingerprint(T) for T in assign(U[z],m)}
          Y={fingerprint(tr(T)) for T in assign(V[z1],tr(m))}
          if X&Y:t+=1;yield i,m,U[z],V[z1]
    print(r,i,len(M),l,t,flush=True)

if __name__=="__main__":
 assert __debug__
 for r in (3,4,5):
    n=len(list(checks(r)))
    print("classes",r,"examined",sum(len(q)==r for q in C),"passed",n,flush=True)
    assert n==0
