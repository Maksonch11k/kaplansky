#pragma once
#include "polynomial.hpp"
namespace kap {
struct Arc64{
    using Power=Polynomial::Power;
    static bool equal(const Power& u,const Power& v){
        return u.len==v.len&&!std::memcmp(u.w,v.w,u.len*sizeof(int32_t));
    }
    static bool hit(const Word* a,int n,const Word* b,int k,int m){
        if(n!=6||m!=12||k<5||k>m)return false;
        unsigned p[6]{},sum=0;
        for(int i=0;i<6;++i){
            if(a[i].n>Polynomial::limit)return false;
            for(int x:a[i])p[i]^=1u<<(unsigned(std::abs(x))%32);
            sum^=p[i];
        }
        Power t,u,v,z;
        for(int i=0;i<6;++i)for(int j=0;j<6;++j)if(i!=j&&(p[i]^p[j])==sum){
            t.set(a[i],a[j],false);
            if(!t.inner())continue;
            t.period=t.inner();
            int h=-1,l=-1;
            for(int q=0;q<6;++q)if(q!=i&&q!=j){
                u.set(a[i],a[q],false);
                int d=t.exponent(u);
                if(d==2)h=q;
                if(d==3)l=q;
            }
            if(h<0||l<0)continue;
            unsigned mask=63^((1u<<i)|(1u<<j)|(1u<<h)|(1u<<l));
            int x=__builtin_ctz(mask),y=__builtin_ctz(mask&(mask-1));
            for(int sign=0;sign<2;++sign,std::swap(x,y)){
                u.set(a[x],a[l],false);v.set(a[i],a[y],false);
                if(!equal(u,v))continue;
                for(int q=0;q<k;++q)if(b[q].n>Polynomial::limit)return false;
                u.set(a[y],a[i],false); // inverse y
                v.set(a[j],a[y],false); // inverse t times y
                for(int d=0;d<k;++d){
                    int q=-1;bool plus=false,last=false;
                    for(int e=0;e<k;++e)if(d!=e){
                        z.set(b[e],b[d],true);
                        if(equal(z,t))plus=true;
                        if(equal(z,u))q=e;
                        if(equal(z,v))last=true;
                    }
                    if(q<0||!plus||!last)continue;
                    for(int e=0;e<k;++e)if(e!=q){
                        z.set(b[q],b[e],true);
                        if(equal(z,t))return true;
                    }
                }
            }
        }
        return false;
    }
};
}
