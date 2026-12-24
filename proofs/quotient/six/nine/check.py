from class6 import *
from pathlib import Path
from matrices import gen
from contextlib import redirect_stdout
def normalized(line):
    a=list(map(int,line.split()))
    assert a[:3]==[6,4,9] and len(a)==21
    E=list(zip(*[iter(a[3:])]*2))
    assert E==sorted(E,key=lambda e:e[::-1]) and all(i<j for i,j in E)
    return min(tuple(sorted(tuple(sorted((p[i],p[j])))for i,j in E))for p in permutations(range(4)))
with open("complete","w") as f,redirect_stdout(f):gen(6,4,9,3,{3:6})
assert sorted(map(normalized,open("complete")))==sorted(map(normalized,open("jobs")))
L=Path("open9").read_text().splitlines()
I=Path("inputs").read_text().splitlines()
K=Path("log").read_text().splitlines()
assert len(I)==len(K)==436
tot=Counter()
for i,t in zip(I,K):
    j,r,k,calls,trials,hits,n,shorts=map(int,t.split()[:8])
    assert [j,r,k]==list(map(int,i.split()[:3])) and not shorts
    if n:
        q=score(edges(L[j]),4)
        assert q>=2
        tot[q]+=1
print("closed",sum(tot.values()),sorted(tot.items()))
