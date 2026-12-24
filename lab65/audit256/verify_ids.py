from collections import Counter
import json,re,sys
from pathlib import Path
if not __debug__: raise RuntimeError("Enable assertions")
selected,echo,rules=(Path(p).read_text().splitlines() for p in sys.argv[1:])
assert len(selected)==len(echo)==len(rules)==195
counts=Counter()
allkeys=set()
for line,output,row in zip(selected,echo,rules):
    n,m,i,d,*edges=map(int,line.split())
    r=json.loads(output)
    assert r.pop('cpu')>=0
    assert r==dict(n=n,m=m,i=i,edges=edges,nodes=1,probes=0,reason="budget",excluded=False,open=0)
    words=row.split()
    assert list(map(int,words[:3]))==[n,m,i]
    assert len(words)>3+n and all(re.fullmatch('_[aAbB]*',s) for s in words[3:3+n])
    keys=list(map(int,words[3+n:]))
    assert len(keys)==len(set(keys))
    for k in keys:
        b=k.bit_length()-1
        assert k>1 and 2<=b<=62 and b%2==0
        w=tuple((k>>j)&3 for j in range(b-2,-1,-2))
        rev=tuple(x^1 for x in reversed(w))
        assert w==min(s[h:]+s[:h] for s in (w,rev) for h in range(len(s)))
        assert all(w[h-1]!=(x^1) for h,x in enumerate(w))
        assert all(w!=w[:h]*(len(w)//h) for h in range(1,len(w)//2+1))
    counts[n,m]+=len(keys)
    allkeys.update(keys)
print(sorted(counts.items()),"total",sum(counts.values()),"global distinct",len(allkeys))
