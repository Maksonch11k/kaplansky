from collections import Counter
import json,itertools
def mul(x,y):
 k=0
 while k<len(x) and k<len(y) and x[-1-k]==-y[k]:k+=1
 return x[:len(x)-k]+y[k:]
def inv(x):return tuple(-i for i in x[::-1])
def candidate(E,h,*basis):
 n=len(E);w=1+max(e[1]for e in E)
 A=[None]*n;B=[None]*w
 A[h]=B[0]=()
 for j,u in enumerate(basis,1):A[u]=(j,)
 unknown=n+w-len(basis)-2
 while unknown:
    old=unknown
    for _,q,i,l in E:
        if A[l]!=None and A[i]!=None:
            if B[q]==None:B[q]=mul(inv(A[l]),A[i]);unknown-=1
        elif A[l]!=None and B[q]!=None:
            A[i]=mul(A[l],B[q]);unknown-=1
        elif A[i]!=None and B[q]!=None:
            A[l]=mul(A[i],inv(B[q]));unknown-=1
    if old==unknown:return
 R=[mul(A[i],inv(mul(A[l],B[q])))for _,q,i,l in E]
 R=[x for x in R if x]
 return A,B,R
def encoded(i,E,p,r=2):
 A,B,R=p
 Z=[i,r,len(B),len(E),0]+sum(E,[])+sum(([len(z)]+list(z)for z in A+B+R),[])
 return ' '.join(map(str,Z))
def options(E,r=2):
 n=len(E)
 for h in range(n):
    for basis in itertools.combinations([t for t in range(n)if t!=h],r):
       c=candidate(E,h,*basis)
       if c:yield c
def choose(E,r=2):
 C=list(options(E,r))
 if not C:return
 def score(data):
    A,B,R=data
    p=Counter(mul(i,j)for i in A for j in B)
    u=sorted(len(q)for q,j in p.items()if j%2)
    return (len(R),sum(map(len,R)),len(u),sum(t*t for t in u),sum(map(len,A+B)))
 return min(C,key=score)
def main():
 d=json.load(open('stars.json'))
 L=Counter()
 t=open('rank2.txt','w')
 for i,E in enumerate(d):
    k=max(e[1]for e in E)
    if k>3:continue
    M=choose(E)
    if M:
       A,B,R=M
       duplicate=len(set(A))<len(A)or len(set(B))<len(B)
       L[k,'dup' if duplicate else 'eq' if R else 'free']+=1
       print(encoded(i,E,M),file=t)
    else:L[k,'none']+=1
 print(L)
if __name__=="__main__":main()

