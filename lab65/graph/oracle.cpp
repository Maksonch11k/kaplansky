#include <iostream>
#include "tail.hpp"
using namespace kap;
static Word read(uint64_t u,int32_t* p){
    int n=(63-__builtin_clzll(u))/2;
    for(int i=n;i;u>>=2)p[--i]=(1+int((u>>1)&1))*(u&1?-1:1);
    return {p,n};
}
extern "C" int basic(uint64_t a,uint64_t b){
    static auto charts=std::make_unique<Charts>();
    Engine::Basis base;base.r=2;
    int32_t x[32],y[32];auto u=read(a,x);
    if(!b)return int(charts->reject(base,u));
    base.words.push_back(u);return int(charts->reject(base,read(b,y)));
}
extern "C" int excluded(uint64_t a,uint64_t b){
    static auto eg=std::make_unique<Engine>();
    static auto tc=std::make_unique<TailCosets>();
    static auto chart=std::make_unique<Charts>();
    Engine::Basis base;base.r=2;
    int32_t x[32],y[32];
    auto u=read(a,x);
    if(!b)return int(chart->reject(base,u));
    base.words.push_back(u);
    auto v=read(b,y);
    if(chart->reject(base,v))return 1;
    auto &g=*eg;
    int r=g.impose(base,v);
    if(r!=3)return r>0;
    if(g.rank==2&&g.localSolvable(nullptr))return 1;
    tc->added=0;
    if(g.certificate(true,tc.get(),1500,true,true)>0)return 1;
    return int(g.certificate(true)>0);
}
