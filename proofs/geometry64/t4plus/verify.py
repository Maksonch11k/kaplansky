from pathlib import Path
from itertools import permutations
import sys
if not __debug__:raise RuntimeError("Enable assertions")
roots={28894:'010203142434152535',29327:'010212031434253545',31307:'010212132304340535',32530:'010212031304240535'}
records=[list(map(int,l.split('|')[0].split()))for l in Path('regular.txt').open()]
def count(a):return max(sum((x&y).bit_count()for i,y in enumerate(a)if x>>(11-i)&1)//2 for x in a)
required={i for i,a in enumerate(records) if count(a)>=4}
assert len(required)==7574
chosen={}
for line in open('selection.txt'):
    i,r,e,*p=map(int,line.split())
    assert r in roots and sorted(p)==list(range(12)) and i not in chosen
    a=records[i]
    assert sum(a[x]>>(11-y)&1 for x in p[:6]for y in p[:6])==2*e
    chosen[i]=(r,e,p)
assert required==set(chosen)
omit=[i for i,(_,e,_) in chosen.items()if e==15]
assert len(omit)==1
print("Disconnected",omit)
prefix="narrow-" if "narrow" in sys.argv else ""
for r,s in roots.items():
    if len(sys.argv)>1 and sys.argv[1].isdigit() and r!=int(sys.argv[1]):continue
    core=list(zip(map(int,s[::2]),map(int,s[1::2])))
    aut=[p for p in permutations(range(6)) if all(tuple(sorted((p[i],p[j])))in core for i,j in core)]
    need={(i,bytes(p[j]for j in g))for i,(t,e,p) in chosen.items()if t==r and e!=15 for g in aut}
    maps=iter(open(f"{prefix}{r}.map"))
    item=next(maps,None)
    total=len(need)
    levels=[set()for _ in range(7)]
    for j,line in enumerate(open(f"{prefix}{r}.txt")):
        raw=list(map(int,line.split()))
        assert len(raw)==42
        path=core+list(zip(raw[::2],raw[1::2]))
        assert len(set(path))==30
        width=1
        for x,y in path:
            assert 0<=x<y<=width
            width=max(width,y+1)
        for k,f in enumerate(levels,1):f.add(bytes(raw[:2*k]))
        used=False
        while item is not None:
            ix,num,w=item.split()
            if int(ix)!=j:break
            num=int(num);p=bytes(ord(x)-97 for x in w)
            assert sorted(p)==list(range(12))
            need.remove((num,p[:6]))
            a=records[num]
            assert all(a[p[x]]>>(11-p[y])&1 for x,y in path)
            used=True;item=next(maps,None)
        assert used
    assert item is None and not need
    print(r,total,j+1,list(map(len,levels)),flush=True)
