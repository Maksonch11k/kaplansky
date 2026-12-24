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
 void dfs(int k,Mask U){
    ++calls;
    if((calls&32767)==0&&getenv("SEC")&&clock()>CLOCKS_PER_SEC*atof(getenv("SEC"))){
        cout<<h<<" incomplete "<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<endl; exit(2);}
    while(U){
       bool folded=false;
       for(auto m=U;m&&!folded;m&=m-1){
          int i=low(m);
          for(auto z=m&(m-1);z;z&=z-1){
             int j=low(z);
             if(P[i].equal(P[j])){U^=(Mask(1)<<i)|(Mask(1)<<j);folded=true;break;}
          }
       }
       if(!folded)break;
    }
    if(!U){if(k==M)opens++;else shorts++;return;}
    int i=low(U);
    for(auto m=U;m;m&=m-1){int j=low(m);if(P[j].n<P[i].n)i=j;}
    U^=Mask(1)<<i;
    W tmp;
    for(auto m=U;m;m&=m-1){
        int j=low(m);
        if(i%N==j%N||i/N==j/N)continue;
        Word w=tmp.relation(P[i],P[j]);
        if(w.n&&eliminate(w))continue;
        if(w.n)eq.words.push_back(w);
        dfs(k,U^(Mask(1)<<j));
        if(w.n)eq.words.pop_back();
    }
    if(k==M)return;
    for(int q=0;q<N;q++)if(q!=i%N){
        B[k].invprod(A[q],P[i]);
        int j=0;while(j<k&&!B[k].equal(B[j]))++j;
        if(j<k)continue;
        for(int p=0;p<N;p++)P[N*k+p].product(A[p],B[k]);
        dfs(k+1,U|((((Mask(1)<<N)-1)^(Mask(1)<<q))<<(N*k)));
    }
 }
 void run(string line){
    istringstream f(line);int k,n,out;
    f>>h>>r>>k>>n>>out;assert(r==2||r==3);eq.r=r;
    assert(k>=1&&k<=M&&n>=0&&n<=N*M/2);
    Mask U=(Mask(1)<<(N*k))-1;
    for(int t=0;t<n;t++){
        int i,j,p,q;f>>i>>j>>p>>q;
        assert(i>=0&&i<k&&j>=0&&j<k&&p>=0&&p<N&&q>=0&&q<N&&i!=j&&p!=q);
        auto pair=(Mask(1)<<(N*i+p))|(Mask(1)<<(N*j+q));
        assert((U&pair)==pair);U^=pair;
    }
    int num=0,len=0;
    while(f>>len){
        assert(len>=0&&len<32&&num<N+k+32);
        W &v=num<N?A[num]:num<N+k?B[num-N]:R[num-N-k];
        for(int i=0;i<len;++i){int u;f>>u;assert(f&&abs(u)<=r&&u);v.put(u);}
        ++num;
    }
    assert(num>=N+k);
    for(int j=0;j<=r;j++){
        bool found=false;for(auto& a:A)if(j?(a.n==1&&a.p[0]==j):a.n==0)found=true;
        assert(found);
    }
    for(int i=0;i<N*k;i++)P[i].product(A[i%N],B[i/N]);
    auto now=chrono::steady_clock::now();
    bool ok=true;
    for(int i=0;i<num-N-k&&ok;++i){
       Word w=Engine::root({R[i].p,R[i].n});
       if(!w.n)continue;
       if(eliminate(w))ok=false;
       else eq.words.push_back(w);
    }
    if(ok)dfs(k,U);
    cout<<h<<" "<<r<<" "<<k<<" "<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<" "<<shorts<<" "<<chrono::duration<double>(chrono::steady_clock::now()-now).count()<<endl;
 }
};
int main(){
 auto start=chrono::steady_clock::now();string line;
 while(getline(cin,line)){
    auto a=make_unique<Audit>();a->run(line);
    if(a->opens||a->shorts)return 1;
 }
 cerr<<"elapsed "<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<endl;
}
