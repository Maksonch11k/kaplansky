"""Check the graph bounds on finite samples. Does not use any group solver."""
import random
from collections import Counter

def check(n, size, edges):
    adj = [set() for _ in range(size)]
    deg = [0]*size
    for u,v in edges:
        assert u != v
        adj[u].add(v)
        adj[v].add(u)
        deg[u]+=1
        deg[v]+=1
    assert min(deg) == max(deg) == n
    loss = [n-len(a) for a in adj]
    simple = max(loss)==0
    triangle = any(adj[u]&adj[v] for u,v in edges)
    use_third = simple and not triangle
    limit = 7 if use_third else 4
    cycles = set()
    def grow(path):
        start = path[0]
        if len(path)>2 and start in adj[path[-1]] and path[1] < path[-1]:
            cycles.add(path)
        if len(path)==limit:
            return
        for w in adj[path[-1]]:
            if w > start and w not in path:
                grow(path+(w,))
    for u in range(size):
        grow((u,))
    vcount, ecount = Counter(), Counter()
    for c in cycles:
        t = len(c)
        for i,u in enumerate(c):
            vcount[u,t]+=1
            v = c[i-1]
            ecount[u,v,t]+=1
            ecount[v,u,t]+=1
    def U(y,x):
        return vcount[y,4]-ecount[y,x,4]
    def A(v):
        return (n+1)*vcount[v,4]+2*vcount[v,5]+vcount[v,6]+sum(U(y,v) for y in adj[v])
    for v in range(size):
        assert 1+n*n-size <= n*loss[v]+sum(loss[y] for y in adj[v])+2*vcount[v,3]+vcount[v,4]
    if use_third:
        for v in range(size):
            assert 1+n+n*(n-1)+n*(n-1)**2-size <= A(v)
        for u,v in edges:
            rhs = A(u)+A(v)-U(u,v)-U(v,u)+(n-3)*ecount[u,v,5]+ecount[u,v,7]
            assert 2*sum((n-1)**k for k in range(4))-size <= rhs-2*ecount[u,v,4]
    return "triangle-free" if use_third else "triangles" if simple else "parallel"


rng = random.Random(147)
counts = Counter()
for n in range(3,8):
    for half in range(n, n+4):
        # A regular bipartite graph and a random union of perfect matchings.
        size = 2*half
        shifts = rng.sample(range(half), n)
        edges = [(i, half+(i+s)%half) for s in shifts for i in range(half)]
        counts[check(n,size,edges)]+=1
        for _ in range(12):
            edges = []
            for j in range(n):
                xs = rng.sample(range(size),size)
                edges.extend(zip(xs[::2],xs[1::2]))
            counts[check(n,size,edges)]+=1
    # Blow up C5 by equal independent sets to exercise the C5(edge) term.
    if n%2==0:
        t=n//2
        edges=[(u*t+i,((u+1)%5)*t+j) for u in range(5) for i in range(t) for j in range(t)]
        counts[check(n,5*t,edges)]+=1
print(dict(counts))
