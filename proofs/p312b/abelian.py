from math import gcd
from itertools import product, combinations_with_replacement
from collections import Counter

def bits(v):
    return [i for i in range(v.bit_length()) if v>>i&1]
def count(v,h):
    return tuple(sorted(Counter(i%h for i in bits(v)).values()))

results=[]
for p in range(1,10):
    for e in range(-18,p):
        if not e or gcd(p,e)!=1 or (p,e)==(1,-1):continue
        P=sum(1<<(j-min(e,0)) for j in (0,p,2*p,e))
        C=0
        R=1
        for i in range(9*P.bit_length()):
            if not (R>>i&1):continue
            C^=1<<i
            R^=P<<i
            if C.bit_count()>9:break
            U=C^(C<<p)
            if R.bit_count()!=1 or U.bit_count()>10:continue
            assert C.bit_count()>=3 and U.bit_count()>=4
            V=1^R
            for h in range(3,max(V.bit_length(),U.bit_length())+1):
                a,b=len(count(U,h)),len(count(V,h))
                if a+b<=3 or h>=5 and max(a,b)<=3:
                    results.append((p,e,C.bit_count(),U.bit_count(),h))
print(results)
assert results==[(1,-3,7,6,7),(2,1,3,4,5)]

choices=set()
for c in range(2,6):
    for gaps in product(range(1,10),repeat=c-1):
        C=1
        for g in gaps:C=(C<<g)^1
        U=C^(C<<2)
        V=U^(C<<1)^(C<<4)
        a,b=count(U,5),count(V,5)
        if len(a)<=3 and len(b)<=3 and sum(a)+sum(b)<14:
            choices.add((c,a,b))
for W in combinations_with_replacement(sorted(choices),4):
    if sum(c for c,a,b in W)!=12:continue
    if sum(sum(a) for c,a,b in W)!=14 or sum(sum(b) for c,a,b in W)!=14:continue
    print(W)
    assert any(any(b.count(z)>sum(x.count(z) for j,(_,x,_) in enumerate(W) if j!=i)
                   for z in b) for i,(_,a,b) in enumerate(W))
