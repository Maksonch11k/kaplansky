from pattern import *
with open('small','w') as f:
 n=0
 for b in blocks(12):
    if not (2<=len(b)<=3):continue
    data=[shape(row) for row in b]
    R=sum(t[2] for t in data)
    q=sum(t[3] for t in data)
    if R<0 or not q:continue
    assert not R%2
    b=sorted(b,key=lambda p:(-int(shape(p)[3]>0),-len(p),p))
    print(n,len(b),q,R//2,*(shape(p)[0] for p in b),file=f);n+=1
print(n)
