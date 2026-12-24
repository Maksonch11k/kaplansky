from collections import Counter
T,R=1,16
def shape(U):
    C=sorted(U^{u+T for u in U})
    W=sorted(U^{u+R for u in U})
    return U,C,W
forms=[]
for k in range(1,1<<12):
    U={j%4+(j//4)*16 for j in range(12) if k>>j&1}
    if min(U)>=16 or min(u%16 for u in U)>0: continue
    Q=[min(U)]
    for u in Q:
        for a in (1,16,-1,-16):
            if u+a in U and u+a not in Q:Q.append(u+a)
    if len(Q)!=len(U):continue
    U,C,W=shape(U)
    if len(C)<=6 and len(W)<=8:forms.append((U,C,W))
def systems(x=[],p=0,q=0,start=0):
    if len(x)>=2 and abs(p-q)<=2:
        yield x
    for i in range(start,len(forms)):
        U,C,W=forms[i]
        if len(C)+p<=6 and len(W)+q<=8:
            yield from systems(x+[i],p+len(C),q+len(W),i)
def matches(X):
    C=[(h,u) for h,i in enumerate(X) for u in forms[i][1]]
    W=[(h,u) for h,i in enumerate(X) for u in forms[i][2]]
    def rec(k,V,m):
        n=(len(C)+len(W)-2)//2
        if n==len(m):
            yield m;return
        if k>=len(C):return
        if len(C)-k>n-len(m):yield from rec(k+1,V,m)
        for w in V:
            if w[0]!=C[k][0]:yield from rec(k+1,V-{w},m+[(C[k],w)])
    yield from rec(0,set(W),[])
if __name__=="__main__":
    for X in systems():
        U=[(h,u) for h,i in enumerate(X) for u in sorted(forms[i][0])]
        L=U+sorted({(h,u+d) for h,u in U for d in (T,R)}-set(U))
        A=[(i,a,L.index((h,u+d))) for i,(h,u) in enumerate(L)
           for a,d in ((0,T),(4,R)) if (h,u+d) in L]
        for m in matches(X):
            B=A+[(L.index(c),2,L.index(w)) for c,w in m]
            print(len(U),len(L),len(B),*(v for e in B for v in e))
