from reciprocal import *
def profiles3():
 L=[q for q in C if len(q)==3]
 allowed=set()
 for F,R in generate(3,0):
    for J,S in generate(3,1):
       for i in set(R)&set(S):
          if i not in allowed and next(matches(L[i],F,J,3),None):
             allowed.add(i)
 print('three vertices, possible weight distributions',len(allowed),flush=True)
 for i in sorted(allowed):
    q=L[i]
    for A in product(*([tuple(tuple(sorted(s))for s in atom) for atom in D[f][a].values()]for b in q for f,a in b)):
       z=[];j=0
       for b in q:z.append(A[j:j+len(b)]);j+=len(b)
       yield z
def finish(L):
 assert xt(L)
 for i,j,k in permutations(range(len(L)),3):
    A=[]
    for a,b,c in [(i,j,k),(k,i,j),(j,k,i)]:
       u=L[a][b][0]
       v=L[a][c][1]
       if not u or not v:break
       target=L[b][a][1]
       if sorted(diff(z,min(u))for z in u)!=sorted(diff(z,min(target))for z in target):break
       if any(diff(z,min(u))[1] for z in u):break
       A.append(diff(min(u),min(v)))
    if len(A)<3 or any(abs(j)!=1 for i,j in A):continue
    D=[int(j<0)for i,j in A]
    B=[2*(i-1-D[k])+1+2*D[(k+1)%3]for k,(i,j)in enumerate(A)]
    if len({s%4 for s in B})==2:return 'odd power'
    if sum(B)%3==0:return 'cube'
 raise AssertionError(L)
def check():
 for r in (3,4,5):
    n=z=0;T=Counter()
    for P in profiles3() if r==3 else profiles(r):
       n+=1
       for L,N,p in merged(P,r):
          z+=1
          T[finish(L)]+=1
    print('classes',r,'profiles',n,'final',z,T,'survivors 0',flush=True)
if __name__=='__main__':check()
