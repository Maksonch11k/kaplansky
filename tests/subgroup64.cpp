#include "subgroup64.hpp"
#include "s4gap64.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
#include <memory>
using namespace kap;
static void checkRule(int x,int t,int power){
    Subgroup64::Rule h;
    int sign=power>0?1:-1;
    std::vector<int32_t> w{x,t,-x};
    for(int i=0;i<std::abs(power);++i)w.push_back(-sign*t);
    for(int inv=0;inv<2;++inv){
        for(int i=0;i<int(w.size());++i){
            assert(h.parse({w.data(),int(w.size())}));
            assert(h.abelian==(power==1));
            assert(h.inside(x)&&h.inside(t)&&!h.inside(4));
            std::rotate(w.begin(),w.begin()+1,w.end());
        }
        std::reverse(w.begin(),w.end());
        for(int& v:w)v=-v;
    }
}
int main(){
    for(int x:{1,-1,2,-2,3,-3})for(int y:{1,-1,2,-2,3,-3})if(std::abs(x)!=std::abs(y))
        for(int p=-7;p<=7;++p)if(p)checkRule(x,y,p);
    int32_t x[]={1},y[]={2},z[]={3},z2[]={3,3},xy[]={1,2},xz[]={1,3},zx[]={3,1};
    Word row[]={{x,0},{x,1},{y,1},{xy,2},{z,1},{xz,2},{z2,2}};
    Subgroup64::Rule h{1,2,true};
    assert(h.side<false>(row,6,6,12)&&!h.side<false>(row,6,6,13));
    assert(!h.side<false>(row,7,7,12)&&!h.side<true>(row,6,6,12));
    row[5]={zx,2};
    assert(h.side<true>(row,6,6,12)&&!h.side<false>(row,6,6,12));
    h.abelian=false;
    assert(h.side<false>(row,5,5,10)&&!h.side<false>(row,5,5,12));
    assert(!h.side<false>(row,6,6,10)&&h.side<false>(row,4,5,10));
    assert(!h.side<false>(row,4,6,10));
    for(int t:{1,2})for(int sign:{-1,1})for(int dx:{2,3,4})for(int gap=1;gap<=6;++gap){
        int u=(3-t)*sign;
        Engine::Basis a;a.r=2;a.n=6;a.k=2;
        int32_t powers[]={t,t,t,t,t,t},v[]={u,t,t,t,t};
        std::vector<int32_t> rel{u,t,t,t,t,t,t,-u,-t,-t,-t,-t,-t,-t};
        a.words={{powers,0},{powers,1},{powers,2},{powers,3},{v,1},{v,1+dx},
                 {powers,0},{powers,gap},{rel.data(),14}};
        for(int i=0;i<14;++i){
            assert(S4Gap64::reject(a,6,12)==(dx==3&&gap>=3));
            assert(!S4Gap64::reject(a,6,14)&&!S4Gap64::reject(a,5,12));
            std::rotate(rel.begin(),rel.begin()+1,rel.end());
        }
        rel[9]=t;
        assert(!S4Gap64::reject(a,6,12));
    }
    Engine::Basis b;b.r=6;b.n=6;b.k=3;
    int32_t edge[]={0,1,1,2};
    auto engine=std::make_unique<Engine>();
    assert(engine->extend(b,edge)<0);
    std::cout<<"Subgroup orientations, powers, support limits and disconnected basis OK\n";
}
