from itertools import permutations, combinations_with_replacement
from collections import defaultdict, Counter
A=[]
for p in permutations(range(5)):
 if any(p[i]==i or p[p[i]]==i for i in range(5)):continue
 A.append(p)
D=[]
for p in A:
 D.append(sum((int(p[i]==j)-int(p[j]==i))*32**(i*(i-1)//2+j)for i in range(1,5)for j in range(i)))
C=defaultdict(list)
for h in combinations_with_replacement(range(len(A)),6):
 C[sum(D[i] for i in h)].append(h)
S=[]
for p in permutations(range(5)):
 S.append([A.index(tuple(p[t[p.index(j)]] for j in range(5)))for t in A])
seen=set()
for v,H in list(C.items()):
 for x in H:
    if x[0]:continue
    for y in C.get(-v,[]):
        if x[-1]>y[0]:continue
        z=x+y
        if z in seen:continue
        if any(tuple(sorted(p[j]for j in z))<z for p in S):continue
        seen.add(z)
with open("five.txt","w") as f:
 for v in sorted(seen):print(*v,file=f)
print(len(A),len(C),len(seen))
