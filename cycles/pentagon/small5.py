from itertools import combinations
from collections import Counter
import sys
n=int(sys.argv[1])
G=[set()for i in range(n)]
C=Counter()
Q=set()
res=[]
def one(u,v):
 if G[u]&G[v]:return
 sq=[]
 for a in G[u]:
    for b in G[v]&G[a]:
        if sq:return
        sq=[frozenset([u,a]),frozenset([a,b]),frozenset([b,v]),frozenset([u,v])]
 if Q.intersection(sq):return
 G[u].add(v);G[v].add(u);Q.update(sq)
 return sq
def dfs(u,k):
 C[u]+=1
 if u==n:
    print(" ".join("".join(str(int(j in G[i]))for j in range(i+1,n))for i in range(n)),flush=True)
    return
 for d in range(3,5):
    if u==0 and d!=4:continue
    if 1<u<5 and d<len(G[u-1]):continue
    q=d-len(G[u])
    if q<0:continue
    for add in range(max(0,q-(k-u-1)),min(n-k,q)+1):
        for N in combinations([v for v in range(u+1,k)if len(G[v])<4 and not G[u]&G[v]],q-add):
            done=[]
            for v in N+tuple(range(k,k+add)):
                sq=one(u,v)
                if sq is None:break
                done.append((v,sq))
            else:
                h=k+add
                if h>u+1 or h==n:
                    dfs(u+1,h)
            for v,sq in done:
                G[u].remove(v);G[v].remove(u);Q.difference_update(sq)
dfs(0,1)
print(C,file=sys.stderr)
