"""Independent completion oracle for the simple graphs with three or four labels."""
import itertools as it
import struct
import subprocess as sp
import tempfile
import sys
from pathlib import Path
prog = sys.argv[1] if len(sys.argv)>1 else '/tmp/k64-piv/four/four'

def run(path,mode,m,start=0,last=0):
    p=sp.run([prog,tag,'0',str(mode),str(path),str(start),str(last),str(m)],stderr=sp.PIPE)
    assert p.returncode in (0,1),p.stderr
    assert b'done 1' in p.stderr
    for row in struct.iter_unpack('='+str(4*(L if mode==48 else n*m//2))+'i',path.read_bytes()):
        yield tuple(zip(*[iter(row)]*4))

def canonical(records,m):
    def under(per):
        pairs=[]
        for i,j,p,q in records:
            u,v=per[i]*n+p,per[j]*n+q
            pairs.append((u,v) if u<v else (v,u))
        return tuple(sorted(pairs))
    return min(under(tuple(range(k))+p) for p in it.permutations(range(k,m)))

def oracle(seed,m):
    # Generate every missing edge set
    # without using the driver's notion of a next edge or reservation.
    graph=set(it.combinations(range(m),2))
    filled={(i,j) for i,j,p,q in seed}
    labels=[set(range(n)) for i in range(m)]
    for i,j,p,q in seed:
        labels[i].remove(p)
        labels[j].remove(q)
    for absent in it.combinations(graph-filled,len(graph)-n*m//2):
        left=sorted(graph-filled-set(absent))
        if any(sum(i in e for e in left)!=len(labels[i]) for i in range(m)):continue
        if n==3 and k==4 and any(all(e not in absent for e in it.combinations(tri,2)) for tri in it.combinations(range(m),3)):continue
        indexes=[0]*m
        work=[]
        for i,j in left:
            work.append((i,j,indexes[i],indexes[j]))
            indexes[i]+=1
            indexes[j]+=1
        for perm in it.product(*(it.permutations(L) for L in labels)):
            if any(perm[i][u]==perm[j][v] for i,j,u,v in work):continue
            yield canonical(seed+tuple((i,j,perm[i][u],perm[j][v]) for i,j,u,v in work),m)

def seed_oracle():
    # Build every labelled star assignment before quotienting by the two actions.
    E=([(i,i+1) for i in range(k-1)]+[(0,k-1)]) if n==3 else [(0,1),(0,2),(1,2),(0,3),(1,3)]
    order={v:[u for u in range(k) if (min(u,v),max(u,v)) in E] for v in range(k)}
    aut=[a for a in it.permutations(range(k)) if all(tuple(sorted([a[i],a[j]])) in E for i,j in E)]
    axes=[it.permutations(range(n),len(order[i])) for i in range(k)]
    ids=set()
    for perm in it.product(*axes):
        labels={(i,j):p for i,line in enumerate(perm) for j,p in zip(order[i],line)}
        if any(labels[i,j]==labels[j,i] for i,j in E):continue
        def normalized(a):
            seen={}
            return tuple(seen.setdefault(labels[a[u],a[v]],len(seen)) for i,j in E for u,v in [(i,j),(j,i)])
        c=min(map(normalized,aut))
        ids.add(tuple((i,j,c[2*l],c[2*l+1]) for l,(i,j) in enumerate(E)))
    return ids

with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'out'
    for n,k,L,tag,m in ((4,4,5,'0102120313',5),(4,4,5,'0102120313',6),
                         (3,3,3,'c3',4),(3,3,3,'c3',6),(3,4,4,'c4',6)):
        seeds=list(run(path,48,m))
        assert set(seeds)==seed_oracle()
        expected={g for seed in seeds for g in oracle(seed,m)}
        assert expected
        for mode in (32,40):
            got=list(canonical(g,m) for g in run(path,mode,m))
            assert len(got)==len(expected) and set(got)==expected,(len(got),len(expected))
        print('tag',tag,'m',m,'seeds',len(seeds),'unique completions',len(expected))
