"""Reproduce the two supplemental 8 by 8 samples using the frozen screen."""
from pathlib import Path
import json, random, hashlib, sys
d=Path(__file__).resolve().parent
def read(name):return(d/(name+'.in')).read_text().splitlines()
def key(l):return int(l.split()[2])
if not __debug__:raise SystemExit('Run without -O')
catalogue=read('selection/8x8')
info=[json.loads(l)for l in(d/'selection/8x8.screen').read_text().splitlines()]
assert len(info)==len(catalogue)==14840 and [key(l)for l in catalogue]==[v['i']for v in info]
rows=[l for l,v in zip(catalogue,info) if not v['done']]
prev=read('8x8')+read('square2')
assert len(rows)==len(set(rows))==8503 and set(prev)<=set(rows)and len(set(prev))==40
rows=[l for l in rows if l not in set(prev)]
third=random.Random(741116).sample(rows,64)
assert third==read('square3')
fourth=sorted(set(rows)-set(third),key=lambda l:hashlib.sha256(('square4:'+l).encode()).digest())[:96]
if '--generate' in sys.argv:
    print(*fourth,sep='\n')
else:
    assert fourth==read('square4')
    assert len(set(map(key,prev+third+fourth)))==200
    print('8x8 selection verified',len(prev),len(third),len(fourth))
