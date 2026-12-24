"""Sparse product matchings. All equations over the integers."""
from math import gcd
from collections import Counter

def simplify(row):
    a=gcd(*row)
    if not a:return row
    j=next(i for i,v in enumerate(row) if v)
    if row[j]<0:a=-a
    return tuple(i//a for i in row)

def reduce(row,base):
    for j,r in base:
        if row[j]:
            row=simplify(tuple(x*r[j]-y*row[j] for x,y in zip(row,r)))
    return row

def add(row,base):
    row=reduce(row,base)
    if not any(row):return base
    j=next(i for i,v in enumerate(row) if v)
    return base+[(j,simplify(row))]

def difference(a,b):
    return tuple(x-y for x,y in zip(a,b))

def gen(u,v):
    n=2*(u+v-2)
    unit=[tuple(int(i==j) for i in range(n)) for j in range(n)]
    zero=(0,)*n
    parts=[]
    for k in (u,u,v,v):
        parts.append([zero]+[unit.pop() for _ in range(k-1)])
    adj=[difference(a,b) for p in parts for a,b in zip(p[1:],p)]
    same = []
    if u==v:
        for i,j in [(0,2),(0,3)]:
            same.append([difference(a,b) for a,b in zip(parts[i][1:],parts[j][1:])])
    cells=[]
    for k in (0,2):
        seq=[(k,i,j,tuple(x+y for x,y in zip(a,b))) for i,a in enumerate(parts[k]) for j,b in enumerate(parts[k+1])]
        cells+=seq[1:-1]
        if not k: high=seq[-1][-1]
        else:base=add(difference(high,seq[-1][-1]),[])
    def done(base):
        free=[j for j in range(n) if not any(i==j for i,_ in base)]
        forms=[]
        for j in free:
            out=[0]*n
            out[j]=1
            for i,r in reversed(base):
                b=-sum(a*x for a,x in zip(out,r))
                out=[v*r[i] for v in out]
                out[i]=b
                assert sum(a*x for a,x in zip(out,r))==0
            forms.append(simplify(tuple(out)))
        return tuple(tuple(tuple(sum(a*x for a,x in zip(f,row)) for f in forms) for row in p) for p in parts)
    def rec(cells,base):
        if len(base)==n:return
        if any(not any(reduce(r,base)) for r in adj):return
        if any(all(not any(reduce(r,base)) for r in group) for group in same):return
        if not cells:
            yield done(base)
            return
        k,i,j,a=cells[0]
        for h,(l,s,t,b) in enumerate(cells[1:],1):
            if l==k and (s-i)*(t-j)>=0:continue
            yield from rec(cells[1:h]+cells[h+1:],add(difference(a,b),base))
    yield from rec(cells,base)

def clean(p):
    m=len(p[0][0])
    diffs=[difference(b,a) for group in p for a,b in zip(group,group[1:])]
    if any(not any(v) for v in diffs):return False
    if m==1:return all(v[0]>0 for v in diffs)
    while m:
        pos=[r for r in diffs if r[-1]>0]
        neg=[r for r in diffs if r[-1]<0]
        rem=[r[:-1] for r in diffs if not r[-1]]
        for a in pos:
            for b in neg:
                rem.append(tuple(a[-1]*y-b[-1]*x for x,y in zip(a[:-1],b[:-1])))
        if any(not any(v) for v in rem):return False
        m-=1
        diffs=rem
    return True

def inspect(p):
    a,b,c,d=p
    r,s=(1,0),(0,1)
    z=(0,0)
    rect=(z,r,s,(1,1))
    if set(a)==set(rect) and set(b)==set(rect):
        assert {c,d}=={(z,(2,0)),(z,(0,2))}
        return "rectangles"
    if set(b)==set(rect):
        a,b=b,a
    assert set(a)==set(rect)
    j=b[1]
    assert j in (r,s)
    k=s if j==r else r
    times=lambda i:tuple(i*x for x in j)
    assert b==(z,j,times(2),times(3))
    assert {c,d}=={(z,k),(z,times(4))}
    return "interval"

if __name__=="__main__":
    for u,v in [(3,3),(4,2)]:
        c=Counter()
        data=set()
        for p in gen(u,v):
            if not clean(p):continue
            n=len(p[0][0])
            c[n]+=1
            if n>1:assert n==2 and u==4 and inspect(p)
            data.add(p)
        width=max(max(row[-1][0] for row in p) for p in data if len(p[0][0])==1)
        assert width<=(9 if u==3 else 7)
        print(u,v,c,len(data),width,Counter(inspect(p) for p in data if len(p[0][0])==2))
