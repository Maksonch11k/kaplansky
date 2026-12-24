#pragma once
#include "kap_engine.hpp"
#include "polynomial_data.hpp"
#include "chains63.hpp"
#include <numeric>
namespace kap {
// Normalize all but one term to powers of the same element. This test
// applies to either support (reverse and invert for the other factor).
// See proofs/POLYNOMIAL_RU.md. Only a *positive* proof is used.
struct Polynomial {
    static constexpr int limit=128;
    int hits=0,estimates=0;
    // The overlap of two different translates of the exponent set is
    // at most lambda. At each coefficient cancelling pairs can remove
    // at most twice the number of pairwise intersections.
    static bool sparse(const int* p,int count,int width,int m){
        if(m>=2*(count+1)||width>2*limit)return false;
        int hist[2*limit+1]{},lambda=0;
        for(int i=1;i<count;i++)for(int j=0;j<i;j++)
            lambda=std::max(lambda,++hist[p[i]-p[j]]);
        for(int s=1;s+2<=m/2;s++){
            if(2*(s+std::max(2,s*(count-lambda*(s-1))))<=m)return false;
        }
        return true;
    }
    bool bound(int* p,int count,int m){
        std::sort(p,p+count);
        int g=0;
        for(int i=1;i<count;i++){
            int d=p[i]-p[i-1];
            if(!d)return false;
            g=std::gcd(g,d);
        }
        if(!g)return false;
        // Any cyclic polynomial plus a monomial.
        if(Chains63::twoCosets(count+1,m)){++estimates;return true;}
        const int low=p[0];
        for(int i=0;i<count;i++)p[i]=(p[i]-low)/g;
        int width=p[count-1];
        if(width==count-1&&Chains63::longPath(count+1,m)){++estimates;return true;}
        if(sparse(p,count,width,m)){++estimates;return true;}
        if(width>5)return false;
        int forward=0,reverse=0;
        for(int i=0;i<count;i++){
            forward|=1<<p[i];reverse|=1<<(width-p[i]);
        }
        int code=std::min(forward,reverse);
        for(auto& row:polynomialBounds)if(code==row[0]&&m<row[1]){
            ++hits;return true;
        }
        return false;
    }
    struct Power {
        int32_t w[2*limit];int len=0,offset=0,period=0;
        // The primitive root of a cyclically reduced word is literal,
        // with no inference about uniqueness of roots in the quotient.
        void push(int x){
            if(len&&w[len-1]==-x)--len;else w[len++]=x;
        }
        void set(Word a,Word b,bool dual){
            len=offset=0;
            if(dual){
                for(int v:a)push(v);
                for(int i=b.n;i;)push(-b[--i]);
            }else{
                for(int i=a.n;i;)push(-a[--i]);
                for(int v:b)push(v);
            }
            while(2*offset<len&&w[offset]==-w[len-offset-1])++offset;
        }
        int inner()const{return len-2*offset;}
        void prepare(){
            period=inner();
            for(int i=1;2*i<=inner();i++)if(inner()%i==0&&
               !std::memcmp(w+offset,w+offset+i,(inner()-i)*sizeof(int32_t))){
                period=i;break;
            }
        }
        int exponent(const Power& v)const{
            if(v.offset!=offset||!v.inner()||v.inner()%period||
               (offset&&std::memcmp(w,v.w,offset*sizeof(int32_t))))return 0;
            const bool pos=v.w[offset]==w[offset];
            for(int i=0;i<v.inner();i++){
                int h=i%period;
                if(v.w[offset+i]!=(pos?w[offset+h]:-w[offset+period-1-h]))return 0;
            }
            return (pos?1:-1)*(v.inner()/period);
        }
    };
    bool check(const Word* a,int n,int m,bool dual=false){
        if(n<4||n>limit||(m>16&&m>=2*n))return false;
        for(int j=0;j<n;j++)if(a[j].n>limit)return false;
        // One of rows 0,1 is a member of the progression. Among the
        // first three rows at least one other row belongs to it too.
        int p[limit];Power ref,v;
        for(int i=0;i<2;++i)for(int j=i+1;j<3;++j){
            ref.set(a[i],a[j],dual);
            if(!ref.inner())continue;
            ref.prepare();
            int size=1,missing=0;p[0]=0;
            for(int z=0;z<n;z++)if(z!=i){
                v.set(a[i],a[z],dual);
                int t=ref.exponent(v);
                if(t)p[size++]=t;
                else if(++missing>1)break;
            }
            if(size==n-1&&bound(p,size,m))return true;
        }
        return false;
    }
};
}
