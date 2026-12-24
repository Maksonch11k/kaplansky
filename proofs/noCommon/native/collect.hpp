#pragma once
#include <cstdlib>
namespace kap {
// From x y x^-1 = y^s, s = +/-1, collect any maximal {x,y}
// block as y^a x^b. Exponents never exceed the original length.
// The defining equation remains in the presentation.
struct Collect {
    int x=0,y=0;
    bool invert=false;
    template<class W>
    bool parse(W w){
        if(w.n!=4||std::abs(w[0])==std::abs(w[1]))return false;
        int k=w[0]==-w[2]?0:1;
        if(w[k]!=-w[k+2]||std::abs(w[k^1])!=std::abs(w[(k^1)+2]))return false;
        x=std::abs(w[k]);y=std::abs(w[k^1]);
        invert=w[k^1]==w[(k^1)+2];
        return true;
    }
    template<class W,class Put>
    void normal(W w,Put put)const{
        int a=0,b=0;
        auto emit=[&](){
            for(int j=0;j<std::abs(a);j++)put(a>0?y:-y);
            for(int j=0;j<std::abs(b);j++)put(b>0?x:-x);
            a=b=0;
        };
        for(int t:w){
            if(std::abs(t)==x)b+=t>0?1:-1;
            else if(std::abs(t)==y)a+=((t>0)^(invert&&(b%2!=0)))?1:-1;
            else {emit();put(t);}
        }
        emit();
    }
    int changes=0,deferred=0,rows=128;
};
}
