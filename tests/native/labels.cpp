#include "kap_engine.hpp"
#include "aliases.hpp"
#include "map_state.hpp"
#include <iostream>
#include <cassert>
int main(){
    std::ios::sync_with_stdio(false);
    kap::Aliases engine;
    int n,m,d,count=0,reused=0;
    while(std::cin>>n>>m>>d){
        std::vector<int32_t> pairs(4*d);
        for(auto& x:pairs)std::cin>>x;
        std::vector<std::vector<int32_t>> words(n+m);
        std::vector<kap::Word> ref;
        for(auto& w:words){
            int k;std::cin>>k;
            w.resize(k);
            for(auto& x:w)std::cin>>x;
            ref.push_back({w.data(),k});
        }
        assert(!engine.prune(n,m,m,ref.data(),ref.data()+n,pairs.data(),d,-1));
        if(d>n){
            kap::MapState state(n,m);
            for(int j=0;j<n;++j){
                auto e=pairs.data()+4*j;
                state.add(e[0],e[1],e[2],e[3]);
            }
            state.seal();
            std::vector<uint16_t> classes;
            assert(!engine.prune(n,m,m,ref.data(),ref.data()+n,pairs.data(),d-1,
                                 state.rank,nullptr,nullptr,&classes));
            if(!classes.empty()){
                auto e=pairs.data()+4*(d-1);
                auto before=classes;
                assert(!engine.inherited(n,m,m,e[0]*n+e[2],e[1]*n+e[3],classes.data(),state.rank));
                assert(before==classes);
                ++reused;
            }
        }
        count++;
    }
    assert(count==2844&&reused>0);
    std::cout<<count<<" canonical matching prefixes verified, inherited "<<reused<<"\n";
}
