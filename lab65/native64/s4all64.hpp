#pragma once
#include "polynomial.hpp"
namespace kap {
struct S4All64 {
    using Power=Polynomial::Power;
    static bool hit(const Word* a,int n,int m){
        if(n!=6||m!=12)return false;
        unsigned p[6]{},sum=0;
        for(int i=0;i<6;i++){
            if(a[i].n>Polynomial::limit)return false;
            for(int x:a[i])p[i]^=1u<<(unsigned(x<0?-x:x)%32);
            sum^=p[i];
        }
        Power t,u;
        // Examine an end segment of the progression in both directions.
        for(int i=0;i<6;++i)for(int j=i+1;j<6;++j){
            if((p[i]^p[j])!=sum)continue;
            t.set(a[i],a[j],false);
            if(!t.inner())continue;
            t.period=t.inner();
            unsigned mask=(1u<<i)|(1u<<j);
            int even=-1,odd=-1;
            for(int z=0;z<6;++z)if(!(mask&(1u<<z))){
                u.set(a[i],a[z],false);
                int d=t.exponent(u);
                if(d==2)even=z;
                if(d==3)odd=z;
                if(d==-1)even=z;
                if(d==-2)odd=z;
            }
            if(even<0||odd<0)continue;
            u.set(a[even],a[odd],false);
            if(std::abs(t.exponent(u))!=1)continue;
            mask|=(1u<<even)|(1u<<odd);
            int first=-1;
            for(int z=0;z<6;++z)if(!(mask&(1u<<z))){
                if(first<0)first=z;
                else u.set(a[first],a[z],false);
            }
            if(std::abs(t.exponent(u))==3)return true;
        }
        return false;
    }
    static bool hit(const Word* a,int n,const Word*,int,int m){
        return hit(a,n,m);
    }
    static bool reject(const Engine::Basis& a,int n,int m){
        return a.n==n&&hit(a.words.data(),n,m);
    }
};
}

