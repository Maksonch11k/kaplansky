#include "kap_engine.hpp"
#include <cassert>
#include <iostream>
#include <memory>
#include <vector>

// A branch with a sequence of substitutions that nearly double the
// total length. Compare the same 29 equations, without a tree search.
static size_t length(bool protect){
    const int n=16;
    std::vector<int32_t> pairs;
    auto edge=[&](int i,int j,int p,int q){pairs.insert(pairs.end(),{i,j,p,q});};
    edge(0,1,0,1);edge(0,2,1,0);edge(0,1,2,0);
    for(int p=3;p<n;p++)edge(0,p,p,0);
    auto engine=std::make_unique<kap::Engine>();
    kap::BasisMoves moves;
    kap::Collect collect;
    kap::Engine::Basis basis,child;
    auto capture=[&](int status){
        assert(status==0||status==3);
        engine->saveBasis(child,true);
        assert(child.r);
        std::swap(basis,child);
    };
    capture(engine->classify(n,n,pairs.data(),n));
    for(int p=2;p<n-1;p++){
        edge(1,p,p,p==2?3:p-1);
        auto e=pairs.data()+pairs.size()-4;
        if(!protect&&basis.letters.size()>1024)
            capture(engine->trial(n,n,pairs.data(),int(pairs.size()/4)));
        else
            capture(engine->extend(basis,e,nullptr,&moves,
                    protect&&basis.letters.size()>=192?&collect:nullptr));
    }
    assert(pairs.size()==29*4);
    return basis.letters.size();
}
int main(){
    size_t simple=length(false),balanced=length(true);
    assert(simple>10000&&balanced<512);
    std::cout<<"29 raw equations, snapshot letters "<<simple<<" -> "<<balanced<<"\n";
}
