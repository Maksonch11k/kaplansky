from k import *
def norm(y):
    return min(tuple(sorted(mul(i,inv(j))for i in y))for j in y)
def enum(F):
 A={mul(inv(x),y)for x in F for y in F}-{I}
 def dfs(X,V,H,N):
    if len(V)==4:yield norm(X),norm(V)
    if len(X)==6:return
    H=H.copy()
    while N:
        b=N.pop()
        H.add(b)
        yield from dfs(X|{b},V^lift(F,b),H,N|(lift(A,b)-H))
 yield from dfs({I},set(F),{I},A.copy())
for F in [P+[(3,0)],P+[(2,-1)]]:
    d=dict(enum(F))
    print(F,Counter(len(k)for k in d))
    for k,v in d.items():print(k,v)

