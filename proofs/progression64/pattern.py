from itertools import product
from collections import Counter
import math
m=12
def paths(n):
 for v in product([1,2],repeat=n-1):
    p=[0]
    for k in v:p.append(p[-1]+k)
    yield tuple(p)
def shape(p):
 mask=sum(1<<j for j in p)
 z=(mask^mask<<1^mask<<2)
 return (mask,z,2*len(p)-z.bit_count(),(mask&mask<<1).bit_count(),(mask&mask<<2).bit_count())
def blocks(n,lo=()):
 if not n:
    yield ();return
 for d in range(len(lo) or 1,n+1):
    for p in paths(d):
        if len(p)==len(lo) and p<lo:continue
        for tail in blocks(n-d,p):yield (p,)+tail
def usable():
 for b in blocks(m):
    if len(b)<3:continue
    data=[shape(row) for row in b]
    R=sum(t[2] for t in data)
    q=sum(t[3] for t in data)
    if R<0 or not q: continue
    r=R//2
    yield b,q,r
if __name__=='__main__':
 c=Counter(); group=Counter(); total=0
 for b,q,r in usable():
    c[q,r]+=1;group[len(b)]+=1;total+=1
 print(total,group)
 for q in range(1,11):print(q,[c[q,r]for r in range(10)])
