from itertools import permutations
from subprocess import check_output
import sys
def free(w):
    out=[]
    for a in w:
        if out and out[-1]==a.swapcase():out.pop()
        else:out.append(a)
    return "".join(out) or '.'
cases=[]
for t in ('a','A','caaC','abA'):
    for y,z in ((3,3),(4,3),(3,4)):
        A=[free('C'+t*i) for i in [0,1,2,y]]+[free('C'+t*z+'B'),free('Cb')]
        T=t[::-1].swapcase()
        B=[free(e+'c') for e in ['',t,'B',T+'B',T+'b']]
        for q in range(6):
            expected=1 if (y,z)==(3,3) and q==5 else -1
            L=B[:]
            if q<5:L[q]='d'
            cases.extend((expected,"0 0 0 6 12 5 4 "+" ".join(p)+" "+" ".join(L)) for p in permutations(A))
out=check_output([sys.argv[1]],input="".join(line+"\n" for _,line in cases),text=True)
if list(map(int,out.split()))!=[n for n,_ in cases]:raise SystemExit("test failed")
print(len(cases),"cases passed")

