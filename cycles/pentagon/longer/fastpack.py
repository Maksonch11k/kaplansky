from fastcases import *
from pathlib import Path
import sys
def paired(k):
    O,V=k
    return (O+((),))[:2],(V+((),))[:2]
def fixed(P):
    choices=[]
    for p,r in Counter(P).items():
        O,V=paired(p)
        opts=[(O,V)]
        if O[0]!=O[1] and V[0]!=V[1]:
            opts.append((O,V[::-1]))
        choices.append(combinations_with_replacement(opts,r))
    for L in product(*choices):
        yield Counter(p for k in L for p in k)
def encode(T):
    shapes={():0}
    def label(a):
        if a not in shapes:shapes[a]=len(shapes)
        return shapes[a]
    items=sorted(T.items(),key=lambda z:(-sum(map(len,sum(z[0],()))),z[1]))
    a=[len(items)]
    for p,c in items:
        a+=[c]+[label(x)for x in sum(p,())]
    return " ".join(map(str,a))
if __name__=="__main__":
    m=int(sys.argv[1])
    for n in range(13,m//2+1):
        for P in all_configs(n,m//2-n):
            c=sum(shapeclass(p)==(2,2)for p in P)
            if not c:continue
            if n==13 and c>3:continue
            if not possible(P,int(n>13)):continue
            for T in fixed(P):print(encode(T))
