from prepare import *
def tasks():
 D=json.load(open('stars.json'))
 for i,E in enumerate(D):
    k=max(e[1]for e in E)
    for r in range(max(2,k-1),4):
       M=choose(E,r)
       if not M:continue
       A,B,R=M
       duplicate=len(set(A))<len(A)or len(set(B))<len(B)
       tag='dup' if duplicate else 'eq' if R else 'free'
       yield i,r,k,tag,encoded(i,E,M,r)
       break
if __name__=="__main__":
 L=Counter()
 t={k:open(k+'.txt','w')for k in ('r2','r3a','r3b','dup')}
 for i,r,k,tag,v in tasks():
    L[r,k,tag]+=1
    key='dup'if tag=='dup'else 'r2'if r==2 else 'r3a'if k==3 else 'r3b'
    print(v,file=t[key])
 print(L)

