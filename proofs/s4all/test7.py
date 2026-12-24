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
    for y,z in ((3,3),(4,2),(4,3),(5,2)):
        A=[free('C'+t*i) for i in [0,1,2,y]]+[free('Cb'+t*i) for i in [0,1,z]]
        expected={(3,3):15,(4,2):23}.get((y,z),-1)
        cases.extend((expected,"0 0 0 7 10 0 3 "+" ".join(p)) for p in permutations(A))
out=check_output([sys.argv[1]],input="".join(line+"\n" for _,line in cases),text=True)
if list(map(int,out.split()))!=[n for n,_ in cases]:raise SystemExit("test failed")
print(len(cases),"cases passed")

