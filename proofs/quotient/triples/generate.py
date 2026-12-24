open("jobs","w").close()
import itertools as I
import sys
modes=[(7,8)] if 'tight' in sys.argv else [(6,7),(7,9)]
def shapes(n,q):
 s=set()
 for edges in I.combinations(I.combinations(range(n),2),q):
    d=[set()for _ in range(n)]
    for i,j in edges:d[i].add(j);d[j].add(i)
    if list(map(len,d))!=sorted(map(len,d),reverse=True)or len(d[0])>3:continue
    if any(len(d[i]&d[j])> (0 if i in d[j]else 2) for i in range(n)for j in range(i)):continue
    s.add(min(tuple(sorted((min(a[i],a[j]),max(a[i],a[j]))for i,j in edges)) for a in I.permutations(range(n))if all(len(d[i])==len(d[a[i]])for i in range(n))))
 return sorted(s)
for n,q in modes:
 print(n,q,shapes(n,q))
for n,q in modes:
 for edges in shapes(n,q):
  L=[[]for _ in range(n)]
  for i,j in edges:L[i].append(j);L[j].append(i)
  cases=[]
  def dfs(i,S):
   if i==n:
    cases.append([(u,v,S[u][v],S[v][u]) for u,v in edges]);return
   for p in I.permutations(range(3),len(L[i])):
    W=dict(zip(L[i],p))
    if all(W[j]!=S[j][i]for j in L[i]if j<i):dfs(i+1,S+[W])
    if not i:return
  dfs(0,[])
  print(n,q,len(cases))
  with open("jobs","a")as f:
   for c in cases:print(n,q,*[i for w in c for i in w],file=f)
