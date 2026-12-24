from match import *
from itertools import combinations
assert __debug__
C,D=cases(),data()
def generators(s):
 i,j,k=s
 return [(i,j),(0,k)]
def profiles(r):
 A={}
 for b in atoms(r):
    f,a=b
    A[b]=[(tuple(sorted(u)),tuple(sorted(v)))for u,v in D[f][a].values()]
 for q in C:
    if len(q)!=r:continue
    for blocks in product(*(A[b] for x in q for b in x)):
       i=0;z=[]
       for x in q:
          z.append(blocks[i:i+len(x)]);i+=len(x)
       if all(z[a]<=z[a+1]for a in range(1,r-1)if q[a]==q[a+1]):yield tuple(z)
@lru_cache(500000)
def clats(atom,p,G):
 u,v=atom; pi=inv(p)
 bins={}
 for k,X in enumerate(atom):
    for x in X:
       h=mul(pi,x)if not k else x
       for t in bins:
          if mem(G,diff(h,t)):
             bins[t][k].append(x);break
       else:
          bins[h]=[[],[]];bins[h][k].append(x)
 return tuple(bins),tuple((tuple(a),tuple(b))for a,b in bins.values())
@lru_cache(500000)
def add(G,y):
 return gen(generators(G)+[y])
def candidates(A,r):
 prev=set()
 for atom in A:
    u,v=atom
    for p in {diff(x,y)for x in u for y in v}-prev:
       prev.add(p);pi=inv(p)
       seen=set()
       def go(G):
          if G in seen:return
          seen.add(G)
          if G==(1,0,1) or r==3 and G[2]in(1,2):return
          suff=[];diffs=set()
          for z in A:
             coords,bins=clats(z,p,G)
             if len(coords)>=r:
                for x,y in combinations(coords[:r],2):
                   yield from go(add(G,diff(x,y)))
                return
             suff.append(bins)
             diffs.update(diff(x,y)for x,y in combinations(coords,2))
          if any(q!=p and mem(G,mul(pi,q)) for q in prev):return
          yield G,p,suff
          for d in diffs:yield from go(add(G,d))
       yield from go((0,0,0))
@lru_cache(100000)
def opts(S,r):
 return list(set(permutations(S+(((),()),)*(r-1-len(S)))))
def weight(b):
 return len(b[0]),len(b[1])
@lru_cache(200000)
def invariant(A):
 return tuple(sorted((abs(i),abs(j) if i%2==0 else 0)for x,y in combinations(A,2)for i,j in [diff(x,y)]))
def direct(S,r,odd,merge=False):
 sizes=Counter()
 for z in S:
    if len(z)<2:return
    sizes.update(weight(w)for w in z)
 if any(sizes[x,y]!=sizes[y,x]or x==y and sizes[x,y]%2 for x,y in list(sizes)):return
 def rec(A):
    i=len(A)
    if i==r:yield A;return
    for B in opts(S[i],r):
       Q=B[:i]+(((),()),)+B[i:]
       if all(weight(Q[j])==weight(a[i])[::-1]for j,a in enumerate(A)):
          if merge and i==r-1:
             yield A+[Q]
             continue
          if odd and any(invariant(Q[j][0])!=invariant(a[i][1]) or invariant(Q[j][1])!=invariant(a[i][0]) for j,a in enumerate(A)):continue
          if i and not distinct(A+[Q]):continue
          yield from rec(A+[Q])
 yield from rec([])
def distinct(A):
 W=[]
 for i in range(len(A)):
   for j in range(i):
      a,b=A[i][j];c,d=A[j][i]
      if a and b:W.append((Counter(diff(x,y)for x in a for y in b),Counter(diff(x,y)for x in c for y in d)))
 labels=set(t for a,b in W for t in a|b)
 D=Counter(tuple((a[x],b[x])for a,b in W)for x in labels)
 return all(D[t]==D[tuple((j,i)for i,j in t)]and (n%2==0 or any(i!=j for i,j in t))for t,n in D.items())
def shapes(P,r):
 assert all(len(a)==1 for a in P)
 A=list(dict.fromkeys(b[0]for b in P))
 ix=[A.index(b[0])for b in P]
 seen=set()
 for N,p,S in candidates(A,r):
    key=tuple(tuple(sorted(x))for x in S),N[0]%2
    if key in seen:continue
    seen.add(key)
    for L in direct([S[i]for i in ix],r,N[0]%2):
       if distinct(L):yield L,N,p
def xt(L):
 def repeated(U,V):
    A=Counter(diff(x,y) for x in U for y in V)
    return {x for x in A if A[x]==2}
 return any(repeated(*L[i][j])=={I}and repeated(*L[j][i])=={inv(T)}
            for i,j in permutations(range(len(L)),2)if all(L[i][j]))
def closed(a,b):
 u,v=a;x,y=b
 P=y+tuple(mul(T,z)for z in x)
 Q=u+v
 if not P:return not Q
 if not all(diff(z,P[0])[1]==0 for z in P):return True
 return sorted(diff(z,min(P))for z in P)==sorted(diff(z,min(Q))for z in Q) and sorted(diff(z,min(P))for z in y)==sorted(diff(z,min(Q))for z in u)
def solve(L,Y,Z):
 assert xt(L[:3])
 i=next(i for i,(y,z)in enumerate(zip(Y,Z))if any(y)and any(z))
 A,B=L[i][3]
 P=B+tuple(mul(T,z)for z in A)
 assert all(diff(z,P[0])[1]==0 for z in P)
 y=(Y[i][0]+Y[i][1])[0];z=(Z[i][0]+Z[i][1])[0]
 for d in {diff(x,y)for x in P for y in P}:
    g=mul(inv(z),mul(d,y))
    U=[tuple(a+tuple(mul(t,g)for t in b)for a,b in zip(u,v))for u,v in zip(Y,Z)]
    if not all(closed(w,L[i][3])for i,w in enumerate(U)):continue
    yield g,U
def merged(P,r):
 P=sorted(P,key=len)
 if len(P[-1])==1:
    yield from shapes(P,r)
    return
 assert len(P[-1])==2 and len(P[-2])==1
 A=list(dict.fromkeys(x for b in P for x in b))
 ix=[A.index(b[0])for b in P[:-1]]
 i,j=map(A.index,P[-1])
 seen=set()
 for N,p,S in candidates(A,r):
    key=tuple(tuple(sorted(x))for x in S),N[0]%2
    if key in seen:continue
    seen.add(key)
    L=[S[q]for q in ix]
    if min(map(len,L))<2:continue
    for z in opts(S[j],r):
       y=S[i]+(((),()),)*(r-1-len(S[i]))
       s=tuple((a+c,b+d)for (a,b),(c,d)in zip(y,z)if a or b or c or d)
       if len(s)<2:continue
       for W in direct(L+[s],r,N[0]%2,True):
          for perm in permutations(range(r-1)):
             Y=[y[i]for i in perm];Z=[z[i]for i in perm]
             if not all(tuple(a+b for a,b in zip(aa,bb))==ww for aa,bb,ww in zip(Y,Z,W[-1])):continue
             assert r==4
             for g,U in solve(W,Y,Z):yield W[:-1]+[tuple(U)+(((),()),)],N,p
