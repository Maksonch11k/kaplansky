from collections import Counter
W=32
steps=(0,1,2,3,W)
adj={i-j for i in steps for j in steps}
def rows(p=2,U=set(),d=0):
    if U:yield U
    if not p:return
    for a in range(13):
        for b in range(a+1,min(13,a+7)+1):
            S={d+u for u in range(a,b)}
            if U and not any(u-x in adj for x in U for u in S):continue
            yield from rows(p-1,U|S,d+W)
            if p==2 and not U:
                for k in range(b+1,min(13,b+3)):
                    for l in range(k+1,min(13,k+7)+1):
                        yield S|set(range(k,l))
def shape(U):
    D=sorted(U^{u+3 for u in U})
    V=sorted(U^{u+W for u in U})
    C=sorted(U^{u+1 for u in U})
    return U,D,V,len(C)
A=[]
for U in rows():
    if min(u%W for u in U)>0:continue
    u,d,v,c=shape(U)
    if len(v)>14:continue
    A.append((u,d,v,c))
A.sort(key=lambda t:t[-1])
def systems(x=[],p=0,q=0,cost=0,start=0):
    if len(x)>=2 and abs(p-q)<=2:
        n=(p+q-2)//2
        if all(len(A[i][1])+len(A[i][2])+n<=p+q for i in x):yield x
    for i in range(start,len(A)):
        U,D,V,c=A[i]
        if cost+c>6:break
        if len(V)+q<=20:
            yield from systems(x+[i],p+len(D),q+len(V),cost+c,i)
if __name__=="__main__":
    for X in systems():
        L=[(h,u) for h,i in enumerate(X) for u in sorted({v+j for v in A[i][0] for j in steps})]
        print(len(L),*(v for h,u in L for v in (h,u,int(u in A[X[h]][1]),int(u in A[X[h]][2]))))
