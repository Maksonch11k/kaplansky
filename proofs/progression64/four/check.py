"""Reconstruct the unordered mask space and check every replayed profile."""
from pathlib import Path
import sys

if not __debug__:
    raise RuntimeError("Python assertions required")

def all_masks():
    # Build single masks by appending one new position. Independently
    # enumerate multisets in order (weight, mask), with repetitions.
    masks = {1:[1]}
    for d in range(2,10):
        masks[d] = sorted((m<<k)|1 for m in masks[d-1] for k in (1,2))
    def visit(d,lo,left,count):
        if not count:
            if not left:
                yield ()
            return
        for size in range(d,left//count+1):
            if count==1 and left!=size:
                continue
            for m in masks[size]:
                if size==d and m<lo:
                    continue
                for tail in visit(size,m,left-size,count-1):
                    yield (m,)+tail
    return set(visit(1,1,12,4))

def weight(ms):
    ans = 0
    for m in ms:
        ex = [i for i in range(m.bit_length()) if (m>>i)&1]
        if len(ex)%2:
            return 100
        ans += sum(y-x for x,y in zip(ex[::2],ex[1::2]))
    return ans

def read(path):
    return [tuple(map(int,line.split())) for line in Path(path).read_text().splitlines()]

universe = all_masks()
assert len(universe)==2791
remaining = {ms for ms in universe if any(m&(m<<1) for m in ms)}
data = read(sys.argv[1])
rows = read(sys.argv[2])
assert len(data)==len(rows)==len(remaining)==2776
small = visits = maps = joined = trials = 0
for i,(profile,row) in enumerate(zip(data,rows)):
    j,k,q,r,*ms = profile
    assert (j,k,len(ms))==(i,4,4)
    remaining.remove(tuple(sorted(ms,key=lambda m:(bin(m).count('1'),m))))
    assert q==sum(bin(m&(m<<1)).count('1') for m in ms)
    assert 2*(12-r)==sum(bin(m^(m<<1)^(m<<2)).count('1') for m in ms)
    idx,common,w,n,h,a,b,c = row
    assert (idx,common,w)==(i,r,weight(ms))
    assert min(n,h,a,b,c)>=0 and a==b
    if w<10:
        assert n==h==a==b==c==0
        small+=1
    else:
        assert n>0
    visits+=n
    maps+=h
    joined+=a
    trials+=c
assert not remaining
assert (small,visits,maps,joined,trials)==(149,79541429,101595,153908,71420)
print('profiles',len(universe),'with adjacent pair',len(rows),'short quotient',small)
print('nodes',visits,'maps',maps,'pairs',joined,'trials',trials)
