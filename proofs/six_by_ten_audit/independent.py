"""Independent solver for the exact five- and six-column roots in the reference archive."""
import argparse, hashlib, json, os, subprocess, sys, tempfile, zipfile
from pathlib import Path
HERE=Path(__file__).resolve().parent
SOURCE=['deep.cpp','cuts.cpp','join_check.cpp','graph_check.cpp']
HASH='59e2f71ec30d370ac9c48ac7082a497aa5e75076b1127d18836ae759dc6090fd'
def need(ok,name):
    if not ok:
        raise ValueError(name)
def sha(b):
    return hashlib.sha256(b).hexdigest()
def main():
    parser=argparse.ArgumentParser()
    option=parser.add_mutually_exclusive_group(required=True)
    option.add_argument('--root',help='exact code in the original plan')
    option.add_argument('--all',action='store_true',help='run every root sequentially, potentially very long')
    option.add_argument('--graphs',action='store_true',help='construct complete structural extensions for every root')
    option.add_argument('--screen',type=int,metavar='N',help='screen each core for at most N assignments, stopping on first survivor')
    parser.add_argument('--output',type=Path,help='write per-root logs for full searches, skip compatible finished results')
    args=parser.parse_args()
    zip_path=HERE/'Fast5_6x10_20261213.zip'
    need(sha(zip_path.read_bytes())==HASH,'reference snapshot')
    with zipfile.ZipFile(zip_path) as z:
        tasks=json.loads(z.read('fast5/work/plan.json'))['tasks']
    need(len(tasks)==784,'plan')
    if args.root:
        need(args.root in tasks,'unknown root')
    if args.screen is not None:
        need(0<args.screen<2**63,'budget')
    key=sha((HASH+''.join(sha((HERE/s).read_bytes()) for s in SOURCE)).encode())
    with tempfile.TemporaryDirectory() as td:
        d=Path(td)
        exe=d/('alternative.exe' if os.name=='nt' else 'alternative')
        cmd=[os.environ.get('CXX','g++'),'-O3','-march=native','-std=c++17',str(HERE/'deep.cpp'),'-o',str(exe)]
        if os.name=='nt':cmd.append('-Wl,--stack,67108864')
        subprocess.run(cmd,cwd=d,check=True)
        if args.graphs or args.screen:
            inputs=d/'roots.txt'
            inputs.write_text('\n'.join(sorted(tasks))+'\n',encoding='ascii')
            flags=['--graphs',str(inputs)] if args.graphs else ['--screen',str(inputs),str(args.screen)]
            r=subprocess.run([str(exe),*flags],cwd=d,text=True,stdout=subprocess.PIPE,check=True)
            rows=r.stdout.splitlines()
            need(len(rows)==785 and rows[-1].startswith('checked=784'),'truncated screen')
            need([s.split()[1] for s in rows[:-1]]==sorted(tasks),'wrong roots')
            if args.graphs:
                need(all(s.startswith('STRUCTURE ') and 0<int(s.split()[3])<=int(s.split()[2]) for s in rows[:-1]),'empty graph')
            else:
                need(all(s.split()[0] in ('LIMIT','SURVIVOR','CLOSED') for s in rows[:-1]),'unknown result')
            print(r.stdout,end='')
            return
        roots=[args.root] if args.root else sorted(tasks,key=lambda s:(tasks[s]['seconds'],s))
        if args.all:
            need(args.output is not None,'supply --output PATH for checkpointing the long run')
        folder=None
        if args.output:
            folder=args.output/key
            folder.mkdir(parents=True,exist_ok=True)
        finished=0
        for code in roots:
            p=folder/(code+'.json') if folder else None
            if p and p.is_file():
                result=json.loads(p.read_bytes())
                need(result['key']==key and result['code']==code and result['status']=='closed'
                     and result['out'].endswith('ROOT CLOSED\n') and sha(result['out'].encode())==result['sha256'],'checkpoint '+code)
                finished+=1
                print('reused',code,flush=True)
                continue
            print('checking',code,flush=True)
            r=subprocess.run([str(exe),code],cwd=d,text=True,capture_output=True)
            print(r.stdout,flush=True)
            if r.stderr:print(r.stderr,file=sys.stderr,flush=True)
            if r.returncode not in (0,1):raise RuntimeError('solver error '+code)
            ok=r.returncode==0 and r.stdout.endswith('ROOT CLOSED\n') and not r.stderr
            if p:
                target=p if ok else p.with_suffix('.open.json')
                data={'code':code,'key':key,'status':'closed' if ok else 'open','out':r.stdout,
                      'sha256':sha(r.stdout.encode()),'diagnostics':r.stderr}
                tmp=target.with_suffix('.partial')
                tmp.write_text(json.dumps(data,indent=2),encoding='utf8')
                tmp.replace(target)
            if ok:finished+=1
        print('independently closed',finished,'of',len(roots))
        if finished!=len(roots):sys.exit(1)
if __name__=='__main__':
    main()
