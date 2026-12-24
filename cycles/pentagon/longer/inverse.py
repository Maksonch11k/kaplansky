import sig
sig.allow_inversion=True
from fastcases import all_configs, possible, shapeclass
from collections import Counter
if __name__=="__main__":
    if not __debug__:raise SystemExit(1)
    for n in (18,19,20):
        for e in range(21-n):
            S=Counter()
            for p in all_configs(n,e):
                c=sum(shapeclass(a)==(2,2)for a in p)
                if c and possible(p,int(n==20)):
                    S[c]+=1
                    assert (n==18 and c>4) or (n==19 and c>5)
            print(n,e,S)
