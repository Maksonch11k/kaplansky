#pragma once
#include "tail.hpp"
namespace kap {
// At the rank-three Tail entry the marked generators generate the row
// subgroup. A relator z^e S=1 with e=+-1 and z absent from S leaves two
// generators of the same (noncyclic) subgroup. Contradictions in Charts
// lift back to the defining relator and the one or two projected premises.
struct Families65 {
    using U=uint64_t;
    using Key=EquationCache::Key;
    struct Core { U a,b,c; };
    static constexpr int slots=4096;
    std::unique_ptr<Core[]> bank;
    int budget=0,checks=0,projected=0,proved=0,learned=0,reused=0;
    int directSaved=0;
    static int configured(){
        const char* s=std::getenv("KAP_PROJECT65");
        int limit=0;
        if(!s)return 0;
        for(;*s;++s){
            if(*s<'0'||*s>'9')return 0;
            limit=10*limit+(*s-'0');
            if(limit>1000000)return 0;
        }
        return limit==1?65536:limit;
    }
    void report(uint64_t* out)const {
        out[0]+=checks;out[1]+=projected;out[2]+=proved;
        out[3]+=learned;out[4]+=reused;out[5]+=directSaved;
    }
    static int bin(Key k){return EquationCache::index(k)&(slots-1);}
    bool has(Key k)const {
        const auto& e=bank[bin(k)];
        return e.a==k.a&&e.b==k.b&&e.c==k.c;
    }
    bool covered(Key k)const {
        U v[]={k.a,k.b,k.c,k.d,k.e,k.f};
        int n=k.f?6:k.e?5:k.d?4:k.c?3:2;
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            if(has({v[i],v[j]}))return true;
            for(int t=j+1;t<n;++t)if(has({v[i],v[j],v[t]}))return true;
        }
        return false;
    }
    static int unique(Word v){
        unsigned seen=0,twice=0;
        for(int x:v){
            unsigned bit=1u<<std::abs(x);
            twice|=seen&bit;seen|=bit;
        }
        unsigned lone=seen&~twice;
        return lone?__builtin_ctz(lone):0;
    }
    struct Definition {
        int image[20],z,len;
        int rename(int t)const {return t>z?t-1:t< -z?t+1:t;}
        // Read cyclically from the single z. z=S^(-e).
        Definition(Word v,int letter):z(letter),len(v.n-1){
            int at=0;while(std::abs(v[at])!=z)++at;
            for(int i=0;i<len;i++){
                int offset=v[at]>0?at+len-i:at+1+i;
                image[i]=rename(v[at]>0?-v[offset%v.n]:v[offset%v.n]);
            }
        }
        Word apply(Word v,int32_t (&dst)[400])const {
            int m=0;
            auto emit=[&](int x){
                if(m&&dst[m-1]==-x)--m;else dst[m++]=x;
            };
            for(int t:v){
                if(t==z){for(int i=0;i<len;++i)emit(image[i]);}
                else if(t==-z){for(int i=len;i;--i)emit(-image[i-1]);}
                else emit(rename(t));
            }
            return Engine::root({dst,m});
        }
    };
    bool reject(const Engine::Basis& base,Word extra,const Key* cached,Charts& charts){
        if(!cached||base.r!=3||checks>=budget)return false;
        int from=base.n+base.k,count=int(base.words.size())-from;
        if(count<2||count>5)return false;
        ++checks;
        if(bank&&covered(*cached)){++reused;return true;}
        Word w[6];std::copy_n(base.words.data()+from,count,w);w[count]=extra;
        int pivot=-1,letter=0;
        for(int j=count;j>=0;--j){
            if(w[j].n<2||w[j].n>20)return false;
            if(pivot>=0&&w[j].n>=w[pivot].n)continue;
            if(int x=unique(w[j])){pivot=j;letter=x;}
        }
        if(pivot<0)return false;
        ++projected;
        Definition def(w[pivot],letter);
        auto learn=[&](int j,int i=-1){
            ++proved;
            if(count>(i<0?1:2)){
                Key k{};
                if(EquationCache::extend(k,w[pivot],3)&&EquationCache::extend(k,w[j],3)
                   &&(i<0||EquationCache::extend(k,w[i],3))){
                    if(!bank)bank=std::make_unique<Core[]>(slots);
                    bank[bin(k)]={k.a,k.b,k.c};++learned;
                }
            }
            return true;
        };
        Charts::Label labels[5];int n=0,orig[5];
        for(int j=0;j<=count;++j)if(j!=pivot){
            int32_t dst[400]; // At most 20*19 letters before cancellation.
            auto u=def.apply(w[j],dst);
            if(!u.n||u.n>31)continue;
            if(u.n<=4)return learn(j);
            int d=Coverage::label(u);
            if(!d)return learn(j);
            auto a=charts.lookup(u,d);
            for(int x:a.id)if(!x)return learn(j);
            for(int i=0;i<n;++i)if(!Charts::possible(a,labels[i]))return learn(j,orig[i]);
            orig[n]=j;labels[n++]=a;
        }
        return false;
    }
};
}
