#pragma once
#include "tail.hpp"
#include <vector>
#include <functional>
#include <algorithm>
namespace kap {
// Keys are lossless canonical relators, sorted on the same alphabet.
// Each entry is independently re-proved at registration time.
struct Lemmas {
    using Key=EquationCache::Key;
    using U=uint64_t;
    struct Record {Key k;int next,id,hits=0,cells=0;};
    std::vector<Record> entries;
    // A cold candidate is a hint until the exact, privately copied
    // presentation has passed the same verifier as teach().
    std::function<bool(int,const Key&)> verify;
    std::vector<signed char> state;
    std::vector<int> heads,changed;
    // Independent rank bits. A bit can only suppress an impossible
    // prefix. Hash collisions still require an exact full-key lookup.
    std::vector<uint8_t> prefixes;
    static int bin(Key k,int rank){return EquationCache::index(k)+(rank==3?65536:0);}
    bool add(int rank,const std::vector<Word>& words,int id){
        if((rank!=2&&rank!=3)||words.empty()||words.size()>3)return false;
        Key k;
        for(auto w:words)if(!EquationCache::extend(k,w,rank))return false;
        install(rank,k,id);
        return true;
    }
    void install(int rank,Key k,int id){
        if(heads.empty()){heads.assign(131072,-1);prefixes.assign(65536,0);}
        const int offset=rank==3?4:0;
        prefixes[EquationCache::index({k.a})]|=(k.c?4:k.b?2:1)<<offset;
        if(k.c)prefixes[EquationCache::index({k.a,k.b})]|=8<<offset;
        auto& first=heads[bin(k,rank)];
        entries.push_back({k,first,id});first=int(entries.size())-1;
    }
    bool has(Key k,int rank,int cells){
        for(int i=heads[bin(k,rank)];i>=0;i=entries[i].next){
            auto& e=entries[i];
            if(e.k.a!=k.a||e.k.b!=k.b||e.k.c!=k.c)continue;
            if(verify){
                auto& v=state[i];
                if(!v)v=verify(e.id,e.k)?1:-1;
                if(v<0)continue;
            }
            if(!e.hits)changed.push_back(i);
            if(e.hits<INT32_MAX)++e.hits;
            e.cells+=std::min(INT32_MAX-e.cells,std::max(0,cells));
            return true;
        }
        return false;
    }
    bool checkSorted(int rank,const U* w,int n,int cells){
        if(entries.empty())return false;
        int offset=rank==3?4:0;
        for(int i=0;i<n;++i){
            const int mask=prefixes[EquationCache::index({w[i]})]>>offset;
            if((mask&1)&&has({w[i]},rank,cells))return true;
            if(!(mask&6))continue;
            for(int j=i+1;j<n;++j){
                if((mask&2)&&has({w[i],w[j]},rank,cells))return true;
                if(!(mask&4)||!(prefixes[EquationCache::index({w[i],w[j]})]&(8<<offset)))continue;
                for(int t=j+1;t<n;++t)if(has({w[i],w[j],w[t]},rank,cells))return true;
            }
        }
        return false;
    }
    bool ready(int rank,const Key& k,int cells){
        if(entries.empty())return false;
        U w[]={k.a,k.b,k.c,k.d,k.e,k.f};
        int n=k.f?6:k.e?5:k.d?4:k.c?3:k.b?2:k.a?1:0;
        return checkSorted(rank,w,n,cells);
    }
    bool check(int rank,const Word* words,int count,Word added,int cells){
        if(entries.empty()||(rank!=2&&rank!=3)||count>8)return false;
        U w[9];int n=0;
        for(int i=0;i<count+(added.n>0);i++){
            auto a=i==count?added:words[i];
            U v=rank==2?EquationCache::normal(a):EquationCache::pack3(a);
            if(!v)continue;
            int j=n++;while(j&&w[j-1]<v){w[j]=w[j-1];--j;}w[j]=v;
        }
        return checkSorted(rank,w,n,cells);
    }
    template<class Emit>void flush(Emit emit){
        int32_t buf[768];int used=0;
        for(int i:changed){
            auto& e=entries[i];
            buf[used++]=e.id;buf[used++]=e.hits;buf[used++]=e.cells;
            e.hits=e.cells=0;
            if(used==768){emit(buf,used);used=0;}
        }
        if(used)emit(buf,used);
        changed.clear();
    }
};
}
