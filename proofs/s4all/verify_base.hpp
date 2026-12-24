#include "tail.hpp"
#include <iostream>
#include <chrono>
#include <sstream>
#include <cassert>
using namespace kap;
using namespace std;
#ifndef ROWS
#define ROWS 6
#endif
#ifndef COLS
#define COLS 10
#endif
constexpr int N=ROWS,M=COLS;
static_assert(N*M<128 && N<64);
using Mask=conditional_t<(N*M<=64),uint64_t,__uint128_t>;
inline int low(Mask m){
 if constexpr(N*M<=64)return __builtin_ctzll(m);
 else return uint64_t(m)?__builtin_ctzll(m):64+__builtin_ctzll(__uint128_t(m)>>64);
}
struct W {
 int32_t p[256];int n=0;
 void put(int x){if(n&&p[n-1]==-x)--n;else{assert(n<256);p[n++]=x;}}
 void product(const W& a,const W& b){n=0;for(int i=0;i<a.n;i++)put(a.p[i]);for(int i=0;i<b.n;i++)put(b.p[i]);}
 void invprod(const W& a,const W& b){n=0;for(int i=a.n;i;)put(-a.p[--i]);for(int i=0;i<b.n;i++)put(b.p[i]);}
 Word relation(const W& a,const W& b){n=0;for(int i=0;i<a.n;i++)put(a.p[i]);for(int i=b.n;i;)put(-b.p[--i]);return Engine::root({p,n});}
 bool equal(const W& a)const{return n==a.n&&!memcmp(a.p,p,4*n);}
};
struct Audit{
 W A[N],B[M],R[32],P[N*M];
 Engine eng;Engine::Basis eq;
 EquationCache memo;
 TrialTable<2,7680> t2;TrialTable<3,3072> t3;
 Charts charts;
 long calls=0,hits=0,trials=0,opens=0,shorts=0;
 int r,h;
 bool eliminate(Word w){
    if(r==2&&charts.reject(eq,w))return true;
    EquationCache::Key key;
    bool ok=EquationCache::extend(key,w,r);
    for(auto v:eq.words)if(ok)ok=EquationCache::extend(key,v,r);
    if(ok){
      auto g=memo.lookup(key);if(g>=0){hits++;return g;}
      if(memo.subset(key))return true;
    }
    ++trials;
    bool bad=false;int n=eq.words.size();
    if(n>=r-1&&n<=7&&w.n<=64&&all_of(eq.words.begin(),eq.words.end(),[](Word v){return v.n<=64;})){
        Word words[8];copy_n(eq.words.begin(),n,words);words[n]=w;
        bad=r==2?t2.solve<true,true,true>(words,n+1,7680,true):t3.solve<true,true,true>(words,n+1,3072,true);
    }
    if(!bad){
        int result=eng.impose(eq,w);
        if(result==3)result=eng.certificate(true);
        bad=result>0;
    }
    if(ok)memo.save(key,bad);
    return bad;
 }
};
