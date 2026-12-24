"""Cross-check all canonical multisets from the independent five-cycle test."""
from itertools import permutations
from collections import defaultdict
from pathlib import Path
V=range(5)
T=sorted(tuple(w[(w.index(x)+1)%5] for x in V)
         for tail in permutations(range(1,5)) for w in [(0,)+tail])
# Generate by extending states (explicit integer edge imbalances).
D=[tuple(int(t[i]==j)-int(t[j]==i)for i in V for j in range(i)) for t in T]
B=defaultdict(list)
def add(prefix,key):
    if len(prefix)==6:
        B[key].append(prefix)
        return
    for i in range(prefix[-1] if prefix else 0,24):
        add(prefix+(i,),tuple(a+b for a,b in zip(key,D[i])))
add((),(0,)*10)
def conjugate(t,p):
    w=[0]*5
    for x in V:w[p[x]]=p[t[x]]
    return T.index(tuple(w))
S=[[conjugate(t,p)for t in T]for p in permutations(V)]
A={tuple(map(int,l.split()))for l in Path('five.txt').read_text().splitlines()}
assert len(A)==321
orbit={tuple(sorted(g[x] for x in a))for g in S for a in A}
assert all(len(a)==12 and a[0]==0 for a in A)
count=len(orbit)
for k,start in B.items():
    for a in start:
        for b in B.get(tuple(-x for x in k),()):
            if a[-1]<=b[0]:orbit.remove(a+b)
assert not orbit
print('Distinct labelled multisets:',count)

