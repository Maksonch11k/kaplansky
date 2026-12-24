from collections import defaultdict
from redsig import *
def shapeclass(p):return (len(p[0]),len(p[1]))
@lru_cache(None)
def sig(p):
    O,V=p
    return tuple(sorted(list((u,1)for u in O)+list((u,-1)for u in V)))
def hist(h,L,d=1):
    for u,k in sig(L):
        h[u]+=d*k
        if not h[u]:del h[u]
# All ordinary outputs have singleton or consecutive support. For j>=3
# every incoming double from B_2j must be supplied by an exception.
def all_configs(n,e):
    for ex in parts(e):
        C=reduce_profiles(ex)
        if any(not c for c in C):continue
        L=C[0];X=C[2:];O=Counter();P=[]
        def norm(i,k):
            if k<0:return
            if i>=3:
                b=L[i];o,v=b
                upper=k
                if len(v)==1 and O[v[0]]<=0:upper=0
                if i>=4:
                    W=max(o,key=len)
                    upper=min(upper,max(0,-O[W]))
                yield from norm(i-1,k)
                for d in range(1,upper+1):
                    hist(O,b);P.append(b)
                    yield from norm(i-1,k-d)
                for _ in range(upper):hist(O,P.pop(),-1)
                return
            T=[(0,),(0,1)]
            if any(u not in T for u in O):return
            # A1:-unit B2:+2 unit-double C3:-unit+double
            B=(k-O[T[0]])//3
            if 3*B!=k-O[T[0]]:return
            C=B-O[T[1]];A=k-B-C
            if min(A,B,C)<0:return
            yield tuple(P)+tuple([L[0]]*A+[L[1]]*B+[L[2]]*C)

        # Each rare shape must be matched by some exceptional profile.
        avail=[set(a for p in L for a in p[i])for i in [0,1]]
        classes={r:X[j] for j,r in enumerate(ex)}
        nxt=defaultdict(list)
        for r,Lx in classes.items():
            for j,p in enumerate(Lx):
                for i in [0,1]:
                    for a in set(p[i]):
                        nxt[a,i].append((r,j))
        remain=Counter(ex)
        memo=set()
        def exceptional(done):
            if done in memo:return
            if len(done)==len(ex):
                for a,d in O.items():
                    if a not in avail[int(d>0)]:return
                memo.add(done)
                yield from norm(len(L)-1,n-len(done))
                return
            choices=None
            for a,d in O.items():
                target=int(d>0)
                if a in avail[target]:continue
                allowed=nxt[a,target]
                if not allowed:return
                if choices is None or len(allowed)<len(choices):
                    choices=allowed
            if choices is None:
                r=min((r for r in remain if remain[r]),key=lambda r:len(classes[r]))
                choices=((r,j) for j in range(len(classes[r])))
            if len(done)<=len(ex)-2:memo.add(done)
            for r,j in choices:
                if remain[r]==0:continue
                p=classes[r][j];hist(O,p);P.append(p)
                remain[r]-=1
                yield from exceptional(tuple(sorted(done+((r,j),))))
                remain[r]+=1
                P.pop();hist(O,p,-1)
        yield from exceptional(())
def possible(P,Cadj=0):
    c=[i for i,p in enumerate(P)if shapeclass(p)==(2,2)]
    if not c:return False
    for i,typ in enumerate(P):
        for d in [0,1]:
            for u in typ[d]:
                if sum(1 for j,w in enumerate(P)if i!=j and (Cadj or i not in c or j not in c)and u in w[1-d])<typ[d].count(u):return False
    return True
