"""Independent finite upper bounds for the short words in C2 * C3."""
from collections import deque
from itertools import product

inverse = (0, 2, 1)
def representative(s):
    pool = {s}
    # Close under the three generators of the action, not an assumed orbit size.
    todo = [s]
    while todo:
        t = todo.pop()
        for u in (t[1:]+t[0], t[::-1], ''.join(str(1-int(a)) for a in t)):
            if u not in pool:
                pool.add(u)
                todo.append(u)
    return min(pool)

def bound(code):
    word = tuple(y for c in code for y in (0,1+int(c)))
    laws = [(1,1,1), (2,2,2)]
    for q in (word, tuple(inverse[x] for x in reversed(word))):
        for i in range(len(q)):
            if q[i:]+q[:i] not in laws:
                laws.append(q[i:]+q[:i])
    # Each entry is an actual equality X_i*g = X_j. Unknown is -1.
    edges = [[-1]*3]
    parent = [0]
    queue = deque([0])
    def find(i):
        while parent[i]!=i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    def connect(start, g, end):
        work = [(start,g,end),(end,inverse[g],start)]
        while work:
            a,x,b = work.pop()
            a,b = find(a),find(b)
            seen = edges[a][x]
            if seen < 0:
                edges[a][x] = b
                queue.append(a)
            elif find(seen)!=b:
                v,u = sorted((find(seen),b))
                parent[u] = v
                queue.append(v)
                for j,t in enumerate(edges[u]):
                    if t>=0:
                        work.append((v,j,t))
    i = 0
    while True:
        while queue:
            row = queue.popleft()
            if find(row)!=row:
                continue
            for w in laws:
                a = find(row)
                for j,c in enumerate(w):
                    if edges[a][c]<0:
                        break
                    a = find(edges[a][c])
                else:
                    # Make the final edge end at row too. This forces equality.
                    a = find(row)
                    for c in w[:-1]:
                        a = find(edges[a][c])
                    connect(a,w[-1],row)
                    continue
                b = find(row)
                for c in reversed(w[j+1:]):
                    t = edges[b][inverse[c]]
                    if t<0:
                        break
                    b = find(t)
                else:
                    connect(a,w[j],b)
        while i<len(edges) and (find(i)!=i or -1 not in edges[i]):
            i+=1
        if i==len(edges):
            break
        if len(parent)>100000:
            raise RuntimeError("undecided "+code)
        n = len(parent)
        parent.append(n)
        edges.append([-1]*3)
        connect(i,edges[i].index(-1),n)
    live = [i for i in range(len(edges)) if find(i)==i]
    for i in live:
        for x,t in enumerate(edges[i]):
            if t<0 or edges[find(t)][inverse[x]]<0 or find(edges[find(t)][inverse[x]])!=i:
                raise ValueError('incomplete table')
    return len(live)

def run():
    skip = {'0000000','00000000','01010101','000000000'}
    hand = {'000000','010101'}
    classes = set()
    for k in range(1,10):
        for t in product('01',repeat=k):
            s = representative(''.join(t))
            if s in classes:
                continue
            classes.add(s)
            if s not in skip|hand:
                print(s,bound(s))
    if len(classes)!=71 or not (skip|hand)<=classes:
        raise ValueError("orbits")
    print("1022 words, 65 finite upper bounds, 2 manual cases, 4 exceptions")
if __name__=="__main__":
    run()
