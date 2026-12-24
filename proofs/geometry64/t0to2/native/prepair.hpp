#pragma once
#include <cstdint>
#include <memory>
#include <utility>
#include <algorithm>
namespace kap {
// Positive presentation proofs keyed before coordinate elimination.
// One instance per Walk context. Do not query during cursor replay.
struct PrePair {
    using U=uint64_t;
    struct Key {U x=0,y=0;};
    static constexpr int bits=15;
    static constexpr int slots=1<<bits;
    static constexpr U high=U(1)<<63;
    std::unique_ptr<Key[]> memo;
    // A negative entry only skips the same one-word proof. The full
    // presentation, geometry and host tests still run.
    std::unique_ptr<U[]> single;
    template<class W,class Test>
    bool word(W w,Test test){
        U code=pack(w);
        if(!code)return false;
        if(!single)single.reset(new U[slots]());
        auto &cell=single[slot({code,0})];
        if((cell&~high)!=code)cell=code|(test()?high:0);
        return (cell&high)!=0;
    }
    Key pending{};
    template<class W>
    static U pack(W w){
        if(w.n<1||w.n>31)return 0;
        U k=1;
        for(int x:w){
            if(x< -2||!x||x>2)return 0;
            k=(k<<2)|(x<0)|(x==2||x==-2?2:0);
        }
        return k;
    }
    static int slot(Key k){
        return int((k.x*0x9e3779b97f4a7c15ull+k.y*0xbf58476d1ce4e5b9ull)>>(64-bits));
    }
    template<class W>
    int lookup(W base,W added){
        pending={};
        U x=pack(base),y=pack(added);
        if(!x||!y)return 0;
        if(x>y)std::swap(x,y);
        pending={x,y};
        if(!memo)return 0;
        auto found=memo[slot(pending)];
        if((found.x&~high)!=x||found.y!=y)return 0;
        return found.x&high?4:2;
    }
    void save(int result){
        if(!pending.x||(result!=2&&result!=4))return;
        if(!memo)memo.reset(new Key[slots]());
        auto &e=memo[slot(pending)];
        e={pending.x|(result==4?high:0),pending.y};
    }
};
}
