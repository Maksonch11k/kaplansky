from itertools import permutations,combinations,product
from collections import defaultdict, Counter
import sys

def red(*words):
    a=[]
    for w in words:
        for i in w:
            if a and a[-1]==-i:a.pop()
            else:a.append(i)
    return tuple(a)
def inv(w):
    return tuple(-i for i in reversed(w))
def root(w):
    while w and w[0]==-w[-1]:w=w[1:-1]
    for i in range(1,len(w)//2+1):
        if w[:i]*(len(w)//i)==w:return w[:i]
    return w
def reduce(E,r,s,k):
    A=[(i+1,) if i!=r else () for i in range(6)]
    B=[(j+7,) if j!=s else () for j in range(k)]
    L=[red(A[p],B[i],inv(B[j]),inv(A[q]))for i,j,p,q in E]
    while True:
        L=sorted(set(map(root,L))-{()},key=lambda w:(len(w),w))
        for w in L:
            single=[u for u in w if w.count(u)+w.count(-u)==1]
            if not single:continue
            u=max(single,key=abs)
            i=w.index(u)
            v=inv(w[i+1:]+w[:i])
            def sub(x):return red(*(v if a==u else inv(v) if a==-u else (a,)for a in x))
            A=list(map(sub,A));B=list(map(sub,B));L=list(map(sub,L))
            break
        else:return A,B,L
def score(E,k):
    best=-1
    for r,s in product(range(6),range(k)):
        A,B,L=reduce(E,r,s,k)
        if len(set(A))<6 or len(set(B))<k:return 99
        for outer in (True,False):
            shifts=defaultdict(list)
            for i,j in permutations(range(6),2):
                t=red(A[j],inv(A[i])) if outer else red(inv(A[i]),A[j])
                shifts[t].append((i,j))
            for t,pairs in shifts.items():
                if any(len({v for p in T for v in p})==6 for T in combinations(pairs,3)):
                    if outer:return 99
                    best=max(best,sum(red(t,b) in B for b in B))
    return best
if __name__=='__main__':
    counts=Counter()
    for i,s in enumerate(sys.stdin):
        a=list(map(int,s.strip()))
        assert len(a) in (40,52)
        k=4 if len(a)==40 else 5
        value=score(list(zip(*[iter(a)]*4)),k)
        counts[value]+=1
        if value<2:print(i,value,s.strip())
    print(sorted(counts.items()))
