"""Identify the shift consequences certified in README, FIVE, EXTERNAL."""
from itertools import permutations
import json
def test(E):
    f=[q for u,j,p,q in E]
    c=[j for u,j,p,q in E]
    for i in range(6):
        j=f[i];k=f[j];l=f[k]
        if len({i,j,k,l})!=4 or f[l]!=i or c[i]!=c[j] or c[k]!=c[l] or c[i]==c[k]:continue
        X={i,j,k,l}
        def step(u,v):return f[u]==v and c[u] in (c[i],c[k])
        u,v=sorted(set(range(6))-X)
        if step(u,v)or step(v,u):return 'inner'
        if any(step(a,b)or step(b,a)for a in (u,v)for b in X):return 'five'
        if c[u]==c[v] and f[u]in X and f[v]in X and f[u]!=f[v]:return 'outer'
        if any(c[a]==c[b]and f[a]==b and f[b]in X for a,b in [(u,v),(v,u)]):return 'open'
if __name__=="__main__":
    d=json.load(open('../batch6/stars.json'))
    done=[int(l.split()[0])for l in open('../batch6/checked.txt')]
    for mode in ('inner','five','outer','open'):
        print(mode,[i for i,E in enumerate(d)if test(E)==mode and not done[i]])

