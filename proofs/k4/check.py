"""Audit the complete connected k=4 inventory and three independent logs."""
from pathlib import Path
from itertools import product
import sys,math,json,hashlib
root=Path(__file__).resolve().parent
LIMIT=30000000
def require(cond,why):
    if not cond: raise ValueError(why)
def describe(v):
    require(len(v)==4 and sum(x.bit_count() for x in v)==12,'bad column count')
    for mask in v:
        require(mask>0 and mask&1 and mask.bit_length()<=17,'mask bounds')
        require('00' not in bin(mask)[2:],'gap > 2')
    q=sum((x&(x<<1)).bit_count() for x in v)
    total=sum((x^(x<<1)^(x<<2)).bit_count() for x in v)
    require(q>0 and total%2==0 and 0<total<=24,'bad q or support')
    return q,(24-total)//2
def expected():
    # Build every ordered composition, using a binary mask of the gaps.
    allset=set()
    for a,b,c in product(range(1,10),repeat=3):
        d=12-a-b-c
        if d<1:continue
        for gaps in range(256):
            masks=[]
            bits=gaps
            for n in (a,b,c,d):
                v=1
                for _ in range(n-1):
                    v=(v<<(1+(bits&1)))|1
                    bits>>=1
                masks.append(v)
            require(bits==0,'bad split')
            if not any(x&(x<<1) for x in masks):continue
            if sum((x^(x<<1)^(x<<2)).bit_count() for x in masks)>24:continue
            allset.add(tuple(sorted(masks)))
    return allset
def inventory():
    digest=hashlib.sha256((root/'k4.in').read_bytes()).hexdigest()
    require(digest=='0756d91de581b1d7a33f32c21c8676995f2a1381afe70acd32cff6db494b3751','profile ordering or contents changed')
    reference=expected();rows={};labels=set()
    for row in (root/'k4.in').read_text().splitlines():
        i,n,q,xy,*m=map(int,row.split())
        v=tuple(sorted(m))
        require(i not in rows and v not in labels,'duplicate input')
        require(n==4 and (q,xy)==describe(m),f'bad profile {i}')
        rows[i]=(n,q,xy);labels.add(v)
    require(len(rows)==2776 and labels==reference,'incomplete input')
    return rows
def audit(folder):
    specs=inventory();recorded=set();done=set();elapsed=0;nodes=0;errors=[];opens=[];exceeded=[]
    per=[]
    for j in range(3):
        expected_ids=list(specs)[j::3];batch=folder/f'part{j}.log'
        err=folder/f'part{j}.err'
        if err.exists() and err.stat().st_size:errors.append(str(err))
        if not batch.exists():errors.append(str(batch));continue
        cpu=0
        for num,line in enumerate(batch.read_text().splitlines()):
            vals=line.split()
            try:
                require(len(vals)==19,'field count')
                cost=float(vals[10]);require(math.isfinite(cost) and cost>=0,'bad CPU')
                head=list(map(int,vals[:10]+vals[11:]))
                i,n,q,r,v,checks,term,last,o,ended,tries,hits,cut0,cut1,cut2,cut3,probes,found=head
                require(min(head)>=0 and v>0 and ended==int(v<LIMIT),'bad counters')
                require(found<=probes and o<=1,'bad stats')
                require(i==expected_ids[num] and i not in recorded and (n,q,r)==specs[i],'wrong profile or order')
                recorded.add(i);nodes+=v;cpu+=cost
                if o:opens.append(i)
                if not ended:exceeded.append(i)
                if not o and ended:done.add(i)
            except Exception as e:
                errors.append(f'{j}/{num+1}: {e}')
        elapsed+=cpu;per.append(round(cpu,3))
    missing=sorted(set(specs)-recorded)
    unfinished=sorted(set(specs)-done)
    out=dict(total=len(specs),records=len(recorded),closed=len(done),nodes=nodes,cpu=round(elapsed,3),per=per,
             opened=opens,limit=exceeded,errors=errors,missing=missing,unfinished=unfinished,complete=not unfinished and not errors)
    return out
if __name__=='__main__':
    out=audit(Path(sys.argv[1]) if len(sys.argv)>1 else root/'full')
    if '--json' in sys.argv:print(json.dumps(out))
    else:
        for k,v in out.items():print(k,(str(len(v))+' entries '+str(v[:8]) if isinstance(v,list) and len(v)>8 else v))
    sys.exit(0 if out['complete'] else 1)
