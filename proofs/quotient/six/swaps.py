from itertools import combinations as cb
from collections import Counter
edges=[(i,j)for j in range(6)for i in range(j)]
def ok(E):
 return max(Counter(E).values())<=2 and all(sum(i in s and j in s for i,j in E)<=7 for s in cb(range(6),4))
def swaps(E):
  for r,s in cb(range(16),2):
    a,b=E[r];c,d=E[s]
    if len({a,b,c,d})<4:continue
    D=[e for i,e in enumerate(E)if i!=r and i!=s]
    if all(ok(D+[tuple(sorted((a,x))),tuple(sorted((b,y)))]) for x,y in [(c,d),(d,c)]):yield r,s
def odd(E):
  for v in range(6):
    if sum(v in e for e in E)==6:continue
    for i,(a,b) in enumerate(E):
        if v in (a,b):continue
        D=E[:i]+E[i+1:]
        if all(ok(D+[tuple(sorted((v,x)))])and sum(x in e for e in E)==6 for x in (a,b)):yield v,i
L=open("expected_glue").read().splitlines()[5:15]
assert len(L)==10
for line in L:
 i,_,code=line.split()
 E=[e for e,a in zip(edges,code)for z in range(int(a))]
 P=set(swaps(E));T=list(odd(E))
 for a,b,c in cb(range(16),3):
    assert not {(a,b),(a,c),(b,c)}<=P
 assert not T or i=="1"
 assert not P or int(i) not in [2,3,4,9]
 print(i,len(P),len(T))
