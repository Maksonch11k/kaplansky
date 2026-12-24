from collections import Counter
import itertools as I
def prod(C,P):
 z=0
 for a in C:z^=P<<a
 return z.bit_count()
def gen(P,Q):
 D=max(P,Q).bit_length()-1
 M={}
 for c in range(1,8):
    for gaps in I.product(range(1,D+1),repeat=c-1):
        C=tuple(I.accumulate((0,)+gaps))
        u,v=prod(C,Q),prod(C,P)
        M.setdefault((c,u,v),[]).append(sum(1<<a for a in C))
 def rec(m,delta,n,z):
    if not m:
        if not delta and len(z)>=4:yield z
        return
    for i,(c,u,v) in enumerate(M):
        if i<n:continue
        if c>m:break
        if c>10-3:break
        yield from rec(m-c,delta+u-v,i,z+[(c,u,v)])
 for z in rec(10,0,0,[]):yield z,list(M[s] for s in z)
if __name__=="__main__":
 for P,Q in [(15,11),(23,7)]:
    A=list(gen(P,Q));print(P,len(A))
    d=Counter(len(z) for z,_ in A)
    print(sorted(d.items()))
    if max(d)>(7 if P==15 else 5):raise SystemExit("too many blocks")
    if any(max(u+v for _,u,v in z)<=len(z)-1 for z,_ in A):raise SystemExit("large modulus")
 from tri import trial
 n=trial(3,(),True)
 if not n:raise SystemExit("transitive failed")
 print("transitive",n)

