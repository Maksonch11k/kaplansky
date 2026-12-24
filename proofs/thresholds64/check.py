"""Integrity checks for the completed runs. --repeat runs an independent fresh search."""
import argparse, json, os, subprocess, tempfile
from pathlib import Path
assert __debug__
os.chdir(Path(__file__).resolve().parent)
all_sizes = [(3,m) for m in range(4,37,2)] + [(4,14),(4,15)]
def check(x,n,m,squares=False):
    lengths = [3,6,10,14,22,30,46]
    expected = 6 if n==4 else sum(m>=z for z in lengths)-(m>=6 and not squares)
    assert (x['n'],x['m'])==(n,m) and x['status']=='excluded'
    assert x['templates']==x['closed']==expected and x['open']==0
    assert x['paused'] is False and x['checks']>0 and x['pairs']>=0
    if 'workers' in x:
        w=x['workers']
        assert len(x['jobs'])==w and sum(x['jobs'])==x['finished']==x['issued']
        assert x['peakQueue']<=4*w
    return x['checks']
def load(path):return json.loads(Path(path).read_text())
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--repeat',action='store_true')
    parser.add_argument('--workers',type=int,default=3,choices=range(1,33))
    parser.add_argument('--only',type=int,help='only re-run this width')
    o=parser.parse_args()
    count=sum(check(load(f'full/{n}-{m}.json'),n,m) for n,m in all_sizes)
    sq=list(Path('squares').glob('inc-*.json'))
    for f in sq:check(load(f),3,int(f.stem[4:]),True)
    print(len(all_sizes),'sizes,',count,'checks,',len(sq),'additional runs with squares')
    if not o.repeat:return
    sel=[(n,m) for n,m in all_sizes if o.only is None or m==o.only]
    if not sel:parser.error('no such width')
    with tempfile.TemporaryDirectory() as d:
        exe=d+'/search'
        subprocess.run(['g++','-std=c++17','-O3','-DNDEBUG','-DCYCLES64_WITH_PENTAGONS','-pthread','-I../../native','../../cycles/cycles.cpp','-o',exe],check=True)
        for n,m in sel:
            mode='--full' if o.workers==1 else '--parallel'
            r=subprocess.check_output([exe,mode,str(n),str(m),str(o.workers if o.workers>1 else 0)])
            check(json.loads(r),n,m)
            print(r.decode().strip(),flush=True)
if __name__=='__main__':main()
