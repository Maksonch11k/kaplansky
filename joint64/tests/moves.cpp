#include "adjust.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace kap;
using namespace kap::adjust64;

int main(){
    std::mt19937 rnd(40732);
    for(int i=0;i<2000;++i){
        Str a,b;
        auto fill=[&](Str& s){
            int n=int(rnd()%25);
            for(int j=0;j<n;++j)push(s,(rnd()%2?1:-1)*int(1+rnd()%2));
        };
        fill(a);fill(b);
        for(int u:{1,2,-1,-2})for(int sg:{1,-1}){
            int v=sg*(3-std::abs(u));
            assert(moveOne(moveOne(a,u,v),u,-v)==a);
        }
        auto invb=shift({},b,true);
        for(bool row:{false,true})assert(shift(shift(a,b,row),invb,row)==a);
    }
    int n,m,id,d,tests=0;
    auto e=std::make_unique<Engine>();
    while(std::cin>>n>>m>>id>>d){
        assert((n>=5&&n<=8)&&d==n);
        int32_t E[32];for(int j=0;j<4*d;++j){std::cin>>E[j];assert(std::cin);}
        int k=1;
        for(int h=0;h<d;++h)k=std::max(k,1+E[4*h+1]);
        auto c=e->classify(n,k,E,d);
        assert(c==0||c==3);
        Engine::Basis b;
        e->saveBasis(b,true);
        assert(b.r==2&&b.words.size()==size_t(n+k)+(c==3));
        adjust64::apply(b);
        auto product=[&](int p,int i){
            Str result;
            for(auto x:b.words.at(p))push(result,x);
            for(auto x:b.words.at(n+i))push(result,x);
            return result;
        };
        for(int j=0;j<4*d;j+=4)
            {
                auto a=product(E[j+2],E[j]),v=product(E[j+3],E[j+1]);
                if(a==v)continue;
                assert(c==3&&k==3);
                // One inherited equality need not hold in the free group.
                auto w=shift(a,v,false);
                auto id=EquationCache::normal(Engine::root({w.data(),int(w.size())}));
                assert(id&&id==EquationCache::normal(Engine::root(b.words.back())));
            }
        ++tests;
    }
    assert(std::cin.eof()&&tests==120);
    std::cout<<"Reversible moves and "<<tests<<" transformed stars checked\n";
}
