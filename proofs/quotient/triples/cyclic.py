import itertools as I
def prod(C,P):
 z=0
 for a in C:z^=P<<a
 return z.bit_count()
forms=[]
for k in (3,5):
 for L in I.combinations(range(1,2*k-1),k-1):
  p=1+sum(1<<j for j in L);r=p^(p<<1)^(p<<2)
  if r.bit_count()==3 and p<=int(bin(p)[2:][::-1],2):
   forms.append((27 if k==3 else 3,p,(0,1,2)))
for a,b in I.combinations(range(1,7),2):
 if prod((0,a,b),11)==3:forms.append((23,1+(1<<a)+(1<<b),(0,1,3)))
def gen(P,Q,T):
 D=max(P,Q).bit_length()-1
 M={}
 for c in range(1,8):
    for gaps in I.product(range(1,D+1),repeat=c-1):
        C=tuple(I.accumulate((0,)+gaps))
        u,v=prod(C,Q),prod(C,P)
        M.setdefault((c,u,v),set()).add(any(set(t+a for a in T)<=set(C)for t in C))
 def rec(m,delta,n,z):
    if not m:
        if not delta and len(z)>=4 and sum(v for c,u,v in z)>=12 and any(True in M[s]for s in z):yield z
        return
    for i,(c,u,v) in enumerate(M):
        if i<n:continue
        if c>m:break
        yield from rec(m-c,delta+u-v,i,z+[(c,u,v)])
 yield from rec(10,0,0,[])
for p,q,t in forms:
 A=list(gen(p,q,t))
 print(p,q,t,len(A),sorted(set(len(z)for z in A)),sum(max(u+v for _,u,v in z)<=len(z)-1 for z in A),sorted(set(c for z in A for c,u,v in z)))
