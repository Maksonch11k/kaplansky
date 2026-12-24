import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from shortq import finite
from collections import Counter
import sys
def words(t):
    G=[dict()for j in t]
    for i,j in enumerate(t):
        G[i][0]=i^1
        if j>=0:
            assert 2 not in G[j]
            G[i][1]=j;G[j][2]=i
    W={0:()};Q=[0]
    for i in Q:
        for a,j in G[i].items():
            if j not in W:W[j]=W[i]+(a,);Q.append(j)
    assert len(W)==len(t)
    return [W[i]+(1,)+tuple((0,2,1)[q]for q in W[j][::-1]) for i,j in enumerate(t) if j>=0]

def cyclic(w):
    s=[]
    for i in w:
        if s and s[-1]==(0,2,1)[i]:s.pop()
        else:s.append(i)
    while s and s[0]==(0,2,1)[s[-1]]:s=s[1:-1]
    return "".join("abB"[j]for j in s)
def proof(R):
    reduced=[cyclic(r) for r in R]
    for w in reduced:
        if not w:continue
        for v in (w,w[::-1]):
            for i in range(len(v)):
                u=v[i:]+v[:i]
                for q in (u,u.translate(str.maketrans("bB","Bb"))):
                    if q in ("abbabb","abbaBB"):return -1
                    if q in ("BBaBabbaba","BBaBaBBaba"):return -2
                    if q=="BBaBabbaBa" and ("bbbb" in reduced or "BBBB" in reduced):return -3
    k=finite(R,120)
    if not k:print("open",reduced)
    return k
def counts(path):
    C=Counter()
    for l in open(path):
        R=words(list(map(int,l.split())))
        C[proof(R)]+=1
    return sorted(C.items())
if __name__=="__main__":
    for path in sys.argv[1:]:
        print(path,counts(path))
