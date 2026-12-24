from pathlib import Path
from itertools import permutations,islice
from collections import Counter
import sys
if not __debug__:raise SystemExit("Assertions required")
root=Path(__file__).resolve().parents[1]/'noCommon'/'logs'
def unpack(l):
    s=iter(map(int,l.split()))
    h,r,k,e,result=islice(s,5)
    assert r in [2,3] and 3<=k<=5 and e==2*k-2 and result in [0,3]
    edges=[tuple(islice(s,4))for _ in range(e)]
    marked=set()
    for i,j,x,y in edges:
        assert 0<=i<j<k and 0<=x<5 and 0<=y<5 and x!=y
        assert (i,x)not in marked and(j,y)not in marked
        marked|={(i,x),(j,y)}
    W=[]
    for d in s:
        assert 0<=d<32
        w=tuple(islice(s,d))
        assert len(w)==d and all(0<abs(a)<=r for a in w)
        W.append(w)
    A,B,R=W[:5],W[5:5+k],W[5+k:]
    assert len(set(A))==5 and len(set(B))==k
    assert {(),*((i,)for i in range(1,r+1))}<=set(A)
    assert len(R)<=16
    return h,r,k,edges,A,B,R
raw=list(map(unpack,(root/'double.raw').read_text().splitlines()))
reroot=list(map(unpack,(root/'reroot.raw').read_text().splitlines()))
cert=list(map(unpack,(root/'cert.raw').read_text().splitlines()))
assert len({u[0]for u in reroot})==len(reroot)
assert len({u[0]for u in cert})==len(cert)
status={int(p[0]):int(p[4])for l in (root/'reroot.log').read_text().splitlines()if(p:=l.split())}
assert set(status)==set(range(len(raw)))
assert {h for h,z in status.items()if z>=0}=={u[0]for u in reroot}
for h,r,k,edges,A,B,R in reroot:
    assert raw[h][2]==k
    assert any([(i,j,v[x],v[y])for i,j,x,y in raw[h][3]]==edges for v in permutations(range(5)))
for job in cert:
    h=job[0]
    assert job in reroot or job[1:]==raw[h][1:]
    assert job[2]>=4
special={967:(-1,2,1,2),997:(2,1,1,2),1010:(-1,3,1,3),1013:(-1,3,1,-3),1016:(-1,3,-1,-3)}
for h,r,k,edges,A,B,R in reroot:
    if h not in special:continue
    assert R==[special[h]]
    if h==997:assert (2,1)in A
    if h==1013:
        assert set(A)=={(),(1,),(2,),(3,),(2,-1)}
        assert set(B)=={(),(1,),(3,)}
print('Input transport verified',len(raw),len(reroot),len(cert),Counter(x[2] for x in reroot))

