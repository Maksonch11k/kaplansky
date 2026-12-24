"""Direct check with the two degree-six vertices fixed at 0 and 1."""
from itertools import permutations, product, combinations
from collections import Counter
T=range(6)
maps=[a+b for a in permutations(range(2)) for b in permutations(range(2,6))]
L=[0]*36
profiles={}
def key(p):
    return tuple(L[6*p[i]+p[j]] for i,j in combinations(T,2))
def enumerate_rows(i,degs):
    if i==5:
        if degs[5]:return
        if any(sum(L[6*u+v] for u,v in combinations(s,2))>7 for s in combinations(T,4)):return
        k=min(map(key,maps))
        if k not in profiles:profiles[k]=set(tuple(v-2 for v in m[2:])for m in maps if key(m)==key(tuple(T)))
        return
    for row in product(*(range(1+min(3,degs[j]))for j in range(i+1,6))):
        if sum(row)!=degs[i]:continue
        d=degs.copy()
        for j,h in enumerate(row,i+1):
            L[6*i+j]=L[6*j+i]=h
            d[j]-=h
        if any(d[t]>3*(4-i)for t in range(i+1,6)):continue
        enumerate_rows(i+1,d)
enumerate_rows(0,[6,6,5,5,5,5])
assert len(profiles)==10
perms=list(permutations(range(4)))
s=0
for i,A in enumerate(profiles.values()):
    for j,B in enumerate(profiles.values()):
        if i<j:continue
        fix=0
        for a,b,g in product(A,B,perms):
            fix+=all(g[a[t]]==b[g[t]]for t in range(4))
            if i==j:fix+=all(g[b[g[t]]]==a[t]for t in range(4))
        den=len(A)*len(B)*(1+(i==j))
        assert fix%den==0
        s+=fix//den
print(len(profiles),s)
assert s==179
