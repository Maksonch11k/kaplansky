"""Independently verify support and induction lists. 6.4 is only the group oracle."""
from ctypes import CDLL,c_uint64,c_int
from functools import lru_cache
import sys
if not __debug__: raise RuntimeError("run without -O")
exclude=CDLL('./oracle.so').excluded
exclude.argtypes=(c_uint64,c_uint64)
exclude.restype=c_int
@lru_cache(None)
def bad(a,b=0):
    return bool(exclude(a,b) or b and exclude(b,a))
def inv(x):return tuple(-i for i in reversed(x))
def multiply(x,y):
    i=0
    while i<min(len(x),len(y)) and x[-1-i]==-y[i]: i+=1
    return x[:len(x)-i]+y[i:]
@lru_cache(None)
def root(x):
    while x and x[0]==-x[-1]:x=x[1:-1]
    if not x:return 0
    for i in range(1,len(x)+1):
        if x[:i]*(len(x)//i)==x:
            x=x[:i];break
    assert len(x)<=31
    s=tuple(2*(abs(i)-1)+(i<0) for i in x)
    code=1
    for t in min(y[j:]+y[:j] for y in [s,tuple(t^1 for t in s[::-1])] for j in range(len(s))):
        code=code*4+t
    return code
def check(l):
    toks=list(map(int,l.split()[1:]));n,m,d=toks[:3];toks=toks[3:]
    assert n in (6,7,8) and m>=n and n*m<=80
    words=[]
    for j in range(n+m):
        size=toks.pop(0)
        assert 0<=size<=32 and len(toks)>=size
        w=tuple(toks[:size]);del toks[:size]
        assert all(abs(t) in (1,2) for t in w) and all(t!=-u for t,u in zip(w,w[1:]))
        words.append(w)
    assert d==len(toks)
    A,B=words[:n],words[n:]
    bans={root(multiply(a,inv(b))) for s in (A,B) for a in s for b in s if a!=b}
    assert len(set(A))==n and len(set(B))==m
    X=[]
    for j,b in enumerate(B):
        for i,a in enumerate(A):
            w=multiply(a,b)
            h=next((l for l,q in enumerate(X) if q[0]==w),None)
            if h is None:X.append((w,i,j))
            else:
                X[h]=X[-1];X.pop()
    D=[{} for _ in X]
    for i,(w,p,q) in enumerate(X):
        for j,(v,r,s) in enumerate(X[:i]):
            if r==p or s==q:continue
            u=root(multiply(w,inv(v)))
            assert u
            if u not in bans and not bad(u):D[i][j]=D[j][i]=u
    removed=set(bans)
    for u in toks:
        if u in removed:continue
        assert any(u in x.values() for x in D)
        cells=set(range(len(D)))
        for i in list(sorted(cells)):
            if i not in cells:continue
            for j in sorted(cells):
                if D[i].get(j)==u:
                    cells.difference_update((i,j));break
        while True:
            assert cells, ('not an obstruction',u)
            graph={i:set() for i in cells}
            for i in sorted(cells):
                s=graph[i]
                for j,q in D[i].items():
                    if j in cells and q not in removed and not bad(u,q): s.add(j)
                if len(s)<2:break
            if not s:break
            if len(s)==1:
                cells.difference_update({i,*s});continue
            while cells:
                todo=[cells.pop()];count=0
                while todo:
                    vs=graph[todo.pop()]&cells;count+=1
                    todo.extend(vs);cells-=vs
                if count%2:break
            else:raise ValueError(('no odd component',u))
            break
        removed.add(u)
    assert any(all(q in removed for q in x.values()) for x in D)
    return d
for p in sys.argv[1:]:
    count=0;good=0;steps=0
    for l in open(p):
        if not l.startswith('S '):continue
        count+=1
        try:
            steps+=check(l);good+=1
        except Exception as e:
            print('failed',p,count,e,flush=True)
    print(p,good,count,steps,bad.cache_info(),flush=True)
    assert count>0 and count==good
