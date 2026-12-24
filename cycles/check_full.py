"""CLI boundary tests. No production files or databases are touched."""
import os,subprocess as sp,sys,json
from pathlib import Path
prog=Path(sys.argv[1]) if len(sys.argv)>1 else Path(os.environ.get('TINY_TMP','/tmp/k64-piv/four'))/'full'
def run(n,m,c,code):
    p=sp.run([prog,'--full',str(n),str(m),str(c)],capture_output=True,text=True)
    assert p.returncode==code,(n,m,c,p.stdout,p.stderr)
    r=json.loads(p.stdout)
    assert r['status']==('excluded' if code==0 else 'unknown')
    if code in [0,3]:
        assert (r['n'],r['m'])==(n,m) and not r['open']
        assert r['paused']==(code==3)
        assert (r['closed']==r['templates']>0)==(code==0)
        if c: assert r['checks']<=c
    return r
for a in [(3,43,0),(3,2,0),(3,23,0),(3,44,0),(4,13,0),(4,16,0),(5,12,0),(4,15,-1),(3,'26x',1),(3,26,2**64)]:
    run(*a,2)
for n,m in [(3,22),(3,42),(4,14),(4,15)]:
    for c in [1,7,8,20]:run(n,m,c,3)
for m in [4,8,12,16,20,22]:
    full=run(3,m,0,0)
    print(m,full)
    size=full['checks']
    assert run(3,m,size-1,3)['checks']==size-1
    assert run(3,m,size,0)['checks']==size
# Enumerate the threshold table independently, including K_3,3,
# Heawood and Tutte-Coxeter boundary sizes (6,14,30).
for m in range(4,43,2):
    sizes=[3,6,10,14,22,30]
    count=sum(m>=x for x in sizes) - int(6<=m<=40) - int(m==22)
    for n,total in [(3,count)]+([(4,6)] if m==14 else []):
        assert run(n,m,1,3)['templates']==total,(n,m,total)
for m in [14,16,18,20,22]:
    base=run(3,m,0,0)
    for w in [2,3,4]:
        p=sp.run([prog,'--parallel','3',str(m),str(w)],capture_output=True,text=True,check=True)
        a=json.loads(p.stdout)
        for k in ['n','m','status','checks','open','templates','closed','paused','pairs']:
            assert a[k]==base[k],(m,k,a,base)
        assert a['issued']==a['finished']==sum(a['jobs']) and len(a['jobs'])==a['workers']==w
        assert a['peakQueue']<=4*w
print('Moore bounds and serial/parallel results OK')
