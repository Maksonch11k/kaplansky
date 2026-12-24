from dirs import *
def normal(H):
 h,w,l=H
 return (2%l==0 if l else False)if h%2 else (2*w%l==0 if l else w==0)
@lru_cache(None)
def options(r,k,H,idx):
 f,a=k
 z=set()
 for p in data()[f][a].values():
    s=p[idx]; t=sizes(s,H)
    if len(t)>=r:continue
    if r==3 and any(i[0]%2==0 and i[1]==0 and not mem(H,i)for x in s for y in s for i in [diff(x,y)]):continue
    z.add(t)
 return z
def allowed(r,H):
 if r==3 and H[2]in(1,2):return False
 return True
@lru_cache(None)
def generate(r,idx):
 C=[q for q in cases()if len(q)==r]
 R=Counter();L=[]
 for H in possible(r):
    if not allowed(r,H):continue
    a=[i for i,q in enumerate(C)if all(options(r,k,H,idx)for b in q for k in b)]
    if not a:continue
    R[H]=len(a)
    L.append((H,a))
 return L
if __name__=="__main__":
 for r in [3,4]:
    for idx in (0,1):generate(r,idx)

