"""All 3-regular completions of a fixed 5-cycle on 10 vertices at girth >=5.
The five outside neighbours are distinct and the remaining degree-two graph must
be the pentagram. Canonicalize by the attachment to the old vertex, independently
of the solver's order of discovery.
"""
from pathlib import Path
import struct
import tempfile
import subprocess as sp
import itertools as it
import sys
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
        yield seed,f

def actual(row):
    arm={}
    for i,j,p,q in row:
        if i<5<=j:arm[j]=i
        if j<5<=i:arm[i]=j
    assert len(arm)==5 and len(set(arm.values()))==5
    pattern=[[-1]*3 for _ in range(5)]
    for i,j,p,q in row:
        if i>=5:
            a=arm[i];b=arm.get(j,j)
            pattern[a][{0:0,2:1,3:2}[(b-a)%5]]=p
        if j>=5:
            a=arm[j];b=arm.get(i,i)
            pattern[a][{0:0,2:1,3:2}[(b-a)%5]]=q
    return row[:5],tuple(map(tuple,pattern))

with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'out'
    seeds=read(48,path)
    expected={z for seed in seeds for z in valid(seed)}
    assert expected
    for mode in (32,40,32+65536,40+65536):
        got=list(map(actual,read(mode,path)))
        assert len(got)==len(expected) and set(got)==expected
        print('Petersen seed count',len(seeds),'mode',mode,'unique',len(got))
