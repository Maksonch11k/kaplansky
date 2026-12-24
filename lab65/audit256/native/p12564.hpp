#pragma once
#include "polynomial.hpp"
namespace kap {
struct P12564 {
    using Power=Polynomial::Power;
    static bool hit(const Word* a,int n,int m){
        if(n!=6||m!=12)return false;
        unsigned sum=0;
        for(int i=0;i<6;i++){
            if(a[i].n>Polynomial::limit)return false;
            for(int x:a[i])sum^=1u<<(unsigned(std::abs(x))%32);
        }
        if(sum)return false;
        Power t,u;
        for(int i=0;i<6;++i)for(int j=0;j<6;++j)if(i!=j){
            t.set(a[i],a[j],false);
            if(!t.inner())continue;
            t.period=t.inner();
            int y=-1,z=-1;
            for(int h=0;h<6;++h)if(h!=i&&h!=j){
                u.set(a[i],a[h],false);
                int d=t.exponent(u);
                if(d==2)y=h;
                if(d==5)z=h;
            }
            if(y<0||z<0)continue;
            int first=-1;
            for(int h=0;h<6;++h)if(h!=i&&h!=j&&h!=y&&h!=z){
                if(first<0)first=h;
                else u.set(a[first],a[h],false);
            }
            if(std::abs(t.exponent(u))==4)return true;
        }
        return false;
    }
    static bool reject(const Engine::Basis& a,int n,int m){
        return a.n==n&&hit(a.words.data(),n,m);
    }
};
}

