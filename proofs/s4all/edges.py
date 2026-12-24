from collections import Counter
import itertools
def mul(A,P):
    v=set()
    for i in P:v.symmetric_difference_update(x+i for x in A)
    return v
def shapes(P,j):
    w=max(P+[j])
    for c in range(1,10):
        for a in range(1,c+1):
            b=c-a
            for z in range(j*(a-1)+w+2 if b else 1):
                C=frozenset(range(0,j*a,j))|frozenset(range(z,z+j*b,j))
                if len(C)!=c:continue
                U=mul(C,[0,j])
                V=mul(C,P)
                if len(U)+len(V)<=6:
                    print(c,sorted(C),len(U),len(V))
for P,j in [([0,1,2,3],3),([0,1,2,5],4)]:shapes(P,j);print()

