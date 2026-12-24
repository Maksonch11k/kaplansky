from itertools import combinations
from math import gcd
for b in range(2,7):
    for a in range(1,b):
        if gcd(a,b)>1:continue
        for d in range(1,6*b+1):
            p=[];r=1+(1<<d)
            while r.bit_length()>b:
                j=r.bit_length()-b-1;p.append(j)
                r^=(1+(1<<a)+(1<<b))<<j
            if not r and len(p)==6:print("trinomial",a,b,d,p[::-1])
for b in range(2,6):
    for a in range(1,min(7-b,b)):
        if gcd(a,b)>1:continue
        for A in combinations(range(1,5*b+1),5):
            M=(0,)+A
            if all(sum(x+d in M for x in M)==4 for d in (a,b)):
                print("two shifts",a,b,M)
