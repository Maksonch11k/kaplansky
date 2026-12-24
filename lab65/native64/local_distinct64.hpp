#pragma once
// Included after EquationCache, inside namespace kap.
struct LocalDistinct64 {
    using U=uint64_t;
    static U encode(Word u,int rank){
        if(rank==2)return EquationCache::normal(u);
        return EquationCache::pack3(u);
    }
    void init(const Engine::Basis& base){
        std::fill_n(forbidden,128,U(0));
        ban(base.words.data(),base.n,base.r);
        ban(base.words.data()+base.n,base.k,base.r);
    }
    // Each nonempty entry is a cyclic root of an equation which
    // identifies distinct rows or columns of this parent. A collision
    // in the fixed-size index only drops an optional local check.
    U forbidden[128];
    static int hashSlot(U code){return int((code*0x9e3779b97f4a7c15ull)>>57);}
    bool conflict(U code)const{
        int q=hashSlot(code);
        return code&& (forbidden[q]==code||forbidden[q^1]==code);
    }
    void ban(const kap::Word* W,int count,int rank){
        kap::Charts::Product labels[16];
        count=std::min(count,16);
        for(int i=0;i<count;++i){
            auto& x=labels[i];
            x.len=W[i].n;
            if(x.len>32)return; // Only weakens the test.
            for(int j=0;j<x.len;++j){
                int v=W[i][j];
                if(!v||v< -rank||v>rank)return;
                x.buf[j]=v;
            }
            for(int j=0;j<i;++j){
                if(rank==2&&x.len+labels[j].len<5)continue;
                kap::Charts::Pair pair;
                auto u=kap::Engine::root(pair.direct(x,labels[j]));
                if(!u.n||(rank==2&&u.n<5))continue;
                U code=encode(u,rank);if(!code)continue;
                int p=hashSlot(code);
                if(forbidden[p]!=code&&forbidden[p])p^=1;
                forbidden[p]=code;
            }
        }
    }

};
