"""Independent rooted check of all 5-regular simple graphs on 12 points with <=2 triangles per point."""
from itertools import permutations, combinations
from pathlib import Path
from collections import defaultdict, Counter
import json

catalogue=json.loads(Path(__file__).with_name('tree16.json').read_text())
known=defaultdict(list)
coverage=Counter()
for record in catalogue:
    g=[set()for _ in range(12)]
    for i,j in record['edges']:
        assert 0<=i<j<12 and j not in g[i]
        g[i].add(j);g[j].add(i)
    assert all(len(s)==5 for s in g)
    tr=[sum(j in g[i] for i,j in combinations(s,2))for s in g]
    assert max(tr)<=2
    for v in range(12):
        if tr[v]!=max(tr):continue
        for ns in permutations(g[v]):
            ee=tuple((i,j)for i,j in combinations(range(5),2) if ns[i]in g[ns[j]])
            if ee not in [(),((0,1),),((0,1),(0,2)),((0,1),(2,3))]:continue
            f=sorted((sum(1<<i for i in range(5)if ns[i]in g[z]),z)for z in range(12) if z!=v and z not in g[v])
            key=ee,tuple(a for a,z in f)
            edges=frozenset((i,j)for i,j in combinations(range(6),2) if f[i][1]in g[f[j][1]])
            known[key].append((edges,record['original']))

def match(K,E):
    for edges,i in known[K]:
        if edges==E:
            coverage[i]+=1
            return
    m=K[1]
    for q in permutations(range(6)):
        if any(m[i]!=m[j]for i,j in enumerate(q)):continue
        r=frozenset(tuple(sorted((q[i],q[j])))for i,j in E)
        for edges,i in known[K]:
            if edges==r:
                coverage[i]+=1
                return
    raise RuntimeError((K,E))

def check(ee):
    e=len(ee)
    n=[set()for _ in range(5)]
    for i,j in ee:n[i].add(j);n[j].add(i)
    t=[len(s)for s in n]
    m=[0]*6
    def rows(i):
        if i==5:
            d=[5-a.bit_count()for a in m]
            tt=t+[sum((a>>i)&(a>>j)&1 for i,j in ee)for a in m]
            g=[set()for _ in range(6)]
            E=set()
            def close(u):
                if u==6:
                    match((ee,tuple(m)),E)
                    return
                for adj in combinations([v for v in range(u+1,6)if d[v]],d[u]):
                    added=[]
                    for v in adj:
                        w=m[u]&m[v]
                        for x in range(5):
                            if w>>x&1:added.extend((x,5+u,5+v))
                        for x in g[u]&g[v]:added.extend((x+5,5+u,5+v))
                        g[u].add(v);g[v].add(u);d[v]-=1
                        E.add((u,v))
                    for x in added:tt[x]+=1
                    if max(tt)<=e:close(u+1)
                    for x in added:tt[x]-=1
                    for v in adj:
                        g[u].remove(v);g[v].remove(u);d[v]+=1
                        E.remove((u,v))
            close(0)
            return
        i=4-i
        for cols in combinations(range(6),4-len(n[i])):
            if any(j<5 and m[j]==m[j+1]and j+1 not in cols for j in cols):continue
            add=[]
            for j in cols:
                for h in n[i]:
                    if m[j]>>h&1:add.extend((i,h))
                m[j]+=1<<i
            for x in add:t[x]+=1
            if max(t)<=e:rows(5-i)
            for x in add:t[x]-=1
            for j in cols:m[j]-=1<<i
    rows(0)
    print(ee,sum(coverage.values()),len(coverage),flush=True)
for tt in [(),((0,1),),((0,1),(0,2)),((0,1),(2,3))]:check(tt)
print(coverage)
assert len(coverage)==16 and sum(coverage.values())==136
