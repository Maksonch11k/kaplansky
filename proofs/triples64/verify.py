from cross import *
def verify():
 D=data()
 print("seed",seed,flush=True)
 for r in (3,4):
    C=[q for q in cases()if len(q)==r]
    print('classes',r,'distributions',len(C),flush=True)
    if r==3:
       # Without reciprocal arrows there is only one incoming neighbour per vertex.
       # At least one cluster has <=3 points. The differences of V generate H.
       for f,a in atoms(r):
          if a[0]<=3:
             for _,v in D[f][a].values():
                assert gen([diff(x,next(iter(v)))for x in v])==(1,0,1)
    A=generate(r,0);B=generate(r,1)
    print("directions",len(A),len(B),flush=True)
    matrices=0
    for F,I in A:
      for H,J in B:
        for i in set(I)&set(J):
          q=C[i]
          for m in matches(q,F,H,r):
             matrices+=1
             assert r==4
             assert any(x*y for a in m for x,y in a)
             for arrangement in product(*(choices(b,F,H,k)for b,k in zip(q,m))):
                 assert not admissible(arrangement,F,H,m),(q,F,H,m,arrangement)
    print("matrices",matrices,"survivors",0,flush=True)
if __name__=="__main__":
 import sys
 assert __debug__
 if '--pair' in sys.argv:seed.remove(V)
 verify()

