import json,itertools,sys
from pathlib import Path
def img(g,p):return {tuple(sorted((p[i],p[j]))) for i,j in g}
def decode(a):return {(i,j)for j in range(12)for i in range(j) if a[i]>>(11-j)&1}
cat=[list(map(int,l.split('|')[0].split()))for l in open('regular.txt')]
def count(a):return max(sum((x&y).bit_count()for i,y in enumerate(a)if x>>(11-i)&1)//2 for x in a)
want={i for i,a in enumerate(cat) if count(a)==3}
variant=sys.argv[1] if len(sys.argv)>1 else 'fixed259'
fixed=json.load(open(variant+'.json'))
seeds={g['original']:g for g in json.load(open('tree259.json'))}
assert len(want)==259 and set(seeds)==want
for n,g in seeds.items():
    assert sorted(g['vertices'])==list(range(12))
    assert img(g['edges'],g['vertices'])==decode(cat[n])
for z in (28894,29327):
    core={(i,j)for j in range(6)for i in range(j) if z>>(j*(j-1)//2+i)&1}
    aut=[p for p in itertools.permutations(range(6)) if img(core,p)==core]
    assert len(aut)==(72 if z==28894 else 12)
    need={(i,p)for i in want if seeds[i]['root']==z for p in aut}
    ix=[0,4,1,2,3,5,6,7,8,9,10,11] if z==28894 else list(range(12))
    assert ''.join(str(a)+str(b) for a,b in sorted(img(core,ix),key=lambda x:x[::-1]))==('010203142434152535' if z==28894 else '010212031434253545')
    rows=[]
    for g in fixed:
        if g['root']!=z:continue
        es=g['edges']
        assert len(es)==30 and set(map(tuple,es[:9]))==core
        for w in g['maps']:
            i=w['original'];p=tuple(w['perm'])
            need.remove((i,p))
            assert sorted(w['tail'])==list(range(6,12))
            q=p+tuple(6+w['tail'].index(j)for j in range(6,12))
            assert set(map(tuple,es))==img(seeds[i]['edges'],q)
        width=6;seq=[]
        for i,j in es[9:]:
            a,b=sorted((ix[i],ix[j]))
            assert 0<=a<b<=width
            width=max(width,b+1);seq.extend((a,b))
        rows.append(' '.join(map(str,seq)))
    assert not need
    prefix='t259' if variant=='fixed259' else variant
    content='\n'.join(sorted(rows))+'\n'
    file=Path(f"{prefix}-{z}.txt")
    if file.exists():assert file.read_text()==content
    else:file.write_text(content)
    print(z,len(rows),'verified')
