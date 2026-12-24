"""Cross-check the partition, the independently hashed inputs and completed runs."""
from collections import Counter
import subprocess as sp,sys
from pathlib import Path
if not __debug__: raise RuntimeError("Run without -O")
root=Path(__file__).resolve().parent
data=root/'t4plus/regular.txt'
assert (root/'t3/regular.txt').read_bytes()==data.read_bytes()
t=Counter()
graphs=set()
for line in data.read_text().splitlines():
    a=tuple(map(int,line.split('|')[0].split()))
    assert len(a)==12 and a not in graphs
    graphs.add(a)
    for i,x in enumerate(a):
        assert x.bit_count()==5 and 0<=x<4096 and not (x>>(11-i)&1)
        for j,y in enumerate(a):
            assert (x>>(11-j)&1)==(y>>(11-i)&1)
    t[max(sum((x&y).bit_count() for j,y in enumerate(a) if (x>>(11-j)&1))//2 for x in a)]+=1
assert len(graphs)==7849
assert [t[k] for k in range(11)]==[1,1,14,259,3044,3656,801,65,6,1,1]
print('Graphs by maximum triangles',sorted(t.items()),flush=True)
total=0
for folder,visits in zip(('bipartite','t0to2','t3','t4plus'),(20762354,270193022,336532327,653310366)):
    r=sp.run([sys.executable,'-B','check.py'],cwd=root/folder,stdout=sp.PIPE,text=True,check=True)
    s=r.stdout.strip().splitlines()[-1]
    assert s.startswith('COMPLETE '+str(visits)+' visits ') and '0 open' in s,s
    print(folder,s,flush=True)
    total+=visits
if '--nauty' in sys.argv:
    sp.run([sys.executable,'-B','compare.py'],cwd=root/'t4plus',check=True)
print('COMPLETE',sum(t.values()),'types,',total,'visits, 0 open')
