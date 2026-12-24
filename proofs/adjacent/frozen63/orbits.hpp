#pragma once
#include "kap_engine.hpp"
#include <cstdint>
#include <array>
namespace kap {
// Positive proofs for two marked generators. A key is lossless: each
// letter occupies two bits, with a sentinel above the highest pair.
// Rotate or invert each relation independently. Swaps and sign changes
// are simultaneous on the entire presentation. No hash-only decisions.
struct Orbits {
    using U=uint64_t;
    static constexpr int size=1<<15;
    struct Line {U key[3];int answer;};
    struct Map {U word; U canon[8];};
    unsigned warm=0;
    std::unique_ptr<Line[]> proofs;
    std::unique_ptr<Map[]> codes;
    static unsigned slot(U x){
        return unsigned((x*0x9e3779b97f4a7c15ull)>>49);
    }
    static U pack(Word w){
        U v=1;
        for(int x:w)v=(v<<2)|(2*(std::abs(x)-1)+(x<0));
        return v;
    }
    static U reverse(U v,int n){
        U x=0;
        for(int t=0;t<n;t++,v>>=2)x=(x<<2)|((v^1)&3);
        return x;
    }
    static U normal(U word,int n,U sentinel){
        const U mask=sentinel-1;
        U a=word&mask,b=reverse(a,n),best=mask;
        for(int i=0;i<n;++i){
            best=std::min(best,std::min(a,b));
            a=((a<<2)&mask)|(a>>(2*n-2));
            b=((b<<2)&mask)|(b>>(2*n-2));
        }
        return sentinel|best;
    }
    const U* prepare(Word w,U word){
        auto& m=codes[slot(word)];
        if(m.word!=word){
            const U top=U(1)<<(2*w.n);
            const U lo=(top-1)&0x5555555555555555ull;
            U y=lo&(word>>1),x=lo^y;
            for(int j=0;j<8;++j)
                m.canon[j]=normal(word^(j&1?x:0)^(j&2?y:0)^(j&4?lo<<1:0),w.n,top);
            m.word=word;
        }
        return m.canon;
    }
    struct Key{
        std::array<U,3> a{};
        bool ready=false;
    };
    int probe(const std::vector<Word>& R,Key& key){
        if(R.empty()||R.size()>3||(warm<32&&++warm<32))return 3;
        for(auto w:R)if(w.n>31||w.n<=0)return 3;
        if(!codes)codes.reset(new Map[size]());
        U forms[3][8]={};
        for(size_t i=0;i<R.size();i++){
            auto v=prepare(R[i],pack(R[i]));
            std::copy_n(v,8,forms[i]);
        }
        for(int j=0;j<8;j++){
            std::array<U,3> candidate={forms[0][j],forms[1][j],forms[2][j]};
            if(candidate[0]<candidate[1])std::swap(candidate[0],candidate[1]);
            if(candidate[1]<candidate[2])std::swap(candidate[1],candidate[2]);
            if(candidate[0]<candidate[1])std::swap(candidate[0],candidate[1]);
            if(!j||candidate<key.a)key.a=candidate;
        }
        key.ready=true;
        if(!proofs)return 3;
        auto& e=proofs[slot(key.a[0]+37*key.a[1]+673*key.a[2])];
        if(std::equal(key.a.begin(),key.a.end(),e.key))return e.answer;
        return 3;
    }
    void save(const Key& key,int value){
        if(!key.ready||(value!=2&&value!=4))return;
        if(!proofs)proofs.reset(new Line[size]());
        auto& e=proofs[slot(key.a[0]+37*key.a[1]+673*key.a[2])];
        std::copy(key.a.begin(),key.a.end(),e.key);
        e.answer=value;
    }
};
}
