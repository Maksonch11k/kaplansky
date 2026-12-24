from pathlib import Path
import itertools,json
data=json.loads(Path('fixed.json').read_text())
seeds={r['original']:r for r in json.loads(Path('tree16.json').read_text()) if r['original']!=0}
assert len(seeds)==15
for z in [28894,29327]:
 G=[r for r in data if r['root']==z]
 seed={tuple(edge) for edge in G[0]['edges'][:9]}
 auto={p for p in itertools.permutations(range(6)) if all(tuple(sorted([p[i],p[j]])) in seed for i,j in seed)}
 assert len(auto)==(72 if z==28894 else 12)
 need={(i,p) for i in seeds if seeds[i]['root']==z for p in auto}
 ix=[0,4,1,2,3,5,6,7,8,9,10,11] if z==28894 else list(range(12))
 root={tuple(sorted((ix[i],ix[j]))) for i,j in seed}
 expected='010203142434152535' if z==28894 else '010212031434253545'
 assert ''.join(str(a)+str(b) for a,b in sorted(root,key=lambda x:x[::-1]))==expected
 rows=[]
 for row in G:
  edges={tuple(sorted(e)) for e in row['edges']}
  assert len(edges)==30 and {tuple(e) for e in row['edges'][:9]}==seed
  for w in row['maps']:
   i=w['original'];perm=tuple(w['perm'])
   need.remove((i,perm))
   assert sorted(w['tail'])==list(range(6,12))
   p=perm+tuple(6+w['tail'].index(j) for j in range(6,12))
   assert edges=={tuple(sorted([p[u],p[v]])) for u,v in seeds[i]['edges']}
  seq=[];maxVertex=5
  for u,v in row['edges'][9:]:
   assert u<v and 6<=v<=maxVertex+1
   maxVertex=max(maxVertex,v)
   seq.extend((ix[u],ix[v]))
  rows.append(' '.join(map(str,seq)))
 assert not need
 print('verified',z,len(rows))
 payload="\n".join(sorted(rows))+"\n"
 path=Path(str(z)+".txt")
 if path.is_file():assert payload==path.read_text()
 else:path.write_text(payload)
