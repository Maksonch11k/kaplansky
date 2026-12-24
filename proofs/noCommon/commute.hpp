#pragma once
#include "chains63.hpp"
#include "kap_engine.hpp"
namespace kap {
// A lies in two right cosets H a if all anchor differences u a^-1
// generate one abelian group H.  Apply this to B^-1 only at full width.
// Everything in this certificate depends on the support. No algebraic
// cache or persistent ban may be populated with its answer.
struct CommutingCosets {
    static constexpr int limit=32, letters=32;
    struct Diff{
        unsigned alphabet;
        int n,p[letters];
        void put(int x){
            if(n&&p[n-1]==-x)--n;
            else p[n++]=x;
        }
        void set(Word u,Word a,bool dual){
            n=0;
            if(dual){
                for(int i=u.n;i;)put(-u[--i]);
                for(int x:a)put(x);
            }else{
                for(int x:u)put(x);
                for(int i=a.n;i;)put(-a[--i]);
            }
            alphabet=0;
            for(int i=0;i<n;++i)alphabet|=1u<<std::abs(p[i]);
        }
    };
    unsigned plus[limit],minus[limit];
    static int low(unsigned m){return __builtin_ctz(m);}
    bool commute(const Diff& a,const Diff& b)const{
        if(!a.n||!b.n)return true;
        if(a.n==b.n){
            int k=0;
            while(k<a.n&&a.p[k]==b.p[k])++k;
            if(k==a.n)return true;
            k=0;while(k<a.n&&a.p[k]==-b.p[b.n-1-k])++k;
            if(k==a.n)return true;
        }
        if(!(a.alphabet&(a.alphabet-1))){
            int v=low(a.alphabet);
            if(!(b.alphabet&~(plus[v]|minus[v]))){
                int flips=0;
                for(int j=0;j<b.n;++j)flips^=int((minus[v]>>std::abs(b.p[j]))&1);
                if(!flips)return true;
            }
        }
        if(!(b.alphabet&(b.alphabet-1))&&(a.alphabet&(a.alphabet-1)))return commute(b,a);
        for(unsigned s=a.alphabet;s;s&=s-1)
            if(b.alphabet&~plus[low(s)])return false;
        return true;
    }
    bool covered(const Word* w,int n,bool dual)const{
        if(n<3||n>limit)return false;
        for(int i=0;i<n;++i)if(w[i].n>letters/2)return false;
        Diff picked[limit];
        int budget=128;
        auto fill=[&](auto&& self,int i,int count,int second)->bool{
            if(i==n)return true;
            if(--budget<0)return false;
            for(int alt=0;alt<2;alt++){
                if(alt&&second<0)return self(self,i+1,count,i);
                picked[count].set(w[i],w[alt?second:0],dual);
                int j=0;while(j<count&&commute(picked[count],picked[j]))++j;
                if(j==count&&self(self,i+1,count+1,second))return true;
            }
            return false;
        };
        return fill(fill,1,0,-1);
    }
    bool reject(const Engine& e,int n,int m,int k){
        if(e.rank<3||e.rank>=limit)return false;
        const bool rows=n<=limit&&Chains63::twoCosets(n,m);
        const bool cols=k==m&&m<=limit&&Chains63::twoCosets(m,n);
        if(!rows&&!cols)return false;
        bool active=false;
        for(auto w:e.R)if(w.n==4)for(int j=0;j<2;++j){
            int a=w[j],b=w[j+1];
            if(w[j+2]!=-a||std::abs(w[(j+3)&3])!=std::abs(b))continue;
            if(!active){
                for(int i=0;i<=e.rank;++i){plus[i]=1u<<i;minus[i]=0;}
                active=true;
            }
            // a b a^-1 c = 1, so a acts on <b> by the sign of -c/b.
            int v=std::abs(b);unsigned bit=1u<<std::abs(a);
            if(w[(j+3)&3]==b)minus[v]|=bit;
            else plus[v]|=bit;
        }
        if(!active)return false;
        // finish() numbers R densely and may leave the support words
        // in old coordinates. saveBasis() puts them in one alphabet.
        Engine::Basis basis;e.saveBasis(basis,true);
        if(!basis.r||basis.n!=n||basis.k!=k)return false;
        auto w=basis.words.data();
        return (rows&&covered(w,n,false))||(cols&&covered(w+n,m,true));
    }
};
}
