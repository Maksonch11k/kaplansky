from itertools import permutations, product, combinations
from functools import lru_cache
from collections import Counter
import math
def D(a):return a^(a<<1)^(a<<2)
def S(a):return tuple(j for j in range(a.bit_length()) if (a>>j)&1)
@lru_cache(None)
def inward(T,B,dual):
    out=[]
    for s in ((1,) if dual else (-1,1)):
        for b in B:
            diff=b-T[0]*s
            src=tuple(diff+s*z for z in T)
            if set(src)<=set(B):out.append((s,src))
    return out
@lru_cache(None)
def branches(a,b,r):
    m=12-r;T=S(D(a));B=S(b);A=S(a)
    k=m-len(T)
    L=math.gcd(*T)
    result=[]
    for s,X in inward(T,B,k>0):
        for U in combinations(S(D(b)),k):
            if k==0:
                result.append((s,X,U,(),L))
                continue
            for z in A:
                V=tuple(z+u-U[0] for u in U)
                if not set(V)<=set(A):continue
                l=math.gcd(L,*(v-V[0] for v in V),V[0]+U[0]-X[0])
                result.append((s,X,U,V,l))
    return result
def possible():
 for l in open('small'):
    ind,k,q,r,*B=map(int,l.split())
    if k!=3:continue
    for a,b,c in sorted(set(permutations(B))):
        if a>c:continue
        d,h,m=D(a).bit_count(),D(c).bit_count(),12-r
        if max(h,d)>min(b.bit_count(),m)or m-d>a.bit_count()or m-h>c.bit_count():continue
        for x,y in product(branches(a,b,r),branches(c,b,r)):
            if not set(x[2]).intersection(y[2]):
                yield ind,r,(a,b,c),x,y
if __name__=='__main__':
    ct=Counter();s=set()
    for i,r,b,x,y in possible():
        s.add(i);ct[x[-1],y[-1],r]+=1
    print(len(s),len(ct),sum(ct.values()),ct.most_common(20))
def emit():
    with open('unlinked.in','w') as f:
        for i,r,B,x,y in possible():
            edges=[]
            for side,(a,row,z)in enumerate(((B[0],x,0),(B[2],y,2))):
                _,X,U,V,h=row
                for p,k in zip(X,S(D(a))): edges.append((side,1,p,z,k))
                for p,k in zip(V,U): edges.append((side,z,p,1,k))
            assert len(edges)==24-2*r
            print(i,r,*B,*[b for edge in edges for b in edge],file=f)
if __name__=='__main__':emit()
