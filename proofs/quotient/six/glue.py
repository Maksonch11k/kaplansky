from count import task
from itertools import permutations,combinations
from collections import Counter
def e(M,S):return sum(M[i][j] for i,j in combinations(S,2))
def boundary(M):
    T=sorted(i for i,row in enumerate(M) if sum(row)==5)
    assert len(T)==4 and max(map(max,M))<=2
    P=[p for p in permutations(range(6)) if all(M[i][j]==M[p[i]][p[j]]for i,j in combinations(range(6),2))]
    return {tuple(T.index(p[i])for i in T)for p in P}
def comp(a,b):return tuple(a[x] for x in b)
def norm(A,B,g,same):
    O={comp(b,comp(g,a))for a in A for b in B}
    if same:O|={tuple(q.index(i)for i in range(4))for q in O}
    return min(O)
L=task(6,16)
assert len(L)==1186
T=[M for M in L if all(e(M,S)<=7 for S in combinations(range(6),4))]
assert len(T)==10
K=[boundary(M)for M in T]
for i,M in enumerate(T):
 print(i,len(K[i]),"".join(str(M[a][b])for b in range(6)for a in range(b)))
seen=set()
for j,B in enumerate(K):
 for i,A in enumerate(K[:j+1]):
    for g in permutations(range(4)):seen.add((i,j,norm(A,B,g,i==j)))
print("joined",len(seen))
for i,j,g in sorted(seen):print(i,j,"".join(map(str,g)))
