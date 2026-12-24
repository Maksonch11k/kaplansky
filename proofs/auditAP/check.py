"""Direct orbit and prefix check independent of starts and pairs.py."""
from pathlib import Path
from itertools import product
from collections import Counter
import argparse,math
parser=argparse.ArgumentParser()
root=Path(__file__).resolve().parents[1]/"twoCenters"
parser.add_argument("jobs",type=Path,nargs="?",default=root/"jobs")
parser.add_argument("logs",type=Path,nargs="?",default=root)
parser.add_argument("--partial",action="store_true")
parser.add_argument("--actual",type=Path,default=root/"actual")
parser.add_argument("--results",type=Path,default=root/"results.log")
args=parser.parse_args()
if not __debug__:raise SystemExit("Assertions required")
A=["T","","t","x","y"]
edges=[(0,0),(0,3),(0,4),(1,2),(1,3),(1,4)]
def transform(seq,invert,exchange):
    perm=(2,1,0,3,4) if invert else tuple(range(5))
    if exchange:perm=perm[:3]+(4,3)
    result={(c^invert,perm[r]):perm[s] for (c,r),s in zip(edges,seq)}
    return tuple(result[e] for e in edges)
def orbit(seq):
    return min(transform(seq,t,u)for t,u in product((0,1),repeat=2))
def free(w):
    out=[]
    for a in w:
        if out and out[-1]==a.swapcase():out.pop()
        else:out.append(a)
    return "".join(out)
def anchor(seq):
    B=["","t"]
    for (c,r),s in zip(edges,seq):
        d=free(A[s].swapcase()+A[r]+B[c])
        if d in B or any(free(a+d) in ("","t")for a in A):return 0
        B.append(d)
    return 1
allowed=[set(range(5))-{r} for c,r in edges]
allowed[0].remove(1)
allowed[3].remove(1)
universe=set(product(*allowed))
catalog=Counter(map(orbit,universe))
assert len(universe)==2304 and len(catalog)==604
names={};expected=set()
for line in args.jobs.read_text().splitlines():
    nums=tuple(map(int,line.split()))
    assert len(nums)==8
    seq=nums[1:-1]
    assert seq in universe
    key=orbit(seq)
    assert key not in names
    names[key]=seq
    name=".".join(map(str,nums))
    expected.add(name)
assert set(names)==set(catalog)
for seq in universe:
    assert anchor(seq)==anchor(orbit(seq))
print("orbit sizes",Counter(catalog.values()),"active",Counter(anchor(seq) for seq in names))
logs=args.logs
actual=args.actual or (logs/"actual")
selected={}
if actual.is_file():
    keys=set()
    for line in actual.read_text().splitlines():
        nums=tuple(map(int,line.split()))
        assert len(nums)==14
        name=".".join(map(str,nums[:8]))
        seq=nums[8:]
        assert name in expected and name not in selected
        assert seq in universe and orbit(seq)==orbit(nums[1:7])
        assert nums[:7] not in keys
        keys.add(nums[:7])
        if nums[0]<51:assert seq==nums[1:7]
        selected[name]=seq
    print("verified orientations",len(selected),"changed",sum(tuple(map(int,name.split(".")))[1:7]!=seq for name,seq in selected.items()))
    if not args.partial:assert selected.keys()==expected
elif args.actual:raise FileNotFoundError(actual)
done={p.stem for p in logs.glob("*.ok")}
written={p.stem for p in logs.glob("[0-9]*.log")}
assert done<=written<=expected
if not done and not args.partial:done=written
records={}
if args.results:
    for line in args.results.read_text().splitlines():
        parts=line.split()
        assert len(parts)==23
        name=".".join(parts[:8])
        assert name in expected and name not in records
        records[name]=parts[8:]
    assert set(records)==expected
    if not done:done=set(records)
cpu=calls=0
for name in sorted(done):
    nums=tuple(map(int,name.split(".")))
    if actual.is_file():assert name in selected
    if name in written:
        record=(logs/(name+".log")).read_text().splitlines()
        assert len(record)==1
        fields=record[0].split()
        if records:
            assert fields[:9]+fields[10:]==records[name][:9]+records[name][10:]
    else:
        fields=records[name]
    assert len(fields)==15
    i,finished,activity,dfs,trials,work,probes,opens,shorts=map(int,fields[:9])
    count=list(map(int,fields[10:]))
    assert i==nums[0] and finished==1 and activity==anchor(selected.get(name,nums[1:-1]))
    assert not opens and not shorts and min([dfs,trials,work,probes]+count)>=0
    assert dfs==sum(count) and count[0]>=activity and bool(dfs)==bool(activity)
    calls+=dfs
    duration=float(fields[9])
    assert math.isfinite(duration) and duration>=0
    cpu+=duration
print("complete",len(done),"of",len(expected),"calls",calls,"CPU",round(cpu,2))
if not args.partial:assert done==expected
