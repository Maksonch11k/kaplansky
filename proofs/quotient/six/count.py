from itertools import permutations, product, combinations
K=6
edges=[(i,j)for j in range(K)for i in range(j)]
def normalized(M):
    k=len(M)
    return max(tuple(tuple(M[i][j]for i in p[:m])for m,j in enumerate(p))for p in permutations(range(k)))
def masks(M):
    k=len(M)
    for r in range(1,k+1):
        for S in combinations(range(k),r):
            yield S,3*r-sum(M[i][j]for i,j in combinations(S,2))
def task(kfinal,target):
    stack=[[[0]]]
    for k in range(1,kfinal):
        out=[]
        for M in stack:
            S=list(masks(M))
            options=[range(min(3,6-sum(row))+1) for row in M]
            for t in product(*options):
                if sum(t)>6:continue
                if k+1==kfinal:
                   if sum(t)+sum(map(sum,M))//2!=target or min(sum(M[i])+t[i]for i in range(k))<target-3*(kfinal-2):continue
                if k+1<kfinal and sum(map(sum,M))//2+sum(t)+6*(kfinal-k-1)<target:continue
                if any(sum(t[i]for i in s)>bound for s,bound in S if len(s)<kfinal-1):continue
                A=[row+[w]for row,w in zip(M,t)]+[list(t)+[0]]
                z=tuple(tuple(row[:i])for i,row in enumerate(A))
                if any(tuple(tuple(A[a][b]for b in p[:i])for i,a in enumerate(p))>z for p in permutations(range(k+1))):continue
                out.append(A)
        stack=out
        print(k+1,len(stack),flush=True)
    return stack
if __name__=="__main__":
    from collections import Counter
    S=task(6,16)
    print(Counter(tuple(sorted(map(sum,M))) for M in S))
    print(Counter(max(map(max,M))for M in S))

