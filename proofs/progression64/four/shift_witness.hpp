#pragma once
#include <cstdint>
#include <numeric>
#include <cstdlib>

namespace chain_witness {

// Each contact means x t^a b_i = t^b b_j. Exponents are small
// signed path lengths (assume absolute value <= 10^6).
struct Contact { int i,j,a,b; };
struct State {
    using I=std::int64_t;
    I source=0, image=0; // x t^source x^-1 = t^image, source >= 0
    I first=0, delta=0;  // x t^first x = t^(first+delta)
    bool reverse=false;

    // Returns false only on contradiction, not on the EA test.
    bool conjugate(I d,I e){
        if(!d||!e)return d==e;
        if(d<0){d=-d;e=-e;}
        if(!source){source=d;image=e;return true;}
        if(d*image!=e*source)return false;
        I g=std::gcd(d,source);
        image/=source/g;
        source=g;
        return true;
    }

    bool square(I s,I r){
        if(s+r==0)return false; // x t^s = 1, x is a power of t
        if(!conjugate(s+r,s+r))return false;
        if(reverse){
            if(r-s!=delta||!conjugate(s-first,s-first))return false;
        }else{
            reverse=true;first=s;delta=r-s;
        }
        return true;
    }

    bool compare(Contact u,Contact v){
        if(u.i==u.j||v.i==v.j)return false;
        if(u.i==v.i&&u.j==v.j)return conjugate(I(u.a)-v.a,I(u.b)-v.b);
        if(u.i==v.j&&u.j==v.i)return square(I(u.a)-v.b,I(u.b)-v.a);
        return true;
    }

    // The row-group character obstruction is a separate hypothesis.
    bool changes_scale()const{return source!=std::abs(image);}
    bool proves_ea()const{
        if(source==1||std::abs(image)==1)return true;
        if(!reverse)return false;
        I k=(2*first+delta)/source;
        return source==2||k%2==0;
    }
    // Use this only where H=<t,x> is known not to be elementary amenable.
    bool append(const Contact* earlier,int n,Contact u,bool forbid_scale=false){
        if(u.i==u.j)return false;
        for(int i=0;i<n;++i)if(!compare(u,earlier[i]))return false;
        return !proves_ea()&&(!forbid_scale||!changes_scale());
    }
};
}
