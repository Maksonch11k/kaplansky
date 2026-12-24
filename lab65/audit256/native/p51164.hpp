#pragma once
#include "polynomial.hpp"
namespace kap {
struct P51164 {
    using Power=Polynomial::Power;
    static bool hit(const Word* a,int n,int m){
        if(n!=7||m!=10)return false;
        unsigned p[7]{},sum=0;
        for(int i=0;i<7;i++){
            if(a[i].n>Polynomial::limit)return false;
            for(int x:a[i])p[i]^=1u<<(unsigned(std::abs(x))%32);
            sum^=p[i];
        }
        int eligible=0;
        for(unsigned v:p)eligible+=v==sum;
        if(eligible<3)return false;
        Power t,u;
        // E0, E1 are the first two points of the progression.
        for(int i=0;i<7;++i)if(p[i]==sum)for(int j=0;j<7;++j)if(i!=j){
            t.set(a[i],a[j],false);
            if(!t.inner())continue;
            t.period=t.inner();
            int idx[5]={i,j,-1,-1,-1};
            for(int h=0;h<7;++h)if(h!=i&&h!=j){
                if(p[h]!=p[i]&&p[h]!=p[j])continue;
                u.set(a[i],a[h],false);
                int d=t.exponent(u);
                if(d>=2&&d<=4)idx[d]=h;
            }
            if(idx[2]<0||idx[3]<0||idx[4]<0)continue;
            unsigned mask=127;
            for(int h:idx)mask^=1u<<h;
            int x=__builtin_ctz(mask),y=__builtin_ctz(mask&(mask-1));
            // XY=t^4 after translation by E0^-1.
            for(int rev=0;rev<2;++rev){
                t.set(a[x],a[idx[4]],false);
                u.set(a[i],a[y],false);
                if(t.len==u.len&&!std::memcmp(t.w,u.w,t.len*sizeof(int32_t)))return true;
                std::swap(x,y);
            }
        }
        return false;
    }
    static bool reject(const Engine::Basis& a,int n,int m){
        return a.n==n&&hit(a.words.data(),n,m);
    }
};
}

