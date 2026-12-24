"""Independent completion and girth oracle for the 10-vertex Petersen graph."""
from pathlib import Path
import itertools as it, tempfile, subprocess as sp, sys, struct
from collections import defaultdict
prog=Path(sys.argv[1])
def read(mode,path):
    z=sp.run([prog,'c5','0',str(mode),str(path),'0','0','10'],capture_output=True)
    assert z.returncode==(0 if mode==48 else 1),z.stderr
    N=20 if mode==48 else 60
    return [tuple(zip(*[iter(row)]*4)) for row in struct.iter_unpack('='+str(N)+'i',path.read_bytes())]

def valid(seed):
    missing=[set(range(3)) for _ in range(5)]
    for i,j,p,q in seed:
        missing[i].remove(p);missing[j].remove(q)
    arms=tuple(L.pop() for L in missing)
    perms=tuple(it.permutations(range(3)))
    for f in it.product(*(tuple(p for p in perms if p[0]!=a) for a in arms)):
        if any(f[i][1]==f[(i+2)%5][2] for i in range(5)):continue
        row=seed+tuple((i,i+5,arms[i],f[i][0]) for i in range(5))+tuple((i+5,(i+2)%5+5,f[i][1],f[(i+2)%5][2]) for i in range(5))
        yield normal(row)

def normal(row):
    arm={i:i for i in range(5)}
    for i,j,p,q in row:
        if i<5<=j:arm[j]=i+5
        if j<5<=i:arm[i]=j+5
    assert len(arm)==10 and len(set(arm.values()))==10
    return tuple(sorted(min((arm[i],arm[j],p,q),(arm[j],arm[i],q,p)) for i,j,p,q in row))

def pentagons(row):
    neighbours=defaultdict(set)
    for i,j,p,q in row:
        neighbours[i].add(j)
        neighbours[j].add(i)
    def rec(path):
        i=path[-1]
        if len(path)==5:
            if path[0] in neighbours[i] and path[1]<i:yield path
        else:
            for j in neighbours[i]:
                if j>path[0] and j not in path:yield from rec(path+(j,))
    return [p for i in range(10) for p in rec((i,))]

scores=[tuple(map(int,l.split()[2:])) for l in Path('../lab/results64/order/families-2-26.log').read_text().splitlines() if l.startswith('S 5 ')]
priority={k:i for i,(k,c) in enumerate(sorted(scores,key=lambda a:(a[1],a[0])),1)}
def order(w):
    opts=[]
    for a in [w,w[::-1]]:
        for p in range(0,10,2):
            seq=a[p:]+a[:p]
            ups=[int((y-x)%3==1) for x,y in zip(seq,seq[1:]+seq[:1])]
            value=sum(t<<i for i,t in enumerate(reversed(ups)))
            opts.extend([value,1023-value])
    return priority.get(min(opts),0)
def accepted(row):
    arc={}
    for i,j,p,q in row:
        arc[i,j]=p
        arc[j,i]=q
    def key(c):return order([arc[i,j] for a,b in zip(c,c[1:]+c[:1]) for i,j in [(a,b),(b,a)]])
    return key((0,1,2,3,4))==min(map(key,cycles))
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'out'
    seeds=read(48,path)
    expected={z for seed in seeds for z in valid(seed)}
    cycles=pentagons(next(iter(expected)))
    assert len(cycles)==12 and len(seeds)==23
    target={z for z in expected if accepted(z)}
    assert 0<len(target)<len(expected)
    for mode in (32,40,32+65536,40+65536):
        got=list(map(normal,read(mode,path)))
        selected=target if (mode&65536) and len(sys.argv)==2 else expected
        assert len(got)==len(selected) and set(got)==selected
        print('Petersen seeds',len(seeds),'mode',mode,'unique',len(got))
