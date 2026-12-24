from itertools import combinations

def mul(p,q):
    a=0
    while q:
        if q&1:a^=p
        p<<=1
        q>>=1
    return a

def divide(p,limit=35):
    v=1
    u=0
    while v:
        b=v&-v
        if b>1<<limit: break
        v^=p*b
        u^=b
        if v.bit_count()==1 and u.bit_count()<=6:
            assert mul(p,u)==v^1
            yield (u,v.bit_length()-1)

def shapes():
    from math import gcd
    for a,b,c in combinations(range(1,36),3):
        if a>c-b or gcd(a,b,c)>1:continue
        p=1+(1<<a)+(1<<b)+(1<<c)
        forms=list(divide(p))
        if forms: yield p,forms

def fives():
    from math import gcd
    for a,b,c,d in combinations(range(1,21),4):
        if a>d-c or gcd(a,b,c,d)>1:continue
        p=1+(1<<a)+(1<<b)+(1<<c)+(1<<d)
        forms=[u for u,k in divide(p,20) if u.bit_count()==4]
        if forms:yield p

if __name__=="__main__":
    minima={p:min(u.bit_count() for u,k in forms) for p,forms in shapes()}
    assert minima=={15:2,23:3,27:3,139:5,51:4,99:5,195:6,45:6}
    assert list(divide(99))==[(31,10)]
    assert list(divide(139))==[(279,15)]
    print(minima)
    print(list(fives()))
