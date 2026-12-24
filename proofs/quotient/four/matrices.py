from itertools import permutations,combinations,product
def gen(n,k,m,limit,sub):
 E=[(i,j)for j in range(k)for i in range(j)]
 T={e:i for i,e in enumerate(E)}
 def perm(p):return tuple(T[tuple(sorted((p[i],p[j])))]for i,j in E)
 perms=list(map(perm,permutations(range(k))))
 S=set()
 for v in product(range(limit+1),repeat=len(E)-(limit==4)):
    t=(4,)+v if limit==4 else v
    if sum(t)!=m or any(sum(v for i,v in enumerate(t) if h in E[i])>n for h in range(k)):continue
    if any(sum(t[T[e]]for e in combinations(c,2))>z for i,z in sub.items() for c in combinations(range(k),i)):continue
    S.add(max(tuple(t[i] for i in p)for p in perms))
 for s in sorted(S):
    print(n,k,m,*[v for e,w in zip(E,s)for _ in range(w) for v in e])
if __name__=="__main__":
 import sys
 h=4 if 'more' in sys.argv else 3
 if 'five' in sys.argv:gen(6,5,13,h,{3:6,4:9})
 else:gen(6,4,10,h,{3:6})
