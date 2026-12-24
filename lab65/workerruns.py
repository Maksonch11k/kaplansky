"""Verify every timed row using only the supplied JSON, including cold-start overhead."""
from pathlib import Path
import json
base=Path(__file__).resolve().parent
stars=json.loads((base/'data/stars.json').read_text())
assert len(stars)==256
def read(tag,build):
    arr=[json.loads(line)for line in (base/'runtime'/(tag+'-'+build+'.log')).read_text().splitlines()]
    meta,=[x for x in arr if x.get('total')]
    batches=[x for x in arr if 'rows' in x]
    assert len(batches)==12 and meta['guard'] and meta['ms']==240 and meta['joint']=='1'
    assert meta['initialBank']==261270 and meta['closures']==str(int(build=='joint')) and meta['mining']==str(2*int(build=='joint'))
    indexed={}
    for b in batches:
        assert b['archive']==383271 and b['commits']>0 and not b['unfinished']
        assert b['packets']==b['tests']==len(b['rows'])
        for q in b['rows']:
            j=q['j'];t=stars[j]
            assert j not in indexed and q['i']==t['i'] and b['id']==str(j//64)+'-'+str(t['n'])+'x'+str(t['m'])
            assert q['done'] and not q.get('remaining') and not q['jointStopped']
            assert q['calls']==q['tests']==1 and q['from']==q['until']==None
            indexed[j]=(q['byJoint'],q['jointNodes'],q['jointProbes'])
    assert sorted(indexed)==list(range(256))
    return meta,indexed
a,b,c,d=[read(t,k)for t in ('stars30','rev30')for k in ('A','joint')]
assert len({r[0]['folder']for r in (a,b,c,d)})==4
assert len({r[0]['suite']for r in (a,b,c,d)})==1
assert a[1]==c[1] and b[1]==d[1]
for x in (a,b):print('joint, nodes, probes',*[sum(z) for z in zip(*x[1].values())])
assert all(a[1][k][0]==b[1][k][0] and (not a[1][k][0] or all(a[1][k][j]>b[1][k][j] for j in (1,2))) for k in a[1])
for stat in ('elapsed','cpu','opened'):
    x,y,z,q=[r[0][stat]/1000 for r in (a,b,c,d)]
    print(stat,'AB %.3f %.3f  BA %.3f %.3f  sums %.3f %.3f  ratio %.4f'%(x,y,q,z,x+z,y+q,(x+z)/(y+q)))

