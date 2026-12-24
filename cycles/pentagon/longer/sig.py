allow_inversion=False
from collections import Counter
from itertools import product,combinations,combinations_with_replacement
from functools import lru_cache
def shape(X):
    if not X:return ()
    g=tuple(min(3,j-i)for i,j in zip(X,X[1:]))
    return (0,)+(min(g,g[::-1]) if allow_inversion else g)
def slots(X):
    return tuple(sorted(s for k in (0,1) if(s:=shape([a//2 for a in X if a%2==k]))))
@lru_cache(None)
def profiles(r,M):
    A={}
    for n in range(r,2*M+1):
        for cut in combinations(range(1,n),r-1):
            for gap in product(range(1,8),repeat=r-1):
                X=[];h=0
                for a,b,g in zip((0,)+cut,cut+(n,),gap+(0,)):
                    X.extend(range(h,h+b-a));h+=b-a+g
                O=slots(X)
                if max(map(len,O))>M:continue
                V=slots(sorted(set(X)^{a+1 for a in X}))
                A.setdefault((O,V),tuple(X))
    return A
