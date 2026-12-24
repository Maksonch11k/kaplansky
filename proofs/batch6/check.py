"""Validate each star decomposition and read only finished runs. No generator import."""
from pathlib import Path
import itertools,json
from catalog import validate
def inverse(word):
 return tuple(-j for j in word[::-1])
def free(*words):
 a=[]
 for w in words:
    for x in w:
       if a and a[-1]==-x:a.pop()
       else:a.append(x)
 return tuple(a)
def read(line,stars):
 it=iter(map(int,line.split()))
 i,r,k,n,z=itertools.islice(it,5)
 assert r in (2,3) and n==6 and z==0
 E=[list(itertools.islice(it,4))for j in range(n)]
 assert E==stars[i] and k==max(e[1]for e in E)+1
 assert len(set((e[1],e[3])for e in E))==6
 W=[]
 for t in it:
    a=tuple(itertools.islice(it,t))
    assert 0<=t<32 and len(a)==t and all(1<=abs(x)<=r for x in a)and free(a)==a
    W.append(a)
 A,B,R=W[:n],W[n:n+k],W[n+k:]
 assert len(B)==k and B[0]==()
 C=[free(A[p],inverse(B[j]),inverse(A[q]))for _,j,p,q in E]
 assert R==[w for w in C if w]
 # The words for the rows must be *forced* by the star.
 # Start from one identity row and r designated rows. Apply only
 # equations that hold in the free group, ignoring all extra relators.
 G=[()]+[(x,)for x in range(1,r+1)]
 for base in itertools.product(*([h for h,a in enumerate(A)if a==g]for g in G)):
    known=set(base)|{n}
    while True:
       prev=len(known)
       for (_,j,p,q),w in zip(E,C):
          if w:continue
          T={n+j,p,q}
          if len(T-known)==1:known.update(T)
       if len(known)==prev:break
    if len(known)==n+k:break
 else:raise AssertionError(('not forced',i))
 return i,r,k,len(set(A))<n or len(set(B))<k
def proof(stars,prefixes):
 assert __debug__
 IDs=set()
 for p in prefixes:
    rows={}
    for l in Path(p+'.txt').read_text().splitlines():
       i,r,k,dup=read(l,stars)
       assert i not in IDs and i not in rows
       assert dup==(p=='dup')
       rows[i]=(r,k)
    if p=='dup':
       IDs.update(rows);continue
    for l in Path(p+'.log').read_text().splitlines():
       a=l.split()
       if a[1] in ('incomplete','error','timed'):continue
       assert len(a)==9
       i,r,k,c,t,h,o,s=map(int,a[:-1])
       assert (r,k)==rows.pop(i) and min(c,t,h)>=0 and o==s==0 and float(a[-1])>=0
       IDs.add(i)
    print(p,'unverified',len(rows))
    if p=='r2':assert not rows
 print('verified',len(IDs))
 return IDs
if __name__=='__main__':
 import sys
 d=json.load(open('stars.json'))
 validate(d)
 proof(d,sys.argv[1:]or ['dup','r2'])

