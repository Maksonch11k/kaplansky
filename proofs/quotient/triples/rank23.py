import subprocess,itertools
def canon(L):
 out=[]
 for p in itertools.permutations("012"):
  for d in [0,1]:
   z=[w.translate(str.maketrans("012","".join(p)))for w in L]
   out.append(" ".join(a+b for a,b in sorted(zip(z[3*d:3*d+3],z[3*(1-d):3*(1-d)+3]))))
 return min(out)
print(sorted({canon(l.split())for l in subprocess.check_output("./bip5",text=True).splitlines()[:-1]}))
for s in (1,-1):
 V={frozenset([(0,0)])}
 C=[(0,0),(1,0),(0,1)]
 def mul(a,b):return (a[0]+b[0]*s**(a[1]%2),a[1]+b[1])
 def inv(a):return (-a[0]*s**(a[1]%2),-a[1])
 W={mul(c,inv(d))for c in C for d in C if c!=d}
 for n in range(2,7):
  V={v|{w}for v in V for x in v for z in W if (w:=mul(x,z))not in v}
  def weight(v):
   p=set()
   for x in v:p^={mul(x,c)for c in C}
   return len(p)
  print(s,n,len(V),min(map(weight,V)))
