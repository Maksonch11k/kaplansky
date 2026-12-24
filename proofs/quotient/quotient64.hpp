#pragma once
#include "polynomial.hpp"
namespace kap {
struct Quotient64 {
    using Power=Polynomial::Power;
    // At most 7 * 128 letters in a product.
    struct Scratch {
        int32_t p[7*Polynomial::limit];int h=0;
        void add(int v){if(h&&p[h-1]==-v)--h;else p[h++]=v;}
        void append(Word v,bool inv){
            if(inv){for(int i=v.n;i;)add(-v[--i]);}
            else for(int x:v)add(x);
        }
        bool equal(const Scratch& v)const{return h==v.h&&!std::memcmp(p,v.p,h*sizeof(int32_t));}
    };
    // Verify a literal three-part factorisation. For the inner form,
    // bound the transferred factor by cancelling identical free words.
    static bool transfer(const Power& t,int d,const Word* b,int k,int m,int bound,bool endpoints=false){
        const int size=endpoints?2:d;
        if((m-k)*size>bound)return false;
        for(int i=0;i<k;++i)if(b[i].n>Polynomial::limit)return false;
        Scratch words[36];int count=0;
        for(int i=0;i<k;++i)for(int u=0;u<size;++u){
            int z=endpoints?u*d:u;
            auto& w=words[count];w.h=0;
            for(int j=0;j<z;++j)w.append({t.w,t.len},false);
            w.append(b[i],false);
            int j=0;while(j<count&&!w.equal(words[j]))++j;
            if(j==count)++count;
            else{--count;if(j<count){
                words[j].h=words[count].h;
                std::memcpy(words[j].p,words[count].p,words[j].h*sizeof(int32_t));
            }}
        }
        return count+(m-k)*size<=bound;
    }
    static bool hit(const Word* a,int n,const Word* b,int k,int m,bool inner,bool five12){
        if(!((n==6&&m==12)||(n==7&&m==10))||k<0||k>m)return false;
        if(!inner&&n==6&&!five12)return false;
        unsigned parity[7]{},sum=0;
        for(int i=0;i<n;++i){
            if(a[i].n>Polynomial::limit)return false;
            for(int x:a[i])parity[i]^=1u<<(unsigned(std::abs(x))%32);
            sum^=parity[i];
        }
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            if(n==6&&(parity[i]^parity[j])!=sum)continue;
            Power t;t.set(a[i],a[j],!inner);
            if(!t.inner())continue;
            t.period=t.inner();
            auto exp=[&](int p,int q){
                Power u;u.set(a[p],a[q],!inner);return t.exponent(u);
            };
            auto rem=[&](int third)->int{
                int r[4],h=0;
                for(int v=0;v<n;++v)if(v!=i&&v!=j&&v!=third)r[h++]=v;
                for(int l=1;l<4;++l){
                    int z=std::abs(exp(r[0],r[l]));
                    if(!z||z>3||(n==7&&z!=3))continue;
                    int p=l==1?2:1,q=l==3?2:3;
                    if(std::abs(exp(r[p],r[q]))==(n==6?4-z:3))return z;
                }
                return 0;
            };
            int ok=n==6?rem(-1):0;
            if(n==7)for(int z=0;z<n&&!ok;++z)
                if(z!=i&&z!=j&&(exp(j,z)==1||exp(z,i)==1))ok=rem(z);
            if(ok&&(!inner||transfer(t,n-4,b,k,m,five12?12:10)||
               ((n==7||ok==2)&&transfer(t,n-4,b,k,m,five12?12:10,true))))return true;
        }
        return false;
    }
};
}
