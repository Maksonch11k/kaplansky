import json, hashlib, sys
from pathlib import Path
from collections import Counter
if not __debug__: raise RuntimeError("Enable assertions")
def digest(obj):
    return hashlib.sha256(json.dumps(obj,separators=(',',':'),ensure_ascii=False).encode()).hexdigest()
tasks=json.loads(Path('stars.json').read_text())
raw=Path('stars.in').read_text().splitlines()
init,*logs=map(json.loads,Path('reference.jsonl').read_text().splitlines())
assert len(raw)==len(tasks)==len(logs)==256
assert init['init'] and init['name']=='stars' and init['v']==0 and init['dir'].endswith('/general_turbo64_lab') and init['digest']==digest(tasks)
seen=set()
totals,counts=Counter(),Counter()
for pos,(line,t,r) in enumerate(zip(raw,tasks,logs)):
    n,m,i,d,*edges=map(int,line.split())
    key=n,m,i
    assert key not in seen and d==n and len(edges)==4*n
    seen.add(key)
    E=[edges[j:j+4] for j in range(0,len(edges),4)]
    assert t==dict(n=n,m=m,i=i,E=E)
    assert r['name']=='stars' and r['v']==0 and r['pos']==pos and (r['n'],r['m'],r['i'])==key and r['digest']==digest(t)
    assert list(dict.fromkeys(e[1] for e in E))==[1,2,3]
    assert len({(e[1],e[3]) for e in E})==n
    assert all(a==0 and b==k and b!=c and 0<=c<n for k,(a,j,b,c) in enumerate(E))
    totals[n,m]+=1
    assert r.get('byJoint',0) in (0,1)
    if r.get('byJoint',0)==1:
        counts[n,m]+=1
        print(line)
for size in sorted(totals):
    print(size,counts[size],totals[size],file=sys.stderr)
