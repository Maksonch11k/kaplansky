#pragma once
#include "kap_engine.hpp"
#include "chains63.hpp"
namespace kap {
struct Subgroup64 {
    // A cyclic rotation x t X t^(-s) witnesses a solvable subgroup.
    // Either letter can occur with either sign.
    struct Rule {
        int x,t;
        bool abelian;
        bool parse(Word w){
            if(w.n<4||w.n>32)return false;
            for(int i=0;i<w.n;++i){
                if(w[i]!=-w[(i+2)%w.n])continue;
                int u=w[(i+1)%w.n],v=w[(i+3)%w.n];
                x=std::abs(w[i]);t=std::abs(u);
                if(!x||!t||x==t||std::abs(v)!=t)continue;
                int j=4;
                while(j<w.n&&w[(i+j)%w.n]==v)++j;
                if(j!=w.n)continue;
                abelian=w.n==4&&u==-v;
                return true;
            }
            return false;
        }
        bool inside(int a)const{return std::abs(a)==x||std::abs(a)==t;}
        template<bool inv>
        bool side(const Word* a,int known,int n,int m)const{
            if(n-known>1||m>12)return false;
            Word remainder{};
            int outside=n-known,lo=0,hi=0,nlo=0,nhi=0;
            for(int i=0;i<known;i++){
                Word w=a[i];int height=0;
                while(w.n){
                    const int u=inv?w[w.n-1]:w[0];
                    if(!inside(u))break;
                    if(std::abs(u)==x)height+=(u>0?1:-1);
                    if(!inv)++w.p;
                    --w.n;
                }
                if(w.n){
                    if(++outside>1){
                        if(!abelian||w.n!=remainder.n||
                            std::memcmp(w.p,remainder.p,w.n*sizeof(*w.p)))return false;
                    }else remainder=w;
                    continue;
                }
                if(!nlo||height<lo){lo=height;nlo=0;}
                if(!nhi||height>hi){hi=height;nhi=0;}
                nlo+=height==lo;nhi+=height==hi;
            }
            if(!outside)return true;
            if(abelian)return Chains63::twoCosets(n,m);
            return m<=11&&(n&1)&&lo<hi&&(nlo>1||nhi>1);
        }
    };
    static int reject(const Engine::Basis& base,int n,int m){
        if(!base.r||base.n!=n||base.k>m)return 0;
        for(int i=n+base.k;i<int(base.words.size());++i){
            Rule h;
            if(!h.parse(base.words[i]))continue;
            if(h.side<false>(base.words.data(),n,n,m))return h.abelian?1:2;
            if(h.side<true>(base.words.data()+n,base.k,m,n))return h.abelian?3:4;
        }
        return 0;
    }
};
}
