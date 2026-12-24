from pathlib import Path
import shutil,subprocess,os
root=Path(__file__).resolve().parent
for n,suffix in [(62,'62_release'),(64,'64_lab')]:
    target=root/f'v{n}'
    source=Path(os.environ['V62']).resolve() if n==62 else root.parents[1]
    target.mkdir(exist_ok=True)
    for d in ['engine','native','transfer']:
        if not (target/d).exists():shutil.copytree(source/d,target/d)
    for f in [*source.glob('*.cjs'),source/'package.json']:
        if not (target/f.name).exists():shutil.copy2(f,target/f.name)
    src=target/'native/addon.cpp'
    s=src.read_text()
    def replace(a,b):
        global s
        assert s.count(a)==1,a
        s=s.replace(a,b)
    replace('    Value fn,exchange,self;','    Value fn,exchange,self;\n    long long callbackNs=0;')
    replace('        bool ok=!napi_call_function(env,self,fn,0,nullptr,&value)&&integer(env,value,code);','''        auto cb=std::chrono::steady_clock::now();
        bool ok=!napi_call_function(env,self,fn,0,nullptr,&value)&&integer(env,value,code);
        callbackNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-cb).count();''')
    replace('    Value argv[4],self=nullptr;\n    size_t argc=4;\n    Buffer param,root,exchange;', '    Value argv[5],self=nullptr;\n    size_t argc=5;\n    Buffer param,root,exchange;')
    replace('argc!=4||\n       !param.read','(argc!=4&&argc!=5)||\n       !param.read')
    replace('        Walk tree(c,host,conf,star);','''        const auto start=std::chrono::steady_clock::now();
        Walk tree(c,host,conf,star);
        const auto restored=std::chrono::steady_clock::now();
        const auto restoredCb=host.callbackNs;''')
    replace('        bool done=tree.run(out);','''        bool done=tree.run(out);
        const auto end=std::chrono::steady_clock::now();
        if(argc==5){
            Buffer elapsed;
            if(!elapsed.read(env,argv[4])||elapsed.size<4)return number(env,-1);
            elapsed.data[0]=std::chrono::duration_cast<std::chrono::microseconds>(restored-start).count();
            elapsed.data[1]=std::chrono::duration_cast<std::chrono::microseconds>(end-restored).count();
            elapsed.data[2]=restoredCb/1000;
            elapsed.data[3]=(host.callbackNs-restoredCb)/1000;
        }''')
    probe=target/'native/probe.cpp'
    probe.write_text('#include <chrono>\n'+s)
    subprocess.run(['nice','-n18','g++','-O3','-std=c++17','-DNDEBUG','-fPIC','-shared',str(probe),'-o',str(target/'native'/'kap.node')],check=True)
