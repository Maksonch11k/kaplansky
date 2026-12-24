from matrices import gen
from itertools import permutations
from contextlib import redirect_stdout
def read(n):
    with open(n) as f:
        for line in f:
            X=list(map(int,line.split()[3:]))
            yield list(zip(*[iter(X)]*2))
def key(E):
    return min(tuple(sorted(tuple(sorted((s[i],s[j])))for i,j in E))for s in permutations(range(4)))
for m in (11,12):
    with open("tasks"+str(m),"w") as f,redirect_stdout(f):
        for h in (3,4):gen(7,4,m,h,{3:7})
T={key(E):i for i,E in enumerate(read("tasks11"))}
C=[{T[key(E[:i]+E[i+1:])]for i in range(len(E))} for E in read("tasks12")]
assert len(C)==20 and len(T)==31
chosen={0,1,2,3,10,16,18}
assert all(chosen & c for c in C)
print("covered",len(C),"by",sorted(chosen))
with open("all","w") as stream:
 for i,s in enumerate(open("tasks11")):
    if i in chosen:stream.write(s)

