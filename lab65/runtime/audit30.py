"""Audit complete comparisons only. No databases, no solver imports."""
import hashlib,json,pathlib
from collections import Counter
p=pathlib.Path
def digest(file):return hashlib.sha256(p(file).read_bytes()).hexdigest()
def compare_sources(name):
 old=p(name)
 new=p(name+'30')
 files=lambda d:sorted(x.relative_to(d) for x in d.rglob('*') if x.is_file())
 assert files(old)==files(new)
 for f in files(old):
  if str(f)=='worker.cjs':
   body=(old/f).read_bytes()
   assert body.count(b'start+10000')==1
   assert body.replace(b'start+10000',b'start+30000')==(new/f).read_bytes()
  else:assert digest(old/f)==digest(new/f),f
 return digest(new/'native/kap.node')
def load(label,build,series='stars30'):
 raw=[json.loads(line) for line in open(series+'-'+label+'.log')]
 rows=[r for r in raw if 'rows' in r]
 total,=[r for r in raw if r.get('total')]
 assert len(rows)==12 and len(raw)==25 and all(r['copy']==build and r['mode']=='online' and r['phase']=='stream' for r in raw)
 assert total['guard'] and total['ms']==240 and total['joint']=='1' and total['initialBank']==261270
 assert [total['closures'],total['mining']]==(['0','0'] if label=='A' else ['1','2'])
 assert all(r['archive']==383271 and r['commits']>0 and not r['unfinished'] for r in rows)
 assert all(r['tests']==r['packets']==len(r['rows']) for r in rows)
 assert all(not x['jointStopped'] and x['calls']==1 and x['tests']==1 and x['done'] and not x.get('remaining') and x['from']==x['until']==None for r in rows for x in r['rows'])
 mapped={x['j']:(r['id'],x) for r in rows for x in r['rows']}
 assert len(mapped)==sum(len(r['rows']) for r in rows)==256 and sorted(mapped)==list(range(256))
 for j,input in enumerate(stars):
  group,x=mapped[j]
  assert x['i']==input['i'] and group==str(j//64)+'-'+str(input['n'])+'x'+str(input['m'])
 print(build,'all 256 done. total wall,CPU,RSS MiB',round(total['elapsed']/1000,3),round(total['cpu']/1000,3),round(total['peakKiB']/1024,1))
 print('costs by block (wall seconds)',[round(sum(r['wall'] for r in rows if int(r['id'].split('-')[0])==block)/1000,3) for block in range(4)])
 for j in (240,247):
  x=mapped[j][1];print(j,x['i'],x['jointNodes'],x['jointProbes'],round(x['wall'],2))
 return total,rows,mapped
stars=json.load(open('inputs/stars.json'))
assert digest('inputs/stars.json')=='2c694a48647d6b59a045adbbf95ad61d357b466e0d86fa2f39fbbb0427337d53' and len(stars)==256
validation={}
for line in open('stars30.validation'):
 label,count,suite,build=line.split()
 assert count=='256'
 validation[label]=(suite,build)
for label in ('vA','joint'):
 assert validation[label]==validation[label+'30'] and compare_sources(label)==validation[label][1]
assert digest('vA30/worker.cjs')==digest('joint30/worker.cjs')
a,x,m=load('A','vA30')
b,y,n=load('joint','joint30')
assert (a['suite'],a['initialBank'])==(b['suite'],b['initialBank'])
assert [(g['id'],[r['j'] for r in g['rows']]) for g in x]==[(g['id'],[r['j'] for r in g['rows']]) for g in y]
for field in ('elapsed','cpu','peakKiB'): print('ratio all-in 6.4/prototype',field,round(a[field]/b[field],4))
for field in ('wall','cpu','workCPU'):
 print('ratio sum groups 6.4/prototype',field,round(sum(g[field] for g in x)/sum(g[field] for g in y),4))
for key in ('byJoint','jointNodes','jointProbes'):
 print(key,'change by star',Counter('less' if n[j][1][key]<m[j][1][key] else 'more' if n[j][1][key]>m[j][1][key] else 'same' for j in m))
