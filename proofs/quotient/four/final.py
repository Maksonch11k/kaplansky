import itertools as I
from factor import reduce,score
def canon(s):
 T=list(map(int,s.strip()));L=[T[i:i+4]for i in range(0,len(T),4)]
 D=[sum(v in w[:2]for w in L)for v in range(5)]
 H=[sum(v in w[2:]for w in L)for v in range(6)]
 X=[p for p in I.permutations(range(6)) if tuple(H[j] for j in p)==tuple(sorted(H))]
 Y=[p for p in I.permutations(range(5)) if tuple(D[j] for j in p)==tuple(sorted(D))]
 a=[]
 for p in Y:
  z=[p.index(i)for i in range(5)]
  for q in X:
   b=[q.index(i)for i in range(6)]
   a.append(tuple(sorted(min((z[i],z[j],b[u],b[v]),(z[j],z[i],b[v],b[u]))for i,j,u,v in L)))
 return min(a)
def edges(s):return list(zip(*[iter(map(int,s.strip()))]*4))
t={}
lines=open("out5").readlines()
for i,s in enumerate(lines):
 if score(edges(s),5)<2:t.setdefault(canon(s),[]).append(i)
assert list(t.values())==[[86,87,88,89]]
A,B,R=reduce(edges(lines[86]),0,0,5)
assert A==[(),(2,),(2,2),(2,2,2),(5,),(-5,2,2,2)]
assert (-5,2,2,2,-5,2,2,2,-5) in R
assert (-2,5,-2,-2,-2,-2,5,-2,-2,-2,-2,5) in R
print("Verified",list(t.values()))
