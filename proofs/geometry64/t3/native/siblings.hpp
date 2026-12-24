#pragma once
#include <cstdint>

namespace kap {
// Rows with no incoming star arrow, the same parent and a private
// exterior column can be permuted along with those columns. For each
// candidate keep only the least (column,row) under the unused swaps.
// The ordinals themselves stay intact for splitting and replay.
struct Siblings {
    // GCC and Clang provide a native 128-bit bitset on the release
    // targets. Other compilers simply skip the optional large-star test.
#if defined(__SIZEOF_INT128__)
    using Mask=__uint128_t;
#else
    using Mask=uint64_t;
#endif
    Mask previous[128]{}, column[512]{}, movable=0;
    int pruned=0;
    static Mask bit(int p){return Mask(1)<<p;}
    void init(int n,const int32_t* star){
        if(n>int(8*sizeof(Mask)))return;
        int incoming[128]{}, degree[129]{};
        for(int p=0;p<n;p++){
            ++incoming[star[4*p+3]];
            ++degree[star[4*p+1]];
        }
        Mask group[128]{};
        for(int p=0;p<n;p++){
            int c=star[4*p+1],q=star[4*p+3];
            if(incoming[p]||degree[c]!=1)continue;
            // Private columns are first introduced in row order.
            previous[p]=group[q];
            if(group[q])movable|=group[q]|bit(p);
            group[q]|=bit(p);
            column[c]=bit(p);
        }
    }
    Mask fix(Mask available,int i,int p)const{
        return available&~(column[i]|bit(p));
    }
    bool earlier(Mask free,int j,int q)const{
        Mask b=column[j]&free;
        // A private column is movable iff its owner is free.
        if(b){
            int p=0;
#if defined(__GNUC__) || defined(__clang__)
            if(uint64_t(b))p=__builtin_ctzll(uint64_t(b));
#if defined(__SIZEOF_INT128__)
            else p=64+__builtin_ctzll(uint64_t(b>>64));
#endif
#else
            while(!(b&bit(p)))++p;
#endif
            if(previous[p]&free)return true;
            free^=b;
        }
        return (bit(q)&free)&&(previous[q]&free);
    }
};
}
