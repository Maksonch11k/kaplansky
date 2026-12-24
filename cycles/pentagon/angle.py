"""Cross-check pentagon orientation using wedges and binary elimination."""
from itertools import combinations
from collections import Counter
import sys
n=int(sys.argv[1])
stats=Counter()
for line in sys.stdin.buffer:
    stats['total']+=1
    assert line[0]==63+n
    it=iter(c-63>>i&1 for c in line[1:].rstrip()for i in reversed(range(6)))
    g=[set()for _ in range(n)]
    edge={}
    for i in range(n):
        for j in range(i):
            if next(it):
                g[i].add(j)
                g[j].add(i)
                edge[i,j]=edge[j,i]=1<<(len(edge)//2+1)
    assert all(3<=len(s)<=4 for s in g)
    if max(map(len,g))==3:continue
    assert all(not(g[i]&g[j]) for i,j in edge)
    stats['degree4']+=1
    used=set()
    eq=[]
    ok=True
    for v in range(n):
        for i,j in combinations(g[v],2):
            A=g[i]-{v}
            B=g[j]-{v}
            t=A&B
            if len(t)>1:
                ok=False
                break
            if t:
                if (v,i) in used or (v,j) in used:
                    ok=False
                    break
                used.update(((v,i),(v,j)))
            if t or any(g[u]&B for u in A):
                # signs of v-i and v-j with respect to v must differ.
                eq.append(edge[v,i]^edge[v,j]^1^(v<i)^(v<j))
        if not ok:break
    if not ok or not used:continue
    stats['with_C4']+=1
    pivot={}
    for r in eq:
        while r>1:
            k=r.bit_length()
            if k not in pivot:
                pivot[k]=r
                break
            r^=pivot[k]
        if r==1:break
    else:
        stats['orientable']+=1
        print(line)
print(n,dict(stats))
assert stats['with_C4'] and not stats['orientable']
