from test import *
def distinct(t):
 return set(permutations(t))
@lru_cache(None)
def side(z,r):
 return distinct(z+(0,)*(r-1-len(z)))
@lru_cache(None)
def joint(f,a,F,H,r):
 z=set()
 for u,v in data()[f][a].values():
    i=sizes(u,F);j=sizes(v,H)
    if i in options(r,(f,a),F,0) and j in options(r,(f,a),H,1):
       z.add((i,j))
 return z
@lru_cache(32768)
def pack(b,F,H,r):
 z={((),())}
 for f,a in b:
    v=joint(f,a,F,H,r)
    if not v:return []
    if not next(iter(z))[0]:z=v;continue
    def merge(s,t):
        return {tuple(sorted(i+j for i,j in zip(x,y)if i+j))for x in side(s,r)for y in side(t,r)}
    z={(u,w)for p,q in z for a,c in v for u in merge(p,a)for w in merge(q,c)}
 return {tuple(zip(i,j))for u,v in z for i in side(u,r)for j in side(v,r)if sum(x+y>0 for x,y in zip(i,j))>=2}
def matches(q,F,H,r):
    L=[pack(tuple(b),F,H,r)for b in q]
    if not all(L):return
    def rec(m):
       i=len(m)
       if i==r:yield m;return
       for z in L[i]:
          if all(a[i-1]==z[j][::-1]for j,a in enumerate(m)):
             yield from rec(m+[z])
    yield from rec([])
def sieve(r):
 C=[q for q in cases()if len(q)==r]
 Z=Counter();Y=Counter();U=Counter()
 for F,I in generate(r,0):
  for H,J in generate(r,1):
   for j in set(I)&set(J):
    for m in matches(C[j],F,H,r):
       if any(x*y for a in m for x,y in a):
          Z[F,H]+=1;U[j]+=1
       else:Y[j]+=1
 print(len(Z),sum(Z.values()),len(U),sum(Y.values()), flush=True)
 print(Z.most_common(20))
if __name__=="__main__":
 for r in (3,4,5):
    a,b=generate(r,0),generate(r,1)
    print(r,len(a),len(b),sum(len(set(i)&set(j))for f,i in a for h,j in b),flush=True)
    sieve(r)

