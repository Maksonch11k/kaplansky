from itertools import product

def finite(words,limit=90):
    # Right multiplication by a, b and B, with a^2=1.
    inv=(0,2,1)
    tab=[[-1]*3]
    parent=[0]
    def get(i):
        while parent[i]!=i:
            i=parent[i]
        return i
    def merge(i,j):
        i,j=get(i),get(j)
        if i==j:return
        if i>j:i,j=j,i
        parent[j]=i
        for a,b in enumerate(tab[j]):
            if b<0:continue
            i=get(i)
            c=tab[i][a]
            if c<0:tab[i][a]=b
            else:merge(b,c)
    def link(i,a,j):
        i,j=get(i),get(j)
        if tab[i][a]<0:tab[i][a]=j
        else:merge(tab[i][a],j)
        i,j=get(i),get(j)
        if tab[j][inv[a]]<0:tab[j][inv[a]]=i
        else:merge(tab[j][inv[a]],i)
    while len(tab)<limit:
        grow=None
        forced=False
        for i in range(len(tab)):
            if get(i)!=i:continue
            for w in words:
                l,r=0,len(w)
                p=q=get(i)
                while l<r and tab[p][w[l]]>=0:
                    p=get(tab[p][w[l]])
                    l+=1
                if l==r:
                    if p!=q:
                        merge(p,q)
                        forced=True
                    continue
                while r>l and tab[q][inv[w[r-1]]]>=0:
                    q=get(tab[q][inv[w[r-1]]])
                    r-=1
                if l==r:
                    if p!=q:
                        merge(p,q)
                        forced=True
                elif l+1==r:
                    link(p,w[l],q)
                    forced=True
            if grow is None and -1 in tab[get(i)]:
                grow=(i,tab[get(i)].index(-1))
        if forced:continue
        if grow is None:return sum(i==p for i,p in enumerate(parent))
        j=len(tab)
        tab.append([-1]*3)
        parent.append(j)
        link(*grow,j)
    return 0

def walk(k):
    for S in product((1,2),repeat=k):
        if S[0]!=1:continue
        for T in product((0,1),repeat=k):
            if any(not T[i] and S[i]!=S[(i+1)%k] for i in range(k)):continue
            yield S,T,tuple(z for s,t in zip(S,T) for z in ((s,0)if t else (s,)))
def scan(k,extra=[]):
    out=[]
    n=0
    for s,t,w in walk(k):
        n+=1
        if not finite([w]+extra):out.append((s,t,w))
    print("order",k,"extra",extra,"tested",n,"left",len(out),["".join("abB"[i] for i in w)for s,t,w in out][:30])
    return out
if __name__=="__main__":
    scan(3)
    scan(4)
    for q in [(1,)*4,(1,0)*4]:scan(5,[q])
