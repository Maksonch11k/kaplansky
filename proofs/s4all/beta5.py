from collections import Counter
import itertools as I
def shapes(m,D):
    for c in range(1,m+1):
        for g in I.product(range(1,D+1),repeat=c-1):
            C=sum(1<<p for p in I.accumulate((0,)+g))
            P=0
            for i in range(D+1):P^=C<<i
            v=P.bit_count()
            if v<=2*m and v<=2*(m-c):
                yield c,v,C
def configs(m,D,slots):
    def rec(m,v,Z,start):
        if not m:
            yield Z
            return
        for i in range(start,len(slots)):
            a,b,c=slots[i]
            if a>m:break
            if b>v:continue
            yield from rec(m-a,v-b,Z+(c,),i)
    return rec(m,2*m,(),0)
if __name__=="__main__":
    m,D=10,4
    slots=list(shapes(m,D));print(len(slots))
    cases=list(configs(m,D,slots))
    print(Counter(len(X) for X in cases))
    print(Counter(tuple(sorted(c.bit_count()for c in X))for X in cases).most_common(20))

