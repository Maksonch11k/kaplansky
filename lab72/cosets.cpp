#include "cosets72.hpp"
#include <iostream>
#include <chrono>
#include <cassert>
int main(){
    using namespace kap;
    int depth,e[2048];
    Engine g;
    int i=0;
    while(std::cin>>depth){
        if(depth<1||depth>25)return 2;
        for(int j=0;j<4*depth;j++){
            if(!(std::cin>>e[j])||e[j]<0||e[j]>=(j%4<2?5:10))return 2;
        }
        Engine::Basis b;
        int code=g.classify(10,5,e,depth);
        if(code==0)g.saveBasis(b,true);
        Cosets72 c;
        auto t=std::chrono::steady_clock::now();
        bool hit=c.reject(b,10);
        std::cout<<++i<<" mode="<<code<<" rank="<<b.r<<" reject="<<hit<<" timeout="<<c.unknown<<" probes="<<c.probes<<" "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()<<"s\n";
        if(i==6||i==7)assert(hit);
    }
    if(i!=10||!std::cin.eof())return 2;
    Cosets72 c;
    c.limit=1;
    assert(!c.excludes({0,-3,-1,1},{-1,-8,-6,-4,-2,0},{0,-2,1,-4,2},10));
    assert(c.unknown);
    c.limit=2500000;
    assert(!c.excludes({0,1},{0,1},{0,1},10));
    assert(!c.excludes({0},{0},{0},3));
}
