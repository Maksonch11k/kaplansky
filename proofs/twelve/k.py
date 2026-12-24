from collections import Counter
import sys
def mul(a,b):
 i,j=a;k,l=b
 return i+k,j+(-l if i%2 else l)
def inv(a):
 i,j=a
 return -i,j if i%2 else -j
I=(0,0);T=(1,0);V=(1,1)
P=[I,T,(2,0),V];Q=[I,T]
D=set(mul(inv(x),y)for x in P for y in P)-{I}
def lift(p,c):
 return {mul(x,c)for x in p}
def adj(c):
 return lift(D,c)
def rec(S,N,H,q,p,maxn):
 if '--pair' in sys.argv and len(p)>22+2*maxn-4*len(S):return
 yield S,q,p
 if len(S)>=maxn:return
 H=H.copy()
 while N:
    u=N.pop()
    H.add(u)
    yield from rec(S|{u},N|(adj(u)-H),H,q^lift(Q,u),p^lift(P,u),maxn)
def clusters(m):
 yield from rec({I},D.copy(),{I},set(Q),set(P),m)
seed={I,inv(T)} if '--pair' in sys.argv else {I,V,inv(T)}
def special(m):
 z=seed
 q=set();p=set();N=set()
 for u in z:
    q^=lift(Q,u);p^=lift(P,u);N|=adj(u)
 yield from rec(z,N-z,z,q,p,m)
if __name__=="__main__":
 for f in (special,clusters):
    c=Counter();u=Counter()
    for S,q,p in f(8 if f==special else 6):
        k=len(S)
        c[k]+=1
        u[k,len(p)-len(q)]+=1
    print(c)
    for k in c:print(k,[(i,u[k,i])for i in range(-16,3,2)if u[k,i]],flush=True)

