def inv(w):
 return tuple(-x for x in reversed(w))
def mul(a,b):
 z=list(a)
 for x in b:
  if z and z[-1]==-x:z.pop()
  else:z.append(x)
 return tuple(z)
def subst(w,x,y):
 p=()
 for t in w:
  z=x if abs(t)==1 else y
  p=mul(p,z if t>0 else inv(z))
 return p
def norm(A,B):
 def order(A,B):
  rows=sorted(len(mul(inv(a),b))for a in A for b in A)
  cols=sorted(len(mul(a,inv(b)))for a in B for b in B)
  return [sum(x*x for x in rows)+sum(x*x for x in cols),max(rows),sum(len(w)**2 for w in A+B)]
 for step in range(5):
  best=order(A,B)
  saved=None
  for x,y in [((1,),(2,))]+[((1,j),(2,)) for j in [2,-2]]+[((1,),(2,j))for j in [1,-1]]+[((j,1),(2,))for j in [2,-2]]+[((1,),(j,2))for j in [1,-1]]:
   AA=[subst(w,x,y)for w in A];BB=[subst(w,x,y)for w in B]
   AA=min(([mul(inv(q),r)for r in AA]for q in AA),key=lambda p:sum(len(w)**2 for w in p))
   BB=min(([mul(r,inv(q))for r in BB]for q in BB),key=lambda p:sum(len(w)**2 for w in p))
   val=order(AA,BB)
   if val<best:best=val;saved=AA,BB
  if saved:A,B=saved
  else:break
 return A,B
