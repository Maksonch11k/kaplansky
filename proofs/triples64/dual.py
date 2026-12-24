from k import *
def norm(y):
    return min(tuple(sorted(mul(i,inv(j))for i in y))for j in y)
def explore(F,Q,m=8):
    A={mul(inv(x),y)for x in F for y in F}-{I}
    def dfs(X,U,V,H,N):
        if len(V)==4 and len(U)<=4:
           yield X,U,V
        if len(X)==m:return
        H=H.copy()
        while N:
            b=N.pop()
            H.add(b)
            yield from dfs(X|{b},U^lift(Q,b),V^lift(F,b),H,N|(lift(A,b)-H))
    yield from dfs({I},set(Q),set(F),{I},A.copy())
for F,Q in ((P,[I,(2,0)]),([I,(0,1),T,inv(T)],[I,(0,1)])):
    S={}
    for X,U,Y in explore(F,Q):
        S.setdefault(norm(X),(len(U),norm(Y)))
    assert len(S)==3
    print(F,len(S),Counter((len(y),m)for y,(m,v)in S.items()))
    for y,(m,v) in S.items():print(y,m,v)

