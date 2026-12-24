from k import *
from itertools import combinations
def star_F(F):
    C={(i,j)for i,j in F if i%2==0}
    E={(i,j)for i,j in F if i%2}
    return {(i,-j)for i,j in C}|E
def poly(F,Z):
    M=set()
    for b in Z:M^=lift(F,b)
    return M
def norm(F):
    return poly(F,star_F(F))
def filter(F):
    D=norm(F)
    assert D and all(i%2==0 for i,j in D)
    edge=set()
    from math import gcd
    for (i,j),(u,v)in combinations(D,2):
       x,y=i-u,j-v; h=gcd(x,y)
       T=[(a-i)*y-(b-j)*x for a,b in D]
       if min(T)*max(T)<0:continue
       if x<0 or x==0 and y<0:h=-h
       edge.add((x//h,y//h))
    # A finite binomial multiple requires D to divide a shifted adjugate times a binomial.
    # Any normal vector for D witnessing a larger exposed edge than for the adjugate
    # must be perpendicular to the same single binomial.
    possible=set()
    for x,y in edge:
       for s in (-1,1):
          def face_width(B):
             a=max(s*(i*y-j*x)for i,j in B)
             L=[i*x+j*y for i,j in B if s*(i*y-j*x)==a]
             return max(L)-min(L)
          # Multiplication on the left by D has the ordinary commutative exponents here.
          if face_width(D)>min(face_width({(i,-j)for i,j in F if i%2==k})for k in (0,1)):
              possible.add((x,y))
    return len(possible)>1
def adj(A):
    R={T,V,inv(T),inv(V)}
    return {mul(a,b)for a in A for b in R}-A
R={}
for p in adj(set(P)):
   for q in adj(set(P)|{p}):
       F=set(P)|{p,q}
       R[tuple(sorted([p,q]))]=filter(F)
print(len(R),sum(R.values()))
assert len(R)==44 and sum(R.values())==36
for k,v in sorted(R.items()):
 if not v:
    (i,j),(h,l)=k
    assert ((i,h)==(-1,0) and j in (0,1) and abs(l)==1 or
            (i,h)==(2,3) and abs(j)==1 and l in (0,1))
    F=set(P)|set(k)
    assert norm(F)==({(-2,0),(4,0)} if i==-1 else {(0,0),(6,0)})
    shifts={mul(inv(x),y)for x in F for y in F}
    pairs=[p for p in shifts if len(F^lift(F,p))==4]
    assert all(mul(p,p)in((2,0),(-2,0))for p in pairs)
    print(k,pairs)

