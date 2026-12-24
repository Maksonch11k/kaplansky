#include "kap_engine.hpp"
#include "orbits.hpp"
#include <random>
#include <cassert>
#include <iostream>
#include <map>
using W=std::vector<int32_t>;
using Words=std::vector<W>;
static W canon(W w){
    W best=w;
    for(int d=0;d<2;d++){
        for(unsigned n=0;n<w.size();n++){
            std::rotate(w.begin(),w.begin()+1,w.end());
            best=std::min(best,w);
        }
        std::reverse(w.begin(),w.end());
        for(auto& x:w)x=-x;
    }
    return best;
}
static Words orbit(Words a){
    Words best;
    for(int j=0;j<8;j++){
        Words b=a;
        for(W& w:b){
            for(auto& x:w){
                if(j&(1<<(std::abs(x)-1)))x=-x;
                if(j&4)x=x<0?-3-x:3-x;
            }
            w=canon(w);
        }
        std::sort(b.begin(),b.end());
        if(!j||b<best)best=b;
    }
    return best;
}
int main(){
    kap::Orbits table;table.warm=32;
    std::mt19937 g(317);
    std::map<std::array<uint64_t,3>,Words> decoded;
    auto key=[&](Words &a,int code){
        std::vector<kap::Word> r;
        for(auto& w:a)r.push_back({w.data(),int(w.size())});
        kap::Orbits::Key key;
        auto hit=table.probe(r,key);assert(key.ready);
        if(code)assert(hit==code);
        assert(decoded.emplace(key.a,orbit(a)).first->second==orbit(a));
        table.save(key,4);
        return key.a;
    };
    for(int j=0;j<8000;++j){
        Words a(2+g()%2);
        for(auto& w:a){
            w.resize(1+(j%2?g()%31:g()%5));
            for(auto& x:w)x=(g()%2?1:-1)*int(1+g()%2);
        }
        auto x=key(a,0);
        std::reverse(a.begin(),a.end());
        for(auto& w:a){
            for(auto& z:w)z=std::abs(z)==1?-2*z:z/2;
            if(g()%2){std::reverse(w.begin(),w.end());for(auto& z:w)z=-z;}
            std::rotate(w.begin(),w.begin()+g()%w.size(),w.end());
        }
        assert(x==key(a,4));
    }
    std::cout<<"8000 exact orbit keys and isomorphic presentations verified\n";
}
