from collections import Counter
import itertools
def cycles(G,L):
    def go(path):
        i=path[-1]
        if len(path)==L:
            if i in G[path[0]]and path[1]<i:yield path
            return
        for j in G[i]:
            if j>path[0] and j not in path:yield from go(path+[j])
    for i in range(len(G)):yield from go([i])
def check(C):
    R={}
    for q in C:
        for i,j in zip(q,q[1:]+q[:1]):
            if (i,j) in R:continue
            R[i,j]=len(R);R[j,i]=len(R)
    V=[-1]*len(R)
    S=[[]for _ in V]
    for q in C:
        E=[R[i,j]for i,j in zip(q,q[1:]+q[:1])]
        for a,b in zip(E,E[1:]+E[:1]):
            S[a].append(b);S[b].append(a)
    for i in range(len(R)):
        if V[i]>=0:continue
        L=[i];V[i]=1;V[i^1]=0
        while L:
            u=L.pop()
            for v in S[u]+[a^1 for a in S[u^1]]:
                if V[v]==0:return False
                if V[v]<0:V[v]=1;V[v^1]=0;L.append(v)
    return True
if __name__=="__main__":
 for n in [11,12,13]:
    C=Counter()
    for l in open("s"+str(n)):
        G=[set()for _ in range(n)]
        for c,(i,j) in zip(l.replace(" ",""),itertools.combinations(range(n),2)):
            if c=="1":G[i].add(j);G[j].add(i)
        E4=list(cycles(G,4))
        if not E4:continue
        E5=list(cycles(G,5))
        if check(E4+E5):
            C[sum(len(S)==4 for S in G),len(E4),len(E5)]+=1
    print(n,C)
