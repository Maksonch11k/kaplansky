from itertools import combinations as cb
from pathlib import Path
import sys
sel=Path("raw").read_text().splitlines()
def bounded(E):
    for k,n in [(2,3),(3,6),(4,8),(5,12)]:
        for t in cb(range(6),k):
            if sum(i in t and j in t for i,j,p,q in E)>n:return False
    return True
for line in sys.stdin:
    i,*w=map(int,line.split())
    E=list(zip(*[iter(map(int,sel[i]))]*4))
    E.extend((p//6,q//6,p%6,q%6)for p,q in zip(*[iter(w)]*2))
    assert len(E)==16 and len({(i,p)for x,y,a,b in E for i,p in [(x,a),(y,b)]})==32
    if bounded(E):print("".join(str(u)for e in E for u in e))

