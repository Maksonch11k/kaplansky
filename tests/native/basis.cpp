// Realizable equations in F(x,y). The test oracle only multiplies reduced
// free words. It never uses the solver to construct a valid next equation.
#include "kap_engine.hpp"
#include "orbits.hpp"
#include "recheck.hpp"
#include <cassert>
#include <random>
#include <iostream>
using W=std::vector<int32_t>;
using Words=std::vector<W>;
using kap::Engine;
using kap::Word;
static void append(W& a,int32_t x){
    if(!a.empty()&&a.back()==-x)a.pop_back();
    else a.push_back(x);
}
static W mul(W a,const W& b){
    for(int x:b)append(a,x);
    return a;
}
static W inv(W x){
    std::reverse(x.begin(),x.end());
    for(auto& t:x)t=-t;
    return x;
}
static int checked=0,dense=0,residual=0;
static void verify(const Engine::Basis& b,const Words& A,const Words& B){
    int n=int(A.size()),k=int(B.size());
    assert(b.r>=2&&b.n==n&&b.k==k);
    Words value(b.r+1);
    for(int i=1;i<n;i++){
        Word u=b.words[i];
        if(u.n==1&&u[0]>0){assert(u[0]<=b.r);value[u[0]]=A[i];}
    }
    for(int i=1;i<=b.r;i++)assert(!value[i].empty());
    for(int i=0;i<int(b.words.size());i++){
        W v;
        for(int x:b.words[i]){
            assert(x&&std::abs(x)<=b.r);
            v=mul(v,x>0?value[x]:inv(value[-x]));
        }
        if(i<n)assert(v==A[i]);
        else if(i<n+k)assert(v==B[i-n]);
        else {assert(v.empty());residual++;}
    }
    checked++;dense+=b.r<n-1;
}
int main(){
    std::mt19937 g(20261213);
    Engine probe,full;
    kap::PrePair pairs;
    int32_t edge[4];
    for(int sample=0;sample<1600;sample++){
        int n=(sample%40==0?33+g()%32:3+g()%10);
        Words A={{},{1},{2}},B={{}};
        while(int(A.size())<n){
            W a=A[g()%A.size()];
            int l=1+g()%3;
            do{append(a,(g()%2?1:-1)*int(1+g()%2));}while(--l);
            if(std::find(A.begin(),A.end(),a)==A.end())A.push_back(a);
        }
        Engine::Basis state;
        W log;
        assert(probe.classify(n,1,nullptr,0)==0);
        probe.saveBasis(state);
        // Some equations share an endpoint. This exercises the group
        // engine on more identities than a matching could supply.
        for(int t=0;t<42;t++){
            int i=g()%B.size(),p=g()%n,q=g()%n;
            if(p==q)continue;
            if(t<2){i=0;p=t+1;q=0;}
            W v=mul(inv(A[q]),mul(A[p],B[i]));
            int j=int(std::find(B.begin(),B.end(),v)-B.begin());
            if(j==int(B.size())){
                if(j>=14||v.size()>6)continue;
                B.push_back(v);
            }
            edge[0]=i;edge[1]=j;edge[2]=p;edge[3]=q;
            log.insert(log.end(),edge,edge+4);
            pairs.pending={};
            int r=probe.extend(state,edge,&pairs);
            assert(r==0||r==3);
            if(r==3){assert(probe.certificate(true)==0);}
            if(sample%2)probe.saveBasis(state);
            else {Engine::Basis child;probe.saveBasis(child);state=std::move(child);}
            verify(state,A,B);
            if(g()%5==0){
                int code=full.classify(n,int(B.size()),log.data(),int(log.size()/4));
                assert(code==0||code==3);
                Engine::Basis other;
                full.saveBasis(other);verify(other,A,B);
                kap::Recheck relabel;
                int trial=g()%4,k=int(B.size()),d=int(log.size()/4);
                auto data=relabel.prepare(log.data(),d,n,k,trial);
                code=full.classify(n,k,data,d);
                assert(code==0||code==3);
                auto w=relabel.restore(full);
                for(int l=0;l<d;l++){
                    auto a=log.data()+4*l;
                    W x(w[a[2]].begin(),w[a[2]].end()),y(w[a[3]].begin(),w[a[3]].end());
                    W b(w[n+a[0]].begin(),w[n+a[0]].end()),c(w[n+a[1]].begin(),w[n+a[1]].end());
                    // Free equality suffices only when no relators remain.
                    if(!code)assert(mul(x,b)==mul(y,c));
                }
            }
        }
    }
    assert(dense>5000&&residual>0);
    std::cout<<"checked "<<checked<<" free-group snapshots, "<<dense
        <<" after elimination, "<<residual<<" residual relations\n";
}
