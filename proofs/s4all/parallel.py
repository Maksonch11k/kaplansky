"""Independent partitioning of the finite ARC enumeration on Linux."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import tempfile,subprocess,shutil,os,sys
if not __debug__:raise SystemExit('Run without -O')
workers=int(sys.argv[1])if len(sys.argv)>1 else 3
if not 1<=workers<=16:raise ValueError('1 to 16 workers')
here=Path(__file__).resolve().parent
env=dict(os.environ)
env.pop('SEC',None)
subprocess.run(['sha256sum','--quiet','-c','frozen63.sha256'],cwd=here,check=True)
with tempfile.TemporaryDirectory()as root:
    d=Path(root)
    for name in ['job4.py','beta5.py','arc_inputs.sha256']:shutil.copyfile(here/name,d/name)
    subprocess.run(['g++','-std=c++17','-DCOLS=12','-DROWS=6','-O3','-Ifrozen63','arc.cpp','-o',str(d/'verify')],cwd=here,check=True)
    subprocess.run([sys.executable,'-B','job4.py'],cwd=d,check=True)
    subprocess.run(['sha256sum','--quiet','-c','arc_inputs.sha256'],cwd=d,check=True)
    lines=[x for k in range(8,2,-1) for x in (d/f'arc{k}').read_bytes().splitlines(keepends=True)]
    assert len(lines)==486942
    def solve(index):
        chunk=b''.join(lines[index::workers])
        out=subprocess.run([str(d/'verify')],cwd=d,input=chunk,env=env,check=True,stdout=subprocess.PIPE).stdout
        stats=out.decode().split()
        assert len(stats)==7 and stats[4:6]==['0','0']
        print(index,len(lines[index::workers]),*stats,flush=True)
        return list(map(int,stats[:6]))
    with ThreadPoolExecutor(workers)as pool:results=list(pool.map(solve,range(workers)))
    totals=list(map(sum,zip(*results)))
    expected=list(map(int,(here/'expected_arc').read_text().split()))
    # Equations can be reused across tasks in one process. Changing the
    # partition can change the number of cache hits and group probes.
    assert totals[0]==expected[0]==2432245 and totals[4:]==[0,0]
    # Calls also depend on how soon an earlier contradiction is found.
    assert all(x>0 for x in totals[1:4])
    print('Closed all placements',*totals)

