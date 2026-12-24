// Feed exact dense coordinates (including any relators) to an independent
// Node oracle after every extension. No Node ABI or prebuilt module needed.
#include "kap_engine.hpp"
#include <iostream>
using namespace kap;
static void print(int code,const Engine::Basis& b){
    std::cout<<code<<' '<<b.r;
    for(auto w:b.words){
        std::cout<<' '<<w.n;
        for(int x:w)std::cout<<' '<<x;
    }
    std::cout<<'\n';
}
int main(){
    std::ios::sync_with_stdio(false);
    Engine e;
    int n,k,count;
    while(std::cin>>n>>k>>count){
        std::vector<int32_t> log(4*count);
        for(auto& x:log)std::cin>>x;
        int code=e.classify(n,k,log.data(),count);
        Engine::Basis b;
        if(!code||code==3)e.saveBasis(b);
        print(code,b);
        int32_t edge[4];int steps;
        std::cin>>steps;
        while(steps--){
            for(auto& x:edge)std::cin>>x;
            Engine::Basis child;
            int result=b.r?e.extend(b,edge):-1;
            if(!result||result==3)e.saveBasis(child);
            print(result,child);
            if(child.r)b=std::move(child);
        }
    }
}
