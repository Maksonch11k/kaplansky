"""Instrument the original programs to recover all accepted 26-edge prefixes.
The branch proof itself lives in finish26.cpp, which accepts only cell numbers.
"""
from pathlib import Path
import tempfile,json,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
def extract(src,records,path,jobs=1):
    with tempfile.TemporaryDirectory() as td:
        d=Path(td)
        for f in src.iterdir():
            if f.suffix not in {'.hpp','.cpp'}: continue
            data=f.read_bytes().replace(b'\r\n',b'\n')
            if f.name in ('route_five.cpp','trie.hpp'):
                old=b'if(!depth)++passed[h+1];'
                if data.count(old)!=1: raise ValueError(f.name)
                data=data.replace(old,old+br'''
                if(!depth && h==25){
                    cerr<<"CASE";
                    for(int t=0;t<=h;t++){
                        auto& a=edges[t];cerr<<" "<<6*a.i+a.p<<" "<<6*a.j+a.q;
                    }
                    cerr<<"\n";
                }
''')
            (d/f.name).write_bytes(data)
        exe=d/('extract.exe' if os.name=='nt' else 'extract')
        cmd=[os.environ.get("CXX","g++"),'-std=c++17','-DNDEBUG','-O3','-march=native','segment_five.cpp','-o',str(exe)]
        if os.name=='nt':cmd.append('-Wl,--stack,67108864')
        subprocess.run(cmd,cwd=d,check=True)
        def run(x):
            if len(x['code'])!=13: raise ValueError("unexpected six-core")
            c=[str(exe),x['code'],'0','-',str(x['parts']),str(x['index'])]
            r=subprocess.run(c,check=True,text=True,cwd=d,capture_output=True)
            out=r.stdout.split()
            if out[0]!='END' or int(out[1])!=x['steps'] or int(out[2]) or list(map(int,out[5:]))!=x['hist']:
                raise ValueError("replay "+x['code'])
            cases=[s[5:] for s in r.stderr.splitlines() if s.startswith('CASE ')]
            if len(cases)!=x['hist'][25]:raise ValueError("trace count")
            print("traced",x['code'],x['index'],x['steps'],len(cases),flush=True)
            return cases
        chosen=sorted((x for x in records if x['hist'][25]),key=lambda s:(-s['steps'],s['code'],s['index']))
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            cases=[line for batch in pool.map(run,chosen) for line in batch]
        if len(cases)!=80:raise ValueError("expected 80")
        path.write_text('\n'.join(cases)+'\n',encoding='ascii',newline='\n')
