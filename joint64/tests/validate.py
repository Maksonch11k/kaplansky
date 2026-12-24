"""Run with the compiled solver path. Print checked JSON records to stdout."""
from pathlib import Path
import subprocess,sys,json
root=Path(__file__).resolve().parent
def check(text,expected,argument='30000000'):
    p=subprocess.run([sys.argv[1],argument],input=text,text=True,capture_output=True)
    if p.returncode!=expected:
        raise ValueError((expected,p.returncode,p.stdout[-1000:],p.stderr[-1000:]))
    return [json.loads(l)for l in p.stdout.splitlines()]
def require(ok):
    if not ok: raise ValueError('unexpected or incomplete proof')
text=''.join((root/name).read_text()for name in ('all.in','blind.in'))
rows=text.splitlines()
require(len(rows)==20)
seen=set()
one=rows[0].split()
for line in ('','\n',' '.join(one[:-1]),rows[0]+' trailing',rows[0].replace('7 10 ','7 11 ',1)):
    check(line,2)
for i,x in [(3,'6'),(4,'-1'),(5,'3'),(6,'8'),(7,'0'),(8,'1'),(11,'1')]:
    p=one.copy();p[i]=x;check(' '.join(p),2)
for arg in ('0','-1','1x','99999999999'): check(rows[0],2,arg)
tiny=check(rows[0],1,'1')
require(len(tiny)==1 and not tiny[0]['excluded'] and tiny[0]['reason']=='budget')
outside=check('6 12 519 6 0 1 0 1 0 1 1 2 0 2 2 3 0 2 3 0 0 3 4 3 0 1 5 4',1)
require(len(outside)==1 and not outside[0]['excluded'] and outside[0]['reason']=='rank')
results=check(text,0)
require(len(results)==len(rows))
for line,r in zip(rows,results):
    n,m,i,d,*edges=map(int,line.split())
    key=n,m,i
    require(key not in seen and key==(r['n'],r['m'],r['i']))
    require(d==n and r['edges']==edges)
    require(r['excluded'] is True and r['reason']=='closed' and r['nodes']>0 and r['open']==0)
    seen.add(key)
    print(json.dumps(r,separators=(',',':')))
