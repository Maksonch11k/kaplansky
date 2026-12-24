#include "tail.hpp"
#include <iostream>
#include <chrono>
#include <sstream>
#include <cassert>
using namespace kap;
using namespace std;
struct W {
 int32_t p[256];int n=0;
 void put(int x){if(n&&p[n-1]==-x)--n;else{assert(n<256);p[n++]=x;}}
 void product(const W& a,const W& b){n=0;for(int i=0;i<a.n;i++)put(a.p[i]);for(int i=0;i<b.n;i++)put(b.p[i]);}
 void invprod(const W& a,const W& b){n=0;for(int i=a.n;i;)put(-a.p[--i]);for(int i=0;i<b.n;i++)put(b.p[i]);}
 Word relation(const W& a,const W& b){n=0;for(int i=0;i<a.n;i++)put(a.p[i]);for(int i=b.n;i;)put(-b.p[--i]);return Engine::root({p,n});}
 bool equal(const W& a)const{return n==a.n&&!memcmp(a.p,p,4*n);}
};
struct Audit{
 W A[5],B[12],R[16],P[60];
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
    if(n>=r-1&&n<=7){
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
 void dfs(int k,uint64_t U){
    ++calls;
    if(!U){if(k==12)opens++;else shorts++;return;}
    int i=__builtin_ctzll(U);
    for(auto m=U;m;m&=m-1){int j=__builtin_ctzll(m);if(P[j].n<P[i].n)i=j;}
    U^=1ull<<i;
    W tmp;
    for(auto m=U;m;m&=m-1){
        int j=__builtin_ctzll(m);
        if(i%5==j%5||i/5==j/5)continue;
        Word w=tmp.relation(P[i],P[j]);
        if(w.n&&eliminate(w))continue;
        if(w.n)eq.words.push_back(w);
        dfs(k,U^(1ull<<j));
        if(w.n)eq.words.pop_back();
    }
    if(k==12)return;
    for(int q=0;q<5;q++)if(q!=i%5){
        B[k].invprod(A[q],P[i]);
        int j=0;while(j<k&&!B[k].equal(B[j]))++j;
        if(j<k)continue;
        for(int p=0;p<5;p++)P[5*k+p].product(A[p],B[k]);
        dfs(k+1,U|((31ull^(1ull<<q))<<(5*k)));
    }
 }
 void run(string line){
    istringstream f(line);int k,n,out;
    f>>h>>r>>k>>n>>out;assert(r==2||r==3);eq.r=r;
    uint64_t U=(1ull<<(5*k))-1;
    for(int t=0;t<n;t++){
        int i,j,p,q;f>>i>>j>>p>>q;
        auto pair=(1ull<<(5*i+p))|(1ull<<(5*j+q));
        assert((U&pair)==pair);U^=pair;
    }
    int num=0,len=0;
    while(f>>len){
        assert(len>=0&&len<32&&num<5+k+16);
        W &v=num<5?A[num]:num<5+k?B[num-5]:R[num-5-k];
        for(int i=0;i<len;++i){int u;f>>u;assert(f&&abs(u)<=r&&u);v.put(u);}
        if(num>=5+k)eq.words.push_back({v.p,v.n});
        ++num;
    }
    assert(num>=5+k);
    for(int j=0;j<=r;j++){
        bool found=false;for(auto& a:A)if(j?(a.n==1&&a.p[0]==j):a.n==0)found=true;
        assert(found);
    }
    for(int i=0;i<5*k;i++)P[i].product(A[i%5],B[i/5]);
    auto now=chrono::steady_clock::now();dfs(k,U);
    cout<<h<<" "<<r<<" "<<k<<" "<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<" "<<shorts<<" "<<chrono::duration<double>(chrono::steady_clock::now()-now).count()<<endl;
 }
};
int main(){
 auto start=chrono::steady_clock::now();string line;
 while(getline(cin,line)){
    auto a=make_unique<Audit>();a->run(line);
    if(a->opens)return 1;
 }
 cerr<<"elapsed "<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<endl;
}
