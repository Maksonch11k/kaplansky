"""Cross-check every logged case against a fresh enumeration of t-blocks."""
import collections, sys
from pathlib import Path
assert __debug__
profiles=[list(map(int,l.split())) for l in open('small')]
assert len(profiles)==10822 and len(set(tuple(x[4:]) for x in profiles))==10822
totals=collections.Counter()
rows=[l.split() for l in open(sys.argv[1])]
rows.sort(key=lambda x:int(x[0]))
assert len(rows)==len(profiles)
for i,(row,p) in enumerate(zip(rows,profiles)):
    assert len(row)==17 and p[0]==i
    assert list(map(int,row[:4]))==p[:4],(p,row)
    assert row[8:10]==['0','1'] and int(row[4])>0,row
    totals.update(cases=1,visits=int(row[4]),trials=int(row[5]),last=int(row[6]))
print(dict(totals))
x=[list(map(int,l.split())) for l in open('unlinked.in')]
assert len(x)==1060 and len({l[0] for l in x})==84
for i,r,a,b,c,*e in x:
    assert sorted([a,b,c])==sorted(profiles[i][4:]) and r==profiles[i][3]
    assert len(e)==5*(24-2*r)
    assert len({(s,u,j) for s,u,j in zip(e[0::5],e[1::5],e[2::5])})==len(e)//5
    assert len(set(zip(e[3::5],e[4::5])))==len(e)//5
print('unlinked',len(x))
