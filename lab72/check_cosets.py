"""Independent check of the two frozen five-column inputs. No solver imports."""
import json
from pathlib import Path
from functools import lru_cache
from itertools import chain
cases = json.loads((Path(__file__).parent/'points.json').read_text())
def inv(w):
    return tuple(-x for x in reversed(w))
def red(w):
    ans = []
    for x in w:
        if ans and ans[-1] == -x:
            ans.pop()
        else:
            ans.append(x)
    return tuple(ans)
def relation(w):
    w = red(w)
    while w and w[0] == -w[-1]:
        w = w[1:-1]
    return next(w[:k] for k in range(1,len(w)+1) if w[:k]*(len(w)//k)==w) if w else ()
def reduce_basis(edges):
    # A0=B0=1. Solve a relation containing exactly one occurrence of
    # a letter, substitute everywhere and freely reduce. Only roots
    # of relations (never of inequalities) use torsion-freeness.
    symbols = [()] + [(i,) for i in range(1,10)] + [()] + [(i,) for i in range(10,14)]
    A,B = symbols[:10],symbols[10:]
    rels = [relation(A[r]+B[i]+inv(B[j])+inv(A[s])) for i,j,r,s in edges]
    while any(rels):
        options = [(len(w),k,pos) for k,w in enumerate(rels) for pos,x in enumerate(w)
                   if sum(abs(y)==abs(x) for y in w)==1]
        assert options,rels
        _,k,pos = min(options)
        w = rels.pop(k)
        x = w[pos]
        v = inv(w[pos+1:]+w[:pos])
        def sub(z):
            return red(chain.from_iterable(v if a==x else inv(v) if a==-x else (a,) for a in z))
        symbols = list(map(sub,symbols))
        rels = [relation(sub(w)) for w in rels]
    return symbols[:10],symbols[10:]
def powers(edges):
    A,B = reduce_basis(edges)
    x = abs(B[1][0])
    def exponent(w):
        assert all(abs(a)==x for a in w)
        return sum(a//x for a in w)
    p,q = [],[]
    marker = None
    for w in A:
        if w and abs(w[0])!=x:
            marker = marker or w[0]
            assert marker==w[0]
            q.append(exponent(w[1:]))
        else:
            p.append(exponent(w))
    d = list(map(exponent,B))
    def normal(a):
        assert len(set(a))==len(a)
        return tuple(sorted(x-min(a) for x in a))
    return normal(p),normal(q),normal(d)

def verify(p,q,d,m):
    left=m-len(d)
    def conv(t):
        result=set()
        for k in d:
            result.symmetric_difference_update(k+u for u in t)
        return frozenset(result)
    u,v=conv(p),conv(q)
    def possible(first,second,start,end,stamps):
        moves = [(first,second,True)]+[(s,t,False) for s,t in stamps if s or t]
        bounds = [max(len(r[j]) for r in moves) for j in (0,1)]
        @lru_cache(None)
        def search(a,b,credit):
            if not a and not b:
                return True
            if len(a)>credit*bounds[0] or len(b)>credit*bounds[1]:
                return False
            layer = int(len(b)>len(a))
            goal = max((a,b)[layer])
            for tick in moves:
                for x in tick[layer]:
                    shift=goal-x
                    if tick[2] and shift in d:
                        continue
                    a1=a.symmetric_difference(y+shift for y in tick[0])
                    b1=b.symmetric_difference(y+shift for y in tick[1])
                    if search(a1,b1,credit-1):
                        return True
            return False
        hit=search(start,end,left)
        search.cache_clear()
        return hit
    W=max(max(p),max(q))
    limit=max(d)+(left+1)*W
    tested=0
    for step in range(2,W+2):
        for sign in [1,-1]:
            def chunks(poly):
                return [tuple(sign*t for t in poly if t%step==r) for r in range(step)]
            P,Q=chunks(p),chunks(q)
            if not possible(p,(),u,frozenset(),[(s,()) for s in Q]):
                continue
            if not possible((),q,frozenset(),v,[((),s) for s in P]):
                continue
            assert step<=W
            assert not possible(p,q,u,v,[(s,()) for s in Q]+[((),s) for s in P])
            if sign==-1:
                continue
            # Independently enumerate the residue of r in b a^r b = a^s.
            for r in range(step):
                for delta in range(-limit-step,limit+step+1):
                    if (2*r-delta)%step:continue
                    s=r-delta
                    pair=[(Q[i],tuple(delta+t for t in P[(i+s)%step])) for i in range(step)]
                    assert not possible(p,q,u,v,pair)
                    tested+=1
    return tested

if __name__=='__main__':
    if not __debug__:
        raise RuntimeError("Run with assertions enabled")
    for point in cases[5:7]:
        parts = powers(point['E'])
        print(point['root']['key'],parts,"two-way patterns",verify(*parts,10),flush=True)
