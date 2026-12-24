import sys
rows=[]
for line in sys.stdin:
    parts=line.split()
    p,e,c,u,v=map(int,parts[:5])
    C,U,V=[tuple(map(int,z.rstrip(',').split(','))) for z in parts[5:]]
    assert (c,u,v)==tuple(map(len,(C,U,V)))
    assert c+v>=6
    rows.append((p,e,c,u,v,U,V))

def allowed(U,V,h):
    a,b=[len({i%h for i in X}) for X in (U,V)]
    return a+b<=3 or h>=5 and max(a,b)<=3

for p,e,c,u,v,U,V in rows:
    if not (c+v==6 and u>2 or c+v==8 and u>=8 or c+v==10 and u>=12):
        continue
    assert p!=8
    for h in range(2,2+max(U[-1]-U[0],V[-1]-V[0])):
        if not allowed(U,V,h):
            continue
        print(p,e,c,u,v,h)
        if (p,e,h)==(2,-1,5):
            assert c+v==6 and c==3
            for a,b,n,r,s,W,X in rows:
                if (a,b)==(p,e) and allowed(W,X,h) and n+s<=8:
                    assert n>=3
        else:
            assert h==2 and c+v==8 and u==8
            for a,b,n,r,s,W,X in rows:
                if (a,b)==(p,e) and allowed(W,X,h) and n+s==8:
                    assert r!=6
print(len(rows))
