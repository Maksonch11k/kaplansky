import sys
import math
import dirs
def calc(A):
    A=list(A)
    h=math.gcd(*(a for a,b in A))
    if not h:return (0,0,math.gcd(*(b for a,b in A)))
    if h%2:
        w=next(b for a,b in A if a%2)
        d=math.gcd(*(b-w*(a%2)for a,b in A))
    else:
        d=math.gcd(*(a*j-i*b for a,b in A for i,j in A))//h
        x=w=0
        for a,b in A:
            if not a:continue
            if a<0:a=-a;b=-b
            if not x:x,w=a,b;continue
            z=math.gcd(x,a)
            k=pow(x//z,-1,a//z)
            w=k*w+((z-k*x)//a)*b
            x=z
    return h,w%d if d else w,d
def solve(r):
    D={dirs.diff(x,y) for f,a in dirs.atoms(r) for u,v in dirs.data()[f][a].values() for z in [u,v]for x in z for y in z}
    R={(0,0,0):[]}
    Q=list(R); n=0
    for H in Q:
      for x in D:
        n+=1
        L=R[H]+[x]
        k=calc(L)
        assert k==dirs.gen(L),(L,k,dirs.gen(L))
        assert (k==H)==dirs.mem(H,x)
        if k not in R:R[k]=L;Q.append(k)
    del R[1,0,1]
    assert set(R)==set(dirs.possible(r))
    print(r,len(D),len(R),n,flush=True)
if __name__=="__main__":
    if "--pair" in sys.argv:dirs.seed.remove(dirs.V)
    solve(3)
    solve(4)
