from k import *
W={mul(p,q)for p in P for q in (T,V,inv(T),inv(V))}-set(P)
assert len(W)==8
for w in sorted(W):
    A=P+[w]
    R={mul(inv(a),b)for a in A for b in A}-{I}
    examples=[]
    for a in R:
        for b in R-{a}:
           y=lift(A,I)^lift(A,a)^lift(A,b)
           if len(y)<=3: examples.append((a,b,y))
    print(w,len(examples),examples[:1])
    assert not examples

