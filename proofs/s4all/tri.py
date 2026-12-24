from itertools import combinations_with_replacement
def trial(h,S,transitive=False):
    N=500
    p=list(range(N))
    def find(i):
        while p[i]!=i:
            p[i]=p[p[i]]
            i=p[i]
        return i
    def merge(i,j):
        i,j=find(i),find(j)
        if i!=j:p[max(i,j)]=min(i,j);return 1
        return 0
    inv=(3,2,1,0) if transitive else (0,2,1)
    M=[[-1]*len(inv) for _ in range(N)]
    def edge(i,x,j):
        r=0
        for a,b,c in [(i,x,j),(j,inv[x],i)]:
            a,c=find(a),find(c)
            if M[a][b]<0:M[a][b]=c;r=1
            else:r|=merge(M[a][b],c)
        return r
    rels=[[1]*h,[0,0,2,3,2] if transitive else sum(([0]+[1]*u for u in S),[])]
    for l in range(1,N):
        while True:
            r=0
            for i in range(l):
                if i!=find(i):
                    for x,j in enumerate(M[i]):
                        if j>=0:r|=edge(find(i),x,j)
                    continue
                for w in rels:
                    a=b=i;j=0;k=len(w)-1
                    while j<=k and M[a][w[j]]>=0:
                        a=find(M[a][w[j]]);j+=1
                    while j<=k and M[b][inv[w[k]]]>=0:
                        b=find(M[b][inv[w[k]]]);k-=1
                    if j>k:r|=merge(a,b)
                    elif j==k:r|=edge(a,w[j],b)
            if not r:break
        q=next(((i,x)for i in range(l)if find(i)==i for x in range(len(inv))if M[i][x]<0),None)
        if not q:return sum(find(i)==i for i in range(l))
        edge(*q,l)
for h in (5,6):
    for S in combinations_with_replacement(range(1,h),3):
        if S>tuple(h-x for x in S[::-1]):continue
        if h==6 and S[0]==S[2]:continue
        n=trial(h,S)
        if n is None:raise SystemExit("unfinished")
        print(h,S,n)

