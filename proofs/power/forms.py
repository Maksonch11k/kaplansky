from itertools import permutations,product
from collections import Counter
import sys
# (a,b) denotes x^a T^b, t=T x=x T^-1. x T x^-1=T^-1
def mul(u,v):
 i,j=u;k,l=v
 return i+k,(-j if k%2 else j)+l
def inv(u):
 i,j=u
 return -i,j if i%2 else -j
I=(0,0);x=(1,0);t=(1,-1)
P=[I,t,x,mul(x,t)]
def norm(c):return min(tuple(sorted(mul(i,inv(j))for i in c))for j in c)
def V(c):return tuple(sorted(w for w,n in Counter(mul(i,j)for i,j in product(P,c)).items()if n%2))
L=[None,{(I,)}]
D={mul(inv(a),b)for a,b in permutations(P,2)}
for n in [2,3]:
 L.append({norm(c+(v,))for c in L[-1]for d,b in product(D,c)if (v:=mul(d,b))not in c})
for i in (1,2,3):
 L[i]=sorted(c for c in L[i]if len(V(c))==4)
print('counts',list(map(len,L[1:])),file=sys.stderr)
F=(I,t,x,mul(t,x))
assert V(F)==((0,0),(4,0))
for i in (1,2):
 for c,b in product(L[i],L[4-i]):
  if i==2 and b<c:continue
  for e in [F,F,c,b]:
   for w in [e,V(e)]:print(len(w),*(a for v in w for a in v))
