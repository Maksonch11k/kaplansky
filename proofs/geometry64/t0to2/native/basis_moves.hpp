#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace kap {
// These counters describe work inside one Walk. No geometric conclusions
// or certificates are stored here. See proofs/MOVES_RU.md for the argument.
struct BasisMoves {
    int bridges=0, reductions=0;

    // Suspended engine labels may have holes after a Tietze elimination.
    // Rank is the number of live generators, not the number of rows.
    struct Alphabet {
        int rank=0;
        int original[4]{};
        uint8_t dense[129]{};
        explicit Alphabet(const std::vector<int>& live) {
            if(live.size()>129)return;
            for(int i=1;i<int(live.size());++i)if(live[i]){
                if(++rank>3)return;
                original[rank]=i;
                dense[i]=uint8_t(2*(rank-1));
            }
        }
        int index(int x) const {return dense[std::abs(x)]+(x<0);}
        int name(int k) const {return (k&1?-1:1)*original[1+(k>>1)];}
    };

    // A bit for every cut of the six signed symbols, fixing the last
    // vertex outside. A turn xy joins x to -y in the Whitehead graph.
    static uint32_t separate(int x,int y){
        constexpr uint32_t mask[]={0xaaaaaaaau,0xccccccccu,0xf0f0f0f0u,
                                   0xff00ff00u,0xffff0000u,0};
        return mask[x]^mask[y];
    }
    template<class W>
    static uint32_t singleCrossing(const Alphabet& d,W w){
        if(!w.n)return 0;
        int prev=d.index(w[w.n-1]);
        uint32_t any=0,once=0;
        for(int x:w){
            int next=d.index(x);
            uint32_t cross=separate(prev,next^1);
            once=(once&~cross)|(cross&~any);
            any|=cross;
            prev=next;
        }
        return once&(separate(0,1)|separate(2,3)|separate(4,5));
    }
    struct Bridge {
        int rel=-1,pivot=0;
        unsigned sides=0;
        template<class Emit>
        void write(const Alphabet& d,int x,Emit& emit) const {
            if(std::abs(x)==pivot){emit(x);return;}
            int j=d.index(x);
            if((sides>>(j^1))&1)emit(-pivot);
            emit(x);
            if((sides>>j)&1)emit(pivot);
        }
    };
    template<class Words>
    static Bridge findBridge(const Alphabet& d,const Words& equations){
        Bridge plan;
        if(d.rank!=3||equations.size()>8)return plan;
        int best=13;
        for(int i=0;i<int(equations.size());i++){
            auto w=equations[i];
            if(w.n>=best)continue;
            uint32_t masks=singleCrossing(d,w);
            if(!masks)continue;
            unsigned cut=0;
            while(!(masks&(uint32_t(1)<<cut)))++cut;
            unsigned split=(cut^(cut>>1))&21u;
            int k=(split&1)?0:(split&4)?2:4;
            if(!((cut>>k)&1))cut^=63u;
            plan={i,d.name(k),cut};
            best=w.n;
        }
        return plan;
    }

    struct Step {
        int a=0,b=0,gain=0;
        template<class Emit>
        void write(const Alphabet&,int x,Emit& emit) const {
            if(x==-a)emit(-b);
            emit(x);
            if(x==a)emit(b);
        }
    };
    // Minimise the sum of linear lengths plus four times the cyclic
    // lengths. Count exact cancellations before constructing any words.
    template<class Words>
    static Step shorten(const Alphabet& d,const Words& rows,const Words& cols,
                        const Words& equations){
        Step step;
        if(d.rank!=2||std::none_of(rows.begin(),rows.end(),
                                    [](auto w){return w.n>1;}))return step;
        int occurrences[4]{},pairs[4][4]{};
        auto count=[&](auto w,int weight,bool cyclic){
            if(!w.n)return;
            int prev=cyclic?d.index(w[w.n-1]):-1;
            for(int x:w){
                int j=d.index(x);
                occurrences[j]+=weight;
                if(prev>=0&&((prev^j)&2)){
                    pairs[prev][j^1]+=2*weight;
                    pairs[j^1][prev]+=2*weight;
                }
                prev=j;
            }
        };
        for(auto w:rows)count(w,1,false);
        for(auto w:cols)count(w,1,false);
        for(auto w:equations)count(w,4,true);
        for(int i=0;i<4;i++)for(int j=0;j<4;j++){
            int gain=pairs[i][j]-occurrences[i]-occurrences[i^1];
            if(gain>step.gain)step={d.name(i),d.name(j),gain};
        }
        return step;
    }
};
}
