"""Run native DFS with ASan and UBSan. No N-API and no silent host fallback."""
import json
import os
from pathlib import Path
import subprocess
import tempfile

home = Path(__file__).resolve().parents[2]
src = home / "native"
addon = (src / "addon.cpp").read_text()
cases = json.loads((home / "lab" / "deep-words.json").read_text())
main = addon[:addon.index("// Minimal ABI")] + addon[addon.index("// Direct-mapped"):addon.index("void cleanup(")] + r'''
#include <cassert>
#include <iostream>
#include <fstream>
#include <stdexcept>
struct Host {
    int call(int,int,int,const int32_t* =nullptr,int=0){
        throw std::runtime_error("unexpected host call");
    }
};
#include "walk.hpp"
int main(){
    int n,m,d,s,count=0,steps=0,wide=0;
    Host host;
    std::ifstream in("transfer/v4.bin",std::ios::binary);
    std::vector<uint8_t> v{std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
    kap::PairArchive index(v.data(),v.size());
    assert(index.size()==383271);
    while(std::cin>>n>>m>>d>>s){
        auto ctx=std::make_unique<Context>();
        ctx->bans.attach(&index);
        ctx->runner=std::make_unique<kap::Engine>();
        ctx->aliases=std::make_unique<kap::Aliases>();
        std::vector<int32_t> root(4*n),out;
        const int flags=INT32_MIN+8+16+32+64+128+256+512+1024+4096+8192+16384+65536+131072+262144+524288
                        +1048576+2097152+4194304+8388608+16777216+33554432+67108864+134217728+268435456+536870912+1073741824;
        bool large=s<0;if(large)s=0;
        std::vector<int32_t> config{n,m,large?1024:262144,flags,0,d,s};
        for(auto& x:root)std::cin>>x;
        for(int k=0,v;k<d+s;k++){std::cin>>v;config.push_back(v);}
        Walk walk(*ctx,host,config,root);
        if(large){
            assert(!walk.run(out)&&out[8]==0&&out[15]>0&&out.front()==1024);
            std::vector<int32_t> replay{n,m,1,flags,0,out[15],out[15]};
            for(int t=0;t<2;t++)for(int j=0;j<out[15];j++)replay.push_back(out[25+2*j]);
            Walk verify(*ctx,host,replay,root);
            assert(verify.run(out)&&!out[0]);
            ++wide;continue;
        }
        assert(walk.run(out)&&out[8]==0&&out[15]==0);
        ++count;steps+=out.front();
    }
    assert(count==114&&steps>0&&wide==6);
    std::cout<<wide<<" wide prefixes and replays checked\n";
    std::cout<<count<<" native intervals, "<<steps<<" visits, no host fallback\n";
}
'''
rows = []
for item in cases:
    stop = item['until']['path']
    for start in ([[], item['from']['path']] if item['from'] else [[]]):
        data = [item['n'], item['m'], len(start), len(stop), *sum(item['E'], []), *start, *stop]
        rows.append(' '.join(map(str, data)))
for item in json.loads((home / "lab" / "long.json").read_text()):
    stop = item['until']['path']
    data = [item['n'], item['m'], 0, len(stop), *sum(item['E'], []), *stop]
    rows.append(' '.join(map(str, data)))
for item in json.loads((home / "lab" / "tails.json").read_text()) + json.loads((home / "lab" / "live52.json").read_text()) + json.loads((home / "lab" / "live53.json").read_text()) + json.loads((home / "lab" / "live54.json").read_text()) + json.loads((home / "lab" / "recent54.json").read_text()) + json.loads((home / "lab" / "live55.json").read_text()) + json.loads((home / "lab" / "tune55.json").read_text()):
    start, stop = item['start'], item['end']
    data = [item['n'], item['m'], len(start), len(stop), *sum(item['E'], []), *start, *stop]
    rows.append(' '.join(map(str, data)))
for n,m in [(32,512),(65,74),(80,96),(100,100),(100,128),(128,128)]:
    star = [[0,1,0,1],[0,2,1,0],[0,1,2,0]]+[[0,p,p,0] for p in range(3,n)]
    rows.append(" ".join(map(str,[n,m,0,-1,*sum(star,[])])))
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / 'walk.cpp'
    exe = Path(tmp) / 'verify'
    cpp.write_text(main)
    subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O1', '-g0',
                    '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-fno-omit-frame-pointer', '-no-pie', '-I', src, cpp, '-o', exe], check=True)
    subprocess.run([exe], cwd=home, input='\n'.join(rows)+'\n', text=True, check=True,
                   env={**os.environ,'ASAN_OPTIONS':'quarantine_size_mb=16'})
