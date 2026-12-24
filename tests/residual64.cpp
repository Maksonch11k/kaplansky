#include "tail.hpp"
#include "residual.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace kap;
static std::mt19937 gen(83217);
static int parity(Word w){
    int sum=0;for(int x:w)sum+=x;return ((sum%5)+5)%5;
}
// Independent monotone predicate on words, invariant under cyclic shifts,
// total inversion and permutation of relators. No geometric data enter it.
static bool oracle(const Engine::Basis& b,Word w){
    if(parity(w))return true;
    for(int i=b.n+b.k;i<int(b.words.size());i++)if(parity(b.words[i]))return true;
    return false;
}
int main(){
    int tests=0,hits=0,blocked=0,probes=0,trues=0;
    for(int rank:{2,3}){
        EquationCache memo;
        for(int n:{6,7})for(int run=0;run<100;run++){
            int m=n==6?12:10;
            assert(ForcedColumns::share(n,m));
            int k=m-1-int(gen()%3);
            int32_t raw[32][40]{};
            Engine::Basis b;b.r=rank;b.n=n;b.k=k;
            int rel=rank-1+gen()%4;
            for(int i=0;i<n+k+rel;i++){
                int len=(i==0||i==n)?0:i<=rank?1:1+gen()%((run%11)?11:36);
                int32_t *p=raw[i];
                for(int j=0;j<len;j++){
                    int x;
                    do{x=int(1+gen()%rank)*(gen()%2?1:-1);}while(j&&x==-p[j-1]);
                    p[j]=x;
                }
                if(i<=rank)p[0]=i;
                b.words.push_back({p,len});
            }
            for(int repeat=0;repeat<6;repeat++){
                MapState state(n,m);state.rank=100000;
                int d=n+1+gen()%10;
                for(int h=0;h<d;){
                    int u=gen()%(k*n),v=gen()%(k*n);
                    if(u/n==v/n||u%n==v%n||state.target[u]>=0||state.target[v]>=0)continue;
                    if(!state.fits(u/n,v/n,u%n,v%n))continue;
                    state.add(u/n,v/n,u%n,v%n);++h;
                }
                auto mark=state.target;
                auto reuse=[&](const Engine::Basis& base,Word w){
                    bool correct=oracle(base,w);
                    EquationCache::Key prior;
                    bool usable=rel<=5;
                    for(int i=n+k;i<int(base.words.size())&&usable;i++)usable=memo.extend(prior,base.words[i],rank);
                    bool ok=usable&&memo.extend(prior,w,rank);
                    if(ok){
                        int hit=memo.lookup(prior);
                        if(hit>0||memo.subset(prior)){
                            assert(correct);++hits;return true;
                        }
                        if(hit==0){assert(!correct);++hits;return false;}
                        memo.save(prior,correct);
                    }
                    ++probes;
                    trues+=correct;
                    return correct;
                };
                ForcedColumns x,y;
                bool a=x.reject(b,n,m,k,d,0,state,8192,oracle);assert(mark==state.target);
                bool c=y.reject(b,n,m,k,d,0,state,8192,reuse);assert(mark==state.target);
                assert(a==c);++tests;blocked+=a;
            }
        }
    }
    assert(!ForcedColumns::share(6,10)&&!ForcedColumns::share(8,8)&&!ForcedColumns::share(7,12));
    assert(blocked>0&&blocked<tests&&probes>trues&&hits>500);
    std::cout<<"checks "<<tests<<" rejected "<<blocked<<" probes "<<probes<<" memo "<<hits<<'\n';
}
