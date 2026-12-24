#include "kap_engine.hpp"
#include <cassert>
#include <random>
#include <iostream>
using W=std::vector<int32_t>;
using Words=std::vector<W>;
using M=kap::BasisMoves;
static kap::Word view(const W& w){return {w.data(),int(w.size())};}
static void put(W& w,int x){
    if(!w.empty()&&w.back()==-x)w.pop_back();
    else w.push_back(x);
}
static W cyclic(W w){
    int i=0,n=int(w.size());
    while(n-i>=2&&w[i]==-w[n-1]){++i;--n;}
    return W(w.begin()+i,w.begin()+n);
}
template<class Move>
static W image(const W& w,M::Alphabet d,const Move& s){
    W result;
    auto emit=[&](int x){put(result,x);};
    for(int x:w)s.write(d,x,emit);
    return result;
}
int main(){
    std::mt19937 rnd(784384);
    int seen=0,reduced=0,hits=0;
    for(int round=0;round<24000;round++){
        std::vector<int> live(65,0);
        while(std::count(live.begin(),live.end(),1)<3)live[1+rnd()%64]=1;
        M::Alphabet d(live);
        auto word=[&](int n){
            W w;
            while(int(w.size())<n)put(w,d.name(rnd()%(2*d.rank)));
            return cyclic(w);
        };
        W w=word(3+int(rnd()%10));
        auto turns=M::singleCrossing(d,view(w));
        // Independent, direct crossing counts on all unoriented cuts.
        for(int mask=0;mask<32;mask++){
            auto side=[&](int v){return (mask>>d.index(v))&1;};
            int cnt=0;
            for(size_t j=0;j<w.size();j++)cnt+=side(w[j])!=side(-w[(j+1)%w.size()]);
            bool splits=false;
            for(int j=1;j<=3;j++)splits|=side(d.original[j])!=side(-d.original[j]);
            assert(((turns>>mask)&1)==(cnt==1&&splits));
            ++seen;
        }
        auto plan=M::findBridge(d,std::vector<kap::Word>{view(w)});
        assert((plan.rel>=0)==bool(turns));
        if(turns){
            W mapped=cyclic(image(w,d,plan));
            int occurrences=0;
            for(int x:mapped)occurrences+=std::abs(x)==plan.pivot;
            assert(occurrences==1);
            // The inverse inserts the opposite powers at the same ends.
            W recovered;
            for(int v:image(w,d,plan)){
                bool move=std::abs(v)!=plan.pivot;
                if(move&&(plan.sides>>d.index(-v)&1))put(recovered,plan.pivot);
                put(recovered,v);
                if(move&&(plan.sides>>d.index(v)&1))put(recovered,-plan.pivot);
            }
            assert(recovered==w);++hits;
        }
        live[d.original[3]]=0;d=M::Alphabet(live);
        W u=word(3+rnd()%14),v=word(3+rnd()%14),r=word(3+rnd()%14);
        if(u.size()<2)continue;
        std::vector<kap::Word> a{view(u)},b{view(v)},rels{view(r)};
        auto step=M::shorten(d,a,b,rels);
        int start=int(u.size()+v.size()+4*r.size());
        auto gain=[&](M::Step s){
            return start-int(image(u,d,s).size()+image(v,d,s).size()+4*cyclic(image(r,d,s)).size());
        };
        int best=0;
        for(int x=0;x<4;x++)for(int y=0;y<4;y++)if(x/2!=y/2)
            best=std::max(best,gain({d.name(x),d.name(y),0}));
        assert(step.gain==best);
        if(step.gain){
            assert(gain(step)==best);
            M::Step back{step.a,-step.b,0};
            for(auto& q:{u,v,r})assert(image(image(q,d,step),d,back)==q);
            ++reduced;
        }
    }
    assert(hits>100&&reduced>100);
    std::cout<<"Whitehead cuts "<<seen<<", bridges "<<hits<<", Nielsen reductions "<<reduced<<'\n';
}
