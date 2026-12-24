from class16 import *
from pathlib import Path
from matrices import gen
from contextlib import redirect_stdout
def normalized(line):
    a=list(map(int,line.split()))
    assert a[:3]==[6,4,8] and len(a)==19
    E=list(zip(*[iter(a[3:])]*2))
    assert E==sorted(E,key=lambda e:e[::-1]) and all(i<j for i,j in E)
    return min(tuple(sorted(tuple(sorted((p[i],p[j])))for i,j in E))for p in permutations(range(4)))
with open("complete","w") as f,redirect_stdout(f):gen(6,4,8,3,{3:6})
assert sorted(map(normalized,open("complete")))==sorted(map(normalized,open("jobs")))
L=Path("final").read_text().splitlines()
c=Counter()
with open("remain","w") as out:
    for s in open("inputs"):
        i=int(s.split()[0])
        q=score(edges(L[i]),6)
        c[q]+=1
        if q<2:out.write(s)
print("remaining",sorted(c.items()))
