#pragma once
#include "polynomial.hpp"
namespace kap {
struct P43764 {
    using Power=Polynomial::Power;
    static int shape(const Word* a,int n,int m){
        if(n!=7||m!=10)return 0;
        unsigned p[7]{},sum=0;
        for(int i=0;i<7;i++){
            if(a[i].n>Polynomial::limit)return 0;
            for(int x:a[i])p[i]^=1u<<(unsigned(std::abs(x))%32);
            sum^=p[i];
        }
        Power t,u;
        // The odd part xQ starts at a[i], whose parity is the sum of all rows.
        for(int i=0;i<7;++i)if(p[i]==sum)for(int j=0;j<7;++j)if(i!=j){
            t.set(a[i],a[j],false);
            if(!t.inner())continue;
            t.period=t.inner();
            for(int h=0;h<7;++h)if(h!=i&&h!=j){
                if(p[h]!=p[i]&&p[h]!=p[j])continue;
                u.set(a[i],a[h],false);
                int q=t.exponent(u);
                if(q!=2&&q!=3)continue;
                int first=-1,lo=0,coeffs[4]{},count=0;
                for(int l=0;l<7;++l)if(l!=i&&l!=j&&l!=h){
                    if(first<0){first=l;count=1;continue;}
                    u.set(a[first],a[l],false);
                    int d=t.exponent(u);
                    if(!d||d< -4||d>4)break;
                    coeffs[count++]=d;lo=std::min(lo,d);
                }
                if(count!=4)continue;
                int mask=0;for(int d:coeffs)mask|=1<<(d-lo);
                if(q==3&&mask==15)return 15;
                if(q==2&&mask==23)return 23;
            }
        }
        return 0;
    }
    static bool hit(const Word* a,int n,int m){return shape(a,n,m)!=0;}
    static bool reject(const Engine::Basis& a,int n,int m){
        return a.n==n&&hit(a.words.data(),n,m);
    }
};
}

