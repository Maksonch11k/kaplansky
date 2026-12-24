#pragma once
#include "tail.hpp"
namespace kap {
// Positive two-premise theorems for the synthetic rank-two question only.
// Lossless 2-bit words.  No wildcard matches and no hash-only decisions.
struct Mining65 {
    using U=uint64_t;
    struct Pair {U a=0,b=0; bool operator==(const Pair& z)const{return a==z.a&&b==z.b;}};
    struct Entry {Pair base,key;unsigned age,rows;};
    struct Images { U label,images[8]; };
    static constexpr int bits=17;
    std::unique_ptr<Entry[]> store;
    std::unique_ptr<Images[]> signs;
    uint64_t stats[32]{};
    unsigned age=0,rows=0;
    int mode=0;
    Mining65(){if(auto s=std::getenv("KAP_MINING65");s&&(*s=='1'||*s=='2')&&!s[1])mode=*s-'0';}
    void start(unsigned n){ ++age;rows=n;++stats[0]; }
    static int idx(Pair p){
        return int((p.a*0x9e3779b97f4a7c15ull+p.b*0xbf58476d1ce4e5b9ull)>>(64-bits));
    }
    static int len(U v){return (63-__builtin_clzll(v))/2;}
    static Pair sorted(U a,U b){return a>b?Pair{a,b}:Pair{b,a};}
    // Normalize simultaneously with respect to the eight signed permutations.
    Images images(U v){
        int n=len(v);
        if(!signs)signs.reset(new Images[1<<14]());
        auto &m=signs[(v*0x9e3779b97f4a7c15ull)>>(64-14)];
        if(m.label!=v){
            m.label=v;m.images[0]=v;
            const U top=U(1)<<(2*n),lo=(top-1)&0x5555555555555555ull;
            U y=lo&(v>>1),x=lo^y;
            for(int j=1;j<8;++j)
                m.images[j]=Orbits::normal(v^(j&1?x:0)^(j&2?y:0)^(j&4?lo<<1:0),n,top);
        }
        return m;
    }
    Pair signedKey(Pair p){
        // Copy both rows. Their direct-mapped slots can coincide.
        Images a=images(p.a),b=images(p.b);
        for(int i=1;i<8;i++){
            auto q=sorted(a.images[i],b.images[i]);
            if(q.a<p.a||(q.a==p.a&&q.b<p.b))p=q;
        }
        return p;
    }
    template<class Prove>
    bool apply(const Engine::Basis &a,Word w,const EquationCache::Key *k,Prove prove){
        if(!mode)return prove();
        ++stats[1];
        if(a.r!=2||a.n||a.k||a.words.size()!=1||!k||!k->a||!k->b||k->c||
           a.words[0].n>31||w.n>31)return prove();
        ++stats[2];
        Pair base{k->a,k->b},p=mode==2?signedKey(base):base;
        if(!store)store.reset(new Entry[1<<bits]());
        auto &s=store[idx(p)];
        if(s.key==p){
            ++stats[3];
            if(s.age!=age)++stats[4];
            if(s.rows!=rows)++stats[5];
            if(!(s.base==base)){
                ++stats[6];
                if(s.age!=age)++stats[7];
            }
            return true;
        }
        bool ok=prove();
        if(ok){++stats[8];if(s.key.a)++stats[9];s={base,p,age,rows};}
        return ok;
    }
};
}
