from factor import *
def shape(E):
    labels={}
    for f in permutations(range(4)):
        w=tuple(sorted(tuple(sorted((f[i],f[j])))for i,j,p,q in E))
        if not labels or w<min(labels):labels={w:[f]}
        elif w in labels:labels[w].append(f)
    def ordered(f):
        M=[[None]*4 for _ in range(6)]
        for i,j,p,q in E:
            M[p][f[i]]=(f[j],q)
            M[q][f[j]]=(f[i],p)
        U=set(range(6))
        key=[]
        while U:
            x=min(U)
            order=[x]
            for i in order:
                for a in M[i]:
                    if a and a[1] not in order:order.append(a[1])
            U-=set(order)
            def root(i):
                A=[i];out=[]
                for p in A:
                    for m in M[p]:
                        if m:
                            j,q=m
                            if q not in A:A.append(q)
                            out.append(1+6*j+A.index(q))
                        else:out.append(0)
                return tuple(out)
            key.append(min(map(root,order)))
        return tuple(sorted(key))
    return min(map(ordered,labels[min(labels)]))
def edges(s):return list(zip(*[iter(map(int,s.strip()))]*4))
def classify(E):
    out=[]
    for r,s in product(range(6),range(4)):
        A,B,L=reduce(E,r,s,4)
        if len(set(A))<6 or len(set(B))<4:return -1
        G=set(map(abs,sum(A+B+L,())))
        if len(G) not in [2,3]:continue
        for z in A:
            X=[red(inv(z),w) for w in A]
            if any((g,) not in X and (-g,) not in X for g in G):continue
            R={g:(i+1 if (g,)in X else -i-1)for i,g in enumerate(sorted(G))}
            def sub(w):return [R[x]if x>0 else -R[-x]for x in w]
            if max(map(len,X+B+L))>=32:continue
            out.append((len(G),sum(map(len,X+B+L)),[t for w in X+B+L for t in (len(w),*sub(w))]))
            return out[-1]
    return min(out) if out else None
if __name__=="__main__":
    seen=set()
    with open("inputs","w") as stream:
      for i,s in enumerate(sys.stdin):
        E=edges(s)
        key=shape(E)
        if key in seen:continue
        seen.add(key)
        j=classify(E)
        if not j:raise RuntimeError(i)
        elif j!=-1:print(i,j[0],4,len(E),0,*map(int,s.strip()),*j[2],file=stream)
    print("orbits",len(seen))
