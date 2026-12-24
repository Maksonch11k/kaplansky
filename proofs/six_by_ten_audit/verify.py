"""Independent audit of Fast5 Direct. Python 3.10+, g++ 11+, no packages or network."""
from pathlib import Path, PurePosixPath
from tempfile import TemporaryDirectory
import argparse, collections, hashlib, json, os, posixpath, subprocess, sys, zipfile

HERE = Path(__file__).resolve().parent
SNAPSHOT = 'Fast5_6x10_20261213.zip'
ORIGINAL = '59e2f71ec30d370ac9c48ac7082a497aa5e75076b1127d18836ae759dc6090fd'
DIGESTS = {
    3: 'e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855',
    4: '0b313139036b88a1d45cd217b733c1dce7f3f437f3d786d115bd1ed3c2c5f73e',
    5: 'efe43ce9889f23f9a037d3501a34acb6d98cc55e580cf01ef11c26752f9c5f86'}
TRACE = '53c222a29210dfa8668d9b78a5d14a52caf1bc89f473db5d70b4b85efa0cc322'
def require(ok, why):
    if not ok:
        raise ValueError(why)
def digest(b):
    return hashlib.sha256(b).hexdigest()
def normalized(p):
    return digest(p.read_bytes().replace(b'\r\n',b'\n'))
def parse(data):
    def pairs(v):
        require(len(v)==len(dict(v)),'duplicate key')
        return dict(v)
    def invalid(x):
        raise ValueError(x)
    return json.loads(data,object_pairs_hook=pairs,parse_constant=invalid)
def validate_slot(r,code,k,i,binary):
    require((r['code'],r['parts'],r['index'],r['binary'])==(code,k,i,binary),code+' slot metadata')
    require(type(r['steps'])==int and r['steps']>=0 and r['cursor'] is None and r['pending']==[],code+' incomplete')
    h=r['hist']
    require(len(h)==30 and all(type(v)==int and v>=0 for v in h) and h[:6]==[0]*6 and h[-1]==0,code+' histogram')
    require(sum(h)<=r['steps'],code+' more successes than probes')
def inventory(d):
    zpath=HERE/SNAPSHOT
    require(digest(zpath.read_bytes())==ORIGINAL,'wrong evidence bundle')
    with zipfile.ZipFile(zpath) as z:
        names=z.namelist()
        require(len(names)==len(set(names)),'duplicate path')
        entries=[line.split('  ',1) for line in z.read('SHA256SUMS').decode('utf8').splitlines()]
        require(len(entries)==len(names)-1 and {s for _,s in entries}==set(names)-{'SHA256SUMS'},'inventory')
        src=d/'fast5'
        src.mkdir()
        for h,s in entries:
            b=z.read(s)
            require(digest(b)==h,s)
            p=PurePosixPath(s)
            if p.parent==PurePosixPath('fast5') and p.suffix in {'.hpp','.cpp'}:
                (src/p.name).write_bytes(b)
        meta=parse(z.read('first_pass.json'))
        raw=z.read('fast5/work/plan.json')
        require(digest(raw)==meta['plan_sha256'],'plan pin')
        plan=parse(raw)
        require(plan['joint'] is False and plan['machines']==1 and len(plan['sources'])==42,'not Direct')
        for s,h in plan['sources'].items():
            b=z.read(posixpath.normpath('fast5/'+s))
            require(digest(b.replace(b'\r\n',b'\n'))==h,s)
        roots=sorted(plan['tasks'])
        require(len(roots)==784,'root count')
        (d/'roots.txt').write_text('\n'.join(roots)+'\n',encoding='ascii')
        slots=set()
        records=[]
        groups=collections.Counter()
        probes=collections.Counter()
        hist={e:[0]*30 for e in range(8,13)}
        for s in roots:
            task=plan['tasks'][s]
            e,k=task['e'],task['parts']
            pieces=s.split('.')
            require(len(pieces)==(5 if e<=9 else 4) and all(len(a)==i+1 and set(a)<=set('0123') for i,a in enumerate(pieces)),s)
            require(e==sum(map(int,''.join(pieces[:4]))) and 0<k<=32768,s)
            mode='six' if e<10 else 'five'
            binary=meta['engines'][mode+'_part.exe']['campaign_digest']
            for i in range(k):
                name=f'fast5/work/{s}/n{k}/{i}.json'
                r=parse(z.read(name))
                validate_slot(r,s,k,i,binary)
                slots.add(name)
                records.append(r)
                groups[e]+=1
                probes[e]+=r['steps']
                for j,v in enumerate(r['hist']):
                    hist[e][j]+=v
        require(slots=={s for s in names if s.startswith('fast5/work/') and s not in {'fast5/work/plan.json','fast5/work/dashboard.log'}},'wrong slot set')
        require(len(slots)==13828 and sum(probes.values())==18303664547,'totals')
        for e,h in hist.items():
            t=meta['tiers'][str(e)]
            require((groups[e],probes[e],h)==(t['parts'],t['steps'],t['hist']),'tier '+str(e))
        require(sum(h[25] for h in hist.values())==80,'prefix count')
        r=records[0]
        for patch in [{'cursor':'1.2'},{'pending':[1]},{'hist':r['hist'][:-1]+[1]},{'index':-1}]:
            try:
                validate_slot(r|patch,r['code'],r['parts'],r['index'],r['binary'])
            except ValueError:
                continue
            raise ValueError('failed malformed-slot regression')
        print('Evidence OK: 784 roots, 13828 slots, 18303664547 probes, no pending cases. 4 fault tests passed.',flush=True)
        return src,records
def compile_one(name,d,src):
    path=d/(name+('.exe' if os.name=='nt' else ''))
    cmd=[os.environ.get('CXX','g++'),'-O3','-std=c++17','-march=native',str(HERE/(name+'.cpp')),'-o',str(path)]
    if name in {'extensions','trie_check','controls'}:cmd.extend(['-I',str(src)])
    if os.name=='nt':cmd.append('-Wl,--stack,67108864')
    subprocess.run(cmd,cwd=d,check=True)
    return str(path)
def run(d,args):
    print('Running',Path(args[0]).name,*args[1:],flush=True)
    subprocess.run(args,cwd=d,check=True)
def screens(exe,d,from_cache):
    roots=(d/'roots.txt').read_text('ascii').splitlines()
    def read_run(filename,args):
        reference=(HERE/filename).read_text('ascii').splitlines()
        if from_cache:
            return reference
        ret=subprocess.run([exe,*args],cwd=d,check=True,text=True,capture_output=True)
        require(ret.stdout.splitlines()==reference,'different computation '+filename)
        return reference
    if not from_cache:
        print('Recomputing the alternative structural lists and the core screens.',flush=True)
    data=read_run('structures.log',['--graphs','roots.txt'])
    require(data[-1]=='checked=784' and [r.split()[1] for r in data[:-1]]==roots,'structural inventory')
    require(all(r.split()[0]=='STRUCTURE' and 0<int(r.split()[3])<=int(r.split()[2]) for r in data[:-1]),'bad graphs')
    outcome={}
    def pass_once(names,limit,log):
        (d/'list.txt').write_text('\n'.join(names)+'\n',encoding='ascii')
        raw=read_run(log,['--screen','list.txt',str(limit)])
        require(len(raw)==len(names)+1 and [r.split()[1] for r in raw[:-1]]==names,log+' coverage')
        counts=collections.Counter()
        for row in raw[:-1]:
            status,code,probes=row.split()
            require(status in {'CLOSED','SURVIVOR','LIMIT'} and 0<int(probes)<=limit,'invalid core result')
            if status=='LIMIT':
                require(int(probes)==limit,'unexpected stopping point')
            outcome[code]=status
            counts[status]+=1
        require(raw[-1]==f"checked={len(names)} closed={counts['CLOSED']} limit={counts['LIMIT']} needs_tail={counts['SURVIVOR']}",log+' summary')
        return [s for s in names if outcome[s]=='LIMIT']
    names=pass_once(roots,24000,'prescan.log')
    names=pass_once(names,250000,'supplement.log')
    for split in (0,1):
        pass_once(names[split::2],1200000,f'third{split}.log')
    pending=[s for s in roots if outcome[s]=='LIMIT']
    for split in (0,1,2):
        pass_once(pending[split::3],10000000000,f'end{split}.log')
    require(outcome['3.30.030.0030']=='SURVIVOR','deep type counted twice')
    print(('Saved' if from_cache else 'Recomputed'),'core outcomes:',dict(collections.Counter(outcome.values())),flush=True)
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--cached',action='store_true',help='Use saved dense residuals and skip comparing Fast5 graph implementations')
    parser.add_argument('--trace',action='store_true',help='Recover all 80 prefixes again from six instrumented shards')
    parser.add_argument('--jobs',type=int,default=1,help='Number of trace workers, 1..6')
    opt=parser.parse_args()
    require(1<=opt.jobs<=6,'jobs')
    with TemporaryDirectory() as td:
        d=Path(td)
        src,records=inventory(d)
        graph=compile_one('graph_check',d,src)
        run(d,[graph,'roots.txt'])
        keys=(d/'roots.txt').read_text('ascii').splitlines()
        keys.remove('3.30.030.0030')
        (d/'missing.txt').write_text('\n'.join(keys)+'\n',encoding='ascii')
        r=subprocess.run([graph,'missing.txt','12'],cwd=d,text=True,capture_output=True)
        require(r.returncode==1 and 'uncovered graph 3.30.030.0030' in r.stderr,'missing-root test')
        print('Detected missing E=12 graph in a deliberately incomplete plan.',flush=True)
        run(d,[compile_one('cycle_space',d,src)])
        run(d,[sys.executable,'-I','-B',str(HERE/'quotients.py')])
        run(d,[compile_one('controls',d,src)])
        deep=compile_one('deep',d,src)
        result=subprocess.run([deep],check=True,cwd=d,capture_output=True,text=True)
        print(result.stdout,end='',flush=True)
        subprocess.run([sys.executable,'-I','-B',str(HERE/'periods.py')],cwd=d,input=result.stdout,text=True,check=True)
        screens(deep,d,opt.cached)
        if not opt.cached:
            cut=compile_one('cuts',d,src)
        for k in (3,4,5):
            f=d/f'residual{k}.txt'
            if opt.cached:
                f.write_bytes((HERE/f.name).read_bytes())
            else:
                run(d,[cut,str(k)])
            require(normalized(f)==DIGESTS[k],f.name)
        run(d,[compile_one('join_check',d,src)])
        cases=d/'cases26.txt'
        if opt.trace:
            sys.path.insert(0,str(HERE))
            from trace26 import extract
            extract(src,records,cases,opt.jobs)
        else:
            cases.write_bytes((HERE/cases.name).read_bytes())
        require(normalized(cases)==TRACE,'trace pin')
        run(d,[compile_one('finish26',d,src),cases.name])
        if not opt.cached:
            run(d,[compile_one('extensions',d,src),'roots.txt'])
            run(d,[compile_one('trie_check',d,src),'roots.txt'])
        print('PASS.', ('Used saved cut frontiers and screens. Extensions and trie not repeated.' if opt.cached else 'Recomputed cuts, extensions and trie.'),('Regenerated six traces.' if opt.trace else 'Used saved traces.'),flush=True)
        print('This does not certify every intermediate group rejection in the full 18.3 billion probe run.')
if __name__=='__main__':
    main()
