"""Reconstruct necessary equations from each supplied list of row words.
The supplied integer keys are decoded back into words, never trusted as hashes.
"""
from pathlib import Path
from itertools import combinations,product
from functools import lru_cache
import sys
if not __debug__:raise SystemExit(2)
def inv(s):return s[::-1].swapcase()
def free(w):
 s=''
 for a in w:
  if s and s[-1]==a.swapcase():s=s[:-1]
  else:s+=a
 return s
def strip(w):
 w=free(w);h=''
 while w and w[0]==w[-1].swapcase():h+=w[0];w=w[1:-1]
 return h,w
def roots(w):
 h,w=strip(w)
 for l in range(1,len(w)+1):
  if w[:l]*(len(w)//l)==w:yield h+w[:l]+inv(h)
@lru_cache(maxsize=32768)
def normal(w):
 _,w=strip(w)
 if not w:return ''
 w=next(roots(w))
 return min(s[j:]+s[:j]for s in (w,inv(w))for j in range(len(s)))
def decode(x):
 s=''
 while x>1:
  s='aAbB'[x%4]+s;x//=4
 assert x==1 and 0<len(s)<=31
 return normal(s)
def comm(u,v):return u+v+inv(u)+inv(v)
@lru_cache(maxsize=131072)
def quotient(w,d,e):
 # Alternate runs of powers. In infinite factors leave the exponent signed.
 out=[]
 for c in w:
  g=c.lower();v=1 if c==g else -1
  if out and out[-1][0]==g:v+=out.pop()[1]
  m=d if g=='a'else e
  if m:v%=m
  if v:out.append((g,v))
 return ''.join((g if k>0 else g.upper())*abs(k)for g,k in out)
def cover(A,d,e,flip=''):
 # A coset is represented by its first member. Test possible two
 # transversals, rather than performing native union operations.
 C=sorted(set(quotient(a,d,e)for a in A))
 if len(C)<=2:return True
 Z={(a,b):quotient(a+inv(b),d,e)for a in C for b in C}
 for g in set(Z.values())-{''}:
  if flip and g.lower().count(flip)%2:continue
  allowed={quotient(t*j,d,e) for j in range(7) for t in (g,inv(g))}
  reachable={p:{q for q in C if Z[p,q]in allowed}for p in C}
  for p in C:
   for q in C:
    if p in reachable[q]:reachable[q]|=reachable[p]
  if any(reachable[C[0]]|reachable[p]==set(C)for p in C):return True
 return False
def subst(w,x,y):
 tab={'a':x,'A':inv(x),'b':y,'B':inv(y)}
 return free(''.join(tab[c]for c in w))
def allowed(A,m):
 n=len(A)
 good={normal(a+inv(b))for a,b in combinations(A,2)}
 for groups in product((0,1),repeat=n-1):
  if 1 not in groups:continue
  ds=[]
  for group in (0,1):
   b=[u for u,k in zip(A,(0,*groups))if k==group]
   ds.extend(free(z+inv(b[0]))for z in b[1:])
  co={normal(comm(p,q)):(p,q)for p,q in combinations(ds,2)}
  co.pop('',None)
  if len(co)!=1:continue
  good.update(co)
  for u,v in combinations(ds,2):
   if normal(comm(u,v))not in co:continue
   for p,q in [(u,v),(v,u)]:
    for c in roots(p):
     for w in [q,inv(q)]:
      for k in range(1,13):good.add(normal(c+w*k))
 transformations=[('a','b','a','b')]
 if n==6:
  for t in 'bB':transformations.append(('a'+t,'b','a'+inv(t),'b'))
  for t in 'aA':transformations.append(('a','b'+t,'a','b'+inv(t)))
 for x,y,p,q in transformations:
  T=tuple(subst(w,x,y)for w in A)
  for d,e in product([0,2,3,4,5,6],repeat=2):
   if not(d or e):continue
   def ideal(w):return normal(subst(w,p,q))
   if d and e:
    if cover(T,d,e):
     for t in 'bB':good.add(ideal('a'*d+t*e))
   else:
    g,h=('a','b')if d else('b','a')
    z=g*(d+e)
    if cover(T,d,e):
     good.add(ideal(comm(z,h)))
     for t in (h,inv(h)):
      for k in range(7,19):good.add(ideal(z+t*k))
    if cover(T,d,e,h):good.add(ideal(h+z+inv(h)+z))
 if n<2*(16-m):
  for g,h in [('a','b'),('b','a')]:
   for i in range(2,11):
    for j in range(i+1,15):
     for t in [g,inv(g)]:good.add(normal(h+g*i+inv(h)+t*j))
 return good
total=0
for j,line in enumerate(Path(sys.argv[1]if len(sys.argv)>1 else 'audit/rules').read_text().splitlines()):
 w=line.split();n,m,i=map(int,w[:3]);A=[s[1:]for s in w[3:3+n]]
 assert n in (6,7,8) and m<=12 and len(A)==n
 ids={decode(int(v))for v in w[3+n:]}
 legal=allowed(A,m)
 assert not ids-legal,(j,n,m,i,A,ids-legal)
 total+=len(ids)
 if j%20==0:print(j+1,total,flush=True)
print('Verified',j+1,'table instances and',total,'individual prohibitions')
