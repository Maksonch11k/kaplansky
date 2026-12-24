from itertools import product,combinations_with_replacement
from collections import Counter
from functools import lru_cache

def bits(v):
    while v:
        yield (v&-v).bit_length()-1
        v&=v-1

def masks(c,wide):
    for gaps in product(range(1,16 if wide else 10), repeat=c-1):
        m=1
        for g in gaps:m=(m<<g)^1
        yield m

def endpoints(m):
    return list(bits(m^(m<<3))),list(bits(m^(m<<1)^(m<<2)^(m<<3)))

@lru_cache(None)
def coarse(c):
    ans=set()
    for m in masks(c,False):
        u,v=endpoints(m)
        if max(len(u),len(v))>12-c:continue
        a=Counter(i%6 for i in u)
        b=Counter(i%6 for i in v)
        ans.add(tuple((a[j],b[j]) for j in range(6)))
    return ans

@lru_cache(None)
def forms(c,r,s):
    ans=set()
    for sig in coarse(c):
        if s==6:
            w=[(u,0)for u,v in sig if u]+[(0,v)for u,v in sig if v]
        else:
            w=[(sig[(j+s)%6][0],sig[j][1])for j in range(6)]
        t=tuple(sorted(e for e in w if e!=(0,0)))
        if len(t)>=r or len(t)<2 or s==6 and len(t)<3:continue
        ans.add(t)
    return ans

def match(A):
    if not A:return True
    if not A[0]:return match(A[1:])
    def rec(j,L):
        if j==len(A):return not L and match(A[1:])
        if len(L)<len(A)-j and rec(j+1,L):return True
        for e in set(L):
            if e[::-1] not in A[j]:continue
            A[j].remove(e[::-1]);L.remove(e)
            if rec(j+1,L):return True
            L.append(e);A[j].append(e[::-1])
        return False
    return rec(1,A[0][:])

def solutions(sizes,r,s):
    a=list(Counter(sizes).items())
    def gen(k,T,total):
        if k==len(a):
            if not total:yield T
            return
        c,n=a[k]
        for w in combinations_with_replacement(forms(c,r,s),n):
            yield from gen(k+1,T+w,total+sum(x-y for q in w for x,y in q))
    for W in gen(0,(),0):
        z=Counter(e for q in W for e in q)
        if any(z[e]!=z[e[::-1]] for e in z):continue
        if match([list(u)for u in W]):yield W

def sizes(n,r,a=1):
    if not r:
        if not n:yield ()
        return
    for i in range(a,min(n//r,6)+1):
        for t in sizes(n-i,r-1,i):yield (i,)+t

@lru_cache(None)
def refine(c,s,q):
    assert c<=3
    ans=set()
    for m in masks(c,True):
        u,v=endpoints(m)
        a=[[k-s for k in u if (k-s)%6==j] for j in range(6)]
        b=[[k for k in v if k%6==j]for j in range(6)]
        if s==6:
            w=[(len(x),0) for x in a if x]+[(0,len(y))for y in b if y]
            z=()
        else:
            w=[(len(x),len(y)) for x,y in zip(a,b) if x or y]
            z=tuple(sorted((len(x),len(y),((min(y)-min(x))//6)%2)
                           for x,y in zip(a,b) if x and y))
        if tuple(sorted(w))==q:ans.add((z,m.bit_length()-1))
    assert ans
    return ans

before=after=0
for r in range(4,9):
    for s in range(7):
        for A in sizes(12,r):
            for W in solutions(A,r,s):
                before+=1
                for L in product(*(refine(c,s,q) for c,q in zip(A,W))):
                    z=Counter(e for w,k in L for e in w)
                    if any(z[a,b,j]!=z[b,a,1-j] for a,b,j in z):continue
                    after+=1
                    assert max(k for w,k in L)<=2
                    print(r,s,A)
print(before,after)
