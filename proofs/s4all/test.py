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
    for y,z in ((3,3),(5,4),(3,4),(5,3)):
        for b in (3,4,-3):
            A=[free('C'+t*i) for i in [0,1,2,y]]+['Cb',free('Cb'+t*z)]
            B=['b',free((t if b>0 else t[::-1].swapcase())*abs(b)+'b')]
            expected=2 if (y,z)==(5,4) else 1 if (y,z)==(3,3) else -1
            cases.extend((expected,"0 0 0 6 12 2 3 "+" ".join(p)+" "+" ".join(B)) for p in permutations(A))
out=check_output([sys.argv[1]],input="".join(line+"\n" for _,line in cases),text=True)
if list(map(int,out.split()))!=[n for n,_ in cases]:raise SystemExit("test failed")
print(len(cases),"cases passed")

