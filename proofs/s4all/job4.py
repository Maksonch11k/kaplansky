from beta5 import *
m,D=12,3
slots=list(shapes(m,D));V={z:b for a,b,z in slots}
def weight(c):return c.bit_count(),V[c]
f={k:open("arc"+str(k),"w")for k in range(3,9)}
for X in configs(m,D,slots):
    L=sorted(X,key=weight,reverse=True)
    if len(L)<3:continue
    for i,x in enumerate(L):
        if i and L[i-1]==x:continue
        if not (x&(x>>1)):continue
        U=L[:i]+L[i+1:]
        for j,y in enumerate(U):
            if j and U[j-1]==y:continue
            if not (y&(y>>1)):continue
            Z=U[:j]+U[j+1:]
            for l,z in enumerate(Z):
                if l and Z[l-1]==z:continue
                print(len(L),x,y,z,*Z[:l],*Z[l+1:],file=f[len(L)])
for v in f.values():v.close()
