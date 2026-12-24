from beta5 import *
m,D=10,4
slots=list(shapes(m,D));V={z:b for a,b,z in slots}
if len(slots)!=888 or max(z.bit_length()for a,b,z in slots)!=18:
    raise SystemExit("unexpected local patterns")
def weight(c):return c.bit_count(),V[c]
f={k:open("five"+str(k),"w")for k in range(2,7)}
for X in configs(m,D,slots):
    if not (2<=len(X)<=6 and sum(c.bit_count()for c in X)==10 and sum(V[c]for c in X)<=20):
        raise SystemExit("unexpected family")
    L=sorted(X,key=weight,reverse=True)
    print(0,len(L),*L,file=f[len(L)])
for v in f.values():v.close()
