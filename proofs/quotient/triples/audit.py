"""Independently enumerate K23, using all grounded equations plus direct
congruence closure on symbols and differences. No calls to the solver."""
from itertools import permutations, product
if not __debug__:raise SystemExit("Assertions required")
def allowed(case, row, col):
    R={x:i for i,x in enumerate([row]+[a for a in range(5) if a!=row])}
    C={col:0,**{x:i+5 for i,x in enumerate(y for y in range(3) if y!=col)}}
    V=range(-6,7)
    K={(x,y):13*x+y for x in V for y in V}
    def eq(a,b):
        if K[a]==K[b]:return
        small,big=sorted((K[a],K[b]))
        for w in K:
            if K[w]==big:K[w]=small
    for x in V:
        eq((x,x),(0,0));eq((0,x),(-x,0))
    for z,(i,j,k,l) in enumerate(case,2):
        eq((R[0],R[z]),(C[i],C[j]))
        eq((R[1],R[z]),(C[k],C[l]))
    while True:
        old=K.copy()
        sets={}
        for w,g in K.items():sets.setdefault(g,[]).append(w)
        for group in sets.values():
            for a,b in group:
                if (b,a) in group:eq((a,b),(0,0))
                for u,v in group:
                    eq((b,a),(v,u))
                    eq((-a,-u),(-b,-v))
        if old==K:break
    for W in [list(R.values()),list(C.values())]:
        if any(K[a,b]==K[0,0] for a,b in permutations(W,2)):return False
    return True
def canon(case):
    return min(tuple(sorted(tuple(p[e[(i+2*f)%4]]for i in range(4))for e in case))for f in [0,1]for p in permutations(range(3)))
counts=[0,0]
seen=set()
for k in permutations(range(3)):
    rows=[[(i,j,k[i],l)for j,l in permutations(range(3),2) if i!=j and k[i]!=l]for i in range(3)]
    for case in product(*rows):
        counts[0]+=1
        if all(allowed(case,a,b) for a,b in product(range(5),range(3))):
            counts[1]+=1;seen.add(canon(case))
print(counts,sorted(seen))
assert counts==[116,22]
assert sorted(" ".join("".join(map(str,g)) for g in c)for c in seen)==["0110 1021 2001","0110 1021 2102","0112 1220 2001"]
def decode(s):
    v=[tuple(map(int,s[i:i+4]))for i in range(0,len(s),4)]
    assert len(v)==7
    return sorted(v)
one=decode("0101021203211420150224013501")
two=decode("0102021203211401151024023502")
R=[0,1,3,2,5,4];C=[0,2,1]
assert sorted((R[i],R[j],C[p],C[q])for i,j,p,q in one)==two
print("residual symmetry verified")

