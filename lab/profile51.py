"""Profile pre-5.1 expansion points on the active frozen intervals with g++."""
from pathlib import Path
import json,os,subprocess,tempfile
base=Path(__file__).resolve().parent
src=base.parent/'native'
addon=(src/'addon.cpp').read_text()
m=addon[:addon.index("// Minimal ABI")] + addon[addon.index("// Direct-mapped"):addon.index("void cleanup(")] + r'''
#include <iostream>
#include <stdexcept>
struct Host{
    int call(int,int,int,const int32_t* =nullptr,int=0){
        throw std::runtime_error("unexpected host call");
    }
};
static int expanded,fullTwo,partial,rankThree;
#include "walk.hpp"
int main(){
    auto ctx=std::make_unique<Context>();
    ctx->runner=std::make_unique<kap::Engine>();
    ctx->aliases=std::make_unique<kap::Aliases>();
    Host host;
    int id,n,m,d,s;
    while(std::cin>>id>>n>>m>>d>>s){
        std::vector<int32_t> root(4*n),out;
        const int flags=8+32+64+128+256+512+1024+4096+8192+65536+262144+524288+
            1048576+2097152+4194304+8388608+16777216+33554432+67108864+134217728+
            268435456+536870912+1073741824;
        std::vector<int32_t> config{n,m,30000,flags,0,d,s};
        for(auto& x:root)std::cin>>x;
        for(int k=0,v;k<d+s;k++){std::cin>>v;config.push_back(v);}
        expanded=fullTwo=partial=rankThree=0;
        Walk w(*ctx,host,config,root);
        if(w.run(out)||out[0]!=30000||out[8])return 1;
        std::cout<<id<<" "<<expanded<<" "<<fullTwo<<" "<<partial<<" "<<rankThree<<std::endl;
    }
}
'''
walk=(src/'walk.hpp').read_text()
hook='            if((flags&8192)&&'
assert walk.count(hook)==1
walk=walk.replace(hook,'''            if(descend){
                const auto &a=stack[depth-n-1];
                ++expanded;
                fullTwo+=a.active==m&&a.basis.r==2;
                partial+=a.active<m;
                rankThree+=a.basis.r==3;
            }
'''+hook)
rows=[]
for t in json.loads((base/'active.json').read_text()):
    a,b=t['start'],t['end']
    rows.append(' '.join(map(str,[t['i'],t['n'],t['m'],len(a),len(b),*sum(t['E'],[]),*a,*b])))
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    (folder/'walk.hpp').write_text(walk)
    (folder/'main.cpp').write_text(m)
    subprocess.run([os.environ.get('CXX','g++'),'-O3','-DNDEBUG','-std=c++17','-I',src,'main.cpp','-o','profile'],cwd=tmp,check=True)
    print('piece expanded full-rank2 partial rank3',flush=True)
    subprocess.run([folder/'profile'],cwd=tmp,input='\n'.join(rows)+'\n',text=True,check=True)
