"""Generate all isomorphism classes without using Turbo."""
import itertools,json
from collections import Counter
def catalog(n,m):
 a=range(n)
 perms=list(itertools.permutations(a))
 def relabel(p,f):
    r=[0]*n
    for i,j in enumerate(p):r[j]=p[f[i]]
    return tuple(r)
 def compact(y):
    d={}
    return tuple(d.setdefault(x,len(d)+1)for x in y)
 seen=set()
 for f in itertools.product(*([b for b in a if b!=j]for j in a)):
    if f in seen:continue
    orbit={relabel(p,f)for p in perms}
    seen.update(orbit)
    centralizer=[p for p in perms if relabel(p,f)==f]
    yield f,orbit,centralizer
 assert len(seen)==(n-1)**n
def colorings(f,m):
 n=len(f)
 def search(Q):
    i=len(Q)
    if i==n:
       yield Q;return
    for x in range(1,min(max(Q,default=0)+1,m-1)+1):
       if any(f[j]==f[i] and q==x for j,q in enumerate(Q)):continue
       k=f[i]
       while k<i and Q[k]==x:k=f[k]
       if k!=i:yield from search(Q+(x,))
 yield from search(())
def compact(y):
 d={}
 return tuple(d.setdefault(x,len(d)+1)for x in y)
def validate(d):
 D={};cnt=Counter()
 for l in d:
    assert all(i==0 and p==r for r,(i,j,p,q)in enumerate(l))
    f=tuple(e[3]for e in l)
    D.setdefault(f,[]).append(tuple(e[1]for e in l))
 for f,orbit,centralizer in catalog(6,10):
    if sum(f[f[i]]!=i for i in range(6))*10<18:continue
    t,=set(D)&orbit
    p=next(p for p in itertools.permutations(range(6)) if all(p[f[i]]==t[p[i]]for i in range(6)))
    def canon(y):return min(compact(y[j]for j in z)for z in centralizer)
    true={canon(y)for y in colorings(f,10)}
    tab=D.pop(t)
    have={canon(tuple(y[i]for i in p))for y in tab}
    assert true==have and len(tab)==len(have)
    cnt.update(max(y)for y in true)
 assert not D
 print(sum(cnt.values()),cnt)
if __name__=="__main__":validate(json.load(open('stars.json')))

