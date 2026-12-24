from match import *
def generators(s):
 i,j,k=s
 return [(i,j),(0,k)]
def conj(g,x):
 return mul(mul(g,x),inv(g))
def arrange(s,H,K):
 z={}
 for x in s:
    for y in z:
        if mem(H,diff(x,y)):
           z[y].append(x);break
    else:z[x]=[x]
 for a in permutations(list(z.values())+[[]]*(len(K)-len(z))):
    if list(map(len,a))==list(K):yield a
def choices(b,F,H,k):
 (f,a),=b
 for u,v in data()[f][a].values():
    for x in arrange(u,F,[i for i,j in k]):
      for y in arrange(v,H,[j for i,j in k]):
        yield list(zip(x,y))
@lru_cache(None)
def consistent(p,F,H,u,v):
 pi=inv(p)
 N=gen(generators(H)+[conj(pi,x)for x in generators(F)])
 if N==(1,0,1):return False
 if len(sizes(u,F))!=len(sizes([mul(pi,x)for x in u],N)):return False
 if len(sizes(v,H))!=len(sizes(v,N)):return False
 return True
def admissible(A,F,H,m):
 A=[a[:i]+[([],[])]+a[i:]for i,a in enumerate(A)]
 cross=[[[diff(x,y) for x in u for y in v]for u,v in a]for a in A]
 p=next(v[0]for a in cross for v in a if v)
 for a in A:
    u=tuple(sorted(x for s,t in a for x in s))
    v=tuple(sorted(x for s,t in a for x in t))
    if not consistent(p,F,H,u,v):return
 pi=inv(p)
 g=generators(H)+[conj(pi,x)for x in generators(F)]
 g+=[mul(pi,v[0])for a in cross for v in a if v]
 N=gen(g)
 if N==(1,0,1):return
 if normal(N)and (N[2]in(1,2)and (N[0]%2 or N[2]==1)):
    degree=[sum(bool(x or y)for x,y in a)for a in A]
    if any(degree[i]==degree[j]==2 and any(A[i][j])for i in range(4)for j in range(i)):return
 for a in A:
    seen=[]
    for u,v in a:
       if not(u or v):continue
       k=v[0]if v else mul(pi,u[0])
       if any(mem(N,diff(k,e))for e in seen):return
       seen.append(k)
 pairs=[]
 for i in range(4):
    for j in range(i):
       if not cross[i][j]: continue
       pairs.append((Counter(cross[i][j]),Counter(cross[j][i])))
 labels=set(x for a,b in pairs for x in a|b)
 D=Counter(tuple((a[x],b[x])for a,b in pairs)for x in labels)
 for key,n in D.items():
    rev=tuple((j,i)for i,j in key)
    if D[rev]!=n or rev==key and n%2:return
 return p,N
def run():
 r=4
 C=[q for q in cases()if len(q)==r]
 Z=Counter();Y=Counter();U=Counter()
 t=generate(r,1)
 for F,I in generate(r,0):
  for H,J in t:
   for j in set(I)&set(J):
    for m in matches(C[j],F,H,r):
       if not any(x*y for a in m for x,y in a):
          Y[j]+=1;continue
       for A in product(*(choices(b,F,H,k)for b,k in zip(C[j],m))):
          v=admissible(A,F,H,m)
          if v:
             Z[v[1]]+=1;U[j]+=1
             if sum(U.values())<=3: print('EX',j,v,A)
 print(len(Z),sum(Z.values()),len(U),U,Y,Z.most_common(15))
if __name__=="__main__":run()

