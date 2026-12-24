"""Measure only the extra consequences in the same standalone native walk."""
from pathlib import Path
import tempfile
import subprocess
import json
import os

home = Path(__file__).resolve().parents[1]
src = home / "native"
addon = (src / "addon.cpp").read_text(encoding="utf-8")
main = addon[:addon.index("// Minimal ABI")] + addon[addon.index("// Direct-mapped"):addon.index("void cleanup(")] + r'''
#include <chrono>
#include <cassert>
#include <iostream>
#include <stdexcept>
struct Host {
    int call(int,int,int,const int32_t* =nullptr,int=0){
        throw std::runtime_error("unexpected host call");
    }
};
#include "walk.hpp"
int main(){
    using Clock=std::chrono::steady_clock;
    int round,extra,count;
    Host host;
    while(std::cin>>round>>extra>>count){
        bool on=extra!=0;
        kap::measure_extra=on;
        kap::measure_rows=kap::measure_calls=0;
        long long nodes=0,rules=0,micros=0;
        for(int j=0;j<count;++j){
            int n,m,d,s;
            std::cin>>n>>m>>d>>s;
            auto ctx=std::make_unique<Context>();
            ctx->runner=std::make_unique<kap::Engine>();
            ctx->aliases=std::make_unique<kap::Aliases>();
            std::vector<int32_t> root(4*n),out;
            constexpr int flags=2147483647-1-2-4-2048-32768;
            std::vector<int32_t> config{n,m,262144,flags,0,d,s};
            for(auto& x:root)std::cin>>x;
            for(int k=0,v;k<d+s;k++){std::cin>>v;config.push_back(v);}
            assert(std::cin);
            auto t=Clock::now();
            Walk walk(*ctx,host,config,root);
            bool done=walk.run(out);
            micros+=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t).count();
            assert(done&&!out.at(8)&&!out.at(15));
            nodes+=out.front();rules+=out.back();
        }
        assert(on==(rules>0));
        std::cout<<round<<" "<<on<<" "<<nodes<<" "<<rules<<" "<<kap::measure_calls<<" "<<kap::measure_rows<<" "<<micros<<std::endl;
    }
}
'''
cases = json.loads((home / "lab/live55.json").read_text(encoding="utf-8"))
rows = []
for i in range(3):
    for on in (i % 2, 1 - i % 2):
        rows.append(f'{i} {on} {len(cases)}')
        for t in cases:
            a,b = t['start'],t['end']
            rows.append(' '.join(map(str,[t['n'],t['m'],len(a),len(b),*sum(t['E'],[]),*a,*b])))
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    for header in src.glob("*.hpp"):
        data=header.read_bytes()
        if header.name=="tail_cosets.hpp":
            for old,new in [
                (b'namespace kap {', b'namespace kap { static bool measure_extra; static long long measure_rows,measure_calls;'),
                (b'total=overlaps(nr,total);', b'if(measure_extra)total=overlaps(nr,total);'),
                (b'n=0;\n        unit();', b'''struct Guard {
                    int &nn;
                    ~Guard(){ if constexpr(Enriched && Rank==2){++measure_calls;measure_rows+=nn;} }
                } guard{n};
                n=0;
                unit();''')]:
                data=data.replace(b'\r\n',b'\n')
                if data.count(old)!=1:
                    raise RuntimeError("Unexpected table implementation")
                data=data.replace(old,new)
        (folder/header.name).write_bytes(data)
    cpp=folder/'ablate.cpp'
    cpp.write_text(main,encoding='utf-8')
    exe=folder/('trial.exe' if os.name=='nt' else 'trial')
    opts=['-Wl,--stack,16777216'] if os.name=='nt' else []
    subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O3',*opts,cpp,'-o',exe],check=True)
    data=subprocess.run([exe],input='\n'.join(rows)+'\n',text=True,check=True,stdout=subprocess.PIPE)
    for line in data.stdout.splitlines():
        print(json.dumps(dict(zip(('round','on','nodes','rules','calls','rows','us'),map(int,line.split())))))
