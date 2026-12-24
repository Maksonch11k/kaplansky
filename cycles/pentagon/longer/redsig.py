from sig import *
import math
def reduce_profiles(ex):
    t=(1,1)+ex
    C=[list(profiles(r,2*max(t[:i]+t[i+1:])))for i,r in enumerate(t)]
    while True:
        S=[set(s for p in cp for s in p[0]) for cp in C]
        V=[set(s for p in cp for s in p[1]) for cp in C]
        old=list(map(len,C));new=[]
        for i,L in enumerate(C):
            a=set().union(*(S[:i]+S[i+1:]));b=set().union(*(V[:i]+V[i+1:]))
            new.append([(o,v)for o,v in L if all(s in a for s in v) and all(s in b for s in o)])
        C=new
        if list(map(len,C))==old:break
    return C
def parts(n,k=1):
    if not n:yield ();return
    for i in range(k,n+1):
        for p in parts(n-i,i):yield (i+1,)+p
