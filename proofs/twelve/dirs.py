from shapes import *
from math import gcd
from itertools import product, permutations
def gen(A):
 return checked_gen(tuple(A))
@lru_cache(120000)
def checked_gen(A):
 # Bézout height
 h=w=0
 for i,j in A:
    a,b=h,i
    c,d=w,j
    while b:
       q=a//b
       # (a,c) (b,d)^−q
       e=((-q%2)*d if b%2 else -q*d)
       expected=(a,c)
       for _ in range(abs(q)):
          expected=mul(expected,inv((b,d)) if q>0 else (b,d))
       c,d=d,c+(-e if a%2 else e)
       a,b=b,a%b
       assert (b,d)==expected
    h,w=a,c
 if h<0:h,w=inv((h,w))
 l=0
 for i,j in A:
    v=i//h if h else 0
    l=gcd(l,j-(w*(v%2)if h%2 else v*w))
 if l:w%=l
 assert h==gcd(*(i for i,j in A))
 assert all(mem((h,w,l),x) for x in A)
 # Independent horizontal kernel from the determinants of the even subgroup.
 if h:
    B=list(A)
    if h%2:
       g=next(x for x in A if x[0]%2)
       B=[mul(x,inv(g)) if x[0]%2 else x for x in A]+[mul(g,g)]
       B+=[(i,-j)for i,j in B]
    assert gcd(*(a*d-b*c for a,b in B for c,d in B))==h*(1+h%2)*l
 else:
    assert l==gcd(*(j for i,j in A))
 return h,w,l
def mem(H,x):
 h,w,l=H;i,j=x
 if h==0:return i==0 and (j%l==0 if l else j==0)
 if i%h:return False
 k=i//h
 z=j-(w*(k%2)if h%2 else k*w)
 return z%l==0 if l else z==0
def diff(x,y):return mul(x,inv(y))
def subgroups(D):
 from collections import deque
 R={gen([]):[]}
 q=deque(R)
 while q:
    h=q.popleft()
    for x in D:
       if mem(h,x):continue
       k=gen(R[h]+[x])
       if k not in R:
           R[k]=R[h]+[x]
           q.append(k)
 return R
def atoms(r):
 return {a for q in cases()if len(q)==r for b in q for a in b}
@lru_cache(None)
def possible(r):
 D=set()
 for f,a in atoms(r):
  for u,v in data()[f][a].values():
   for z in [u,v]:
    for x in z:
     for y in z:
        D.add(diff(x,y))
 S=subgroups(D)
 del S[1,0,1]
 return S
def sizes(S,H):
 a={}
 for x in S:
    for y in a:
        if mem(H,diff(x,y)):
           a[y]+=1
           break
    else:a[x]=1
 return tuple(sorted(a.values()))
if __name__=="__main__":
 for r in (3,4):
    print(r,len(possible(r)))
    atoms_r=atoms(r)
    for f,a in sorted(atoms_r,key=lambda x:x[1]):
       c=Counter(gen([diff(x,next(iter(v)))for x in v])for u,v in data()[f][a].values())
       if len(c)>1 or (1,0,1)not in c:print(f.__name__,a,c)

