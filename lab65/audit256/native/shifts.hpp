#pragma once
#include "kap_engine.hpp"
#include "chains63.hpp"
namespace kap {
// At rank two the row words contain 1, x, y (the surviving rows).
// To exhibit two right progressions it suffices to TRY x, y, x^-1 y.
// A failure to recognise a pattern has no effect on the search.
class ShiftTest {
    struct Side {
        int lo=0,hi=0,num=0;
        uint64_t bits=0;
        void push(int k){
            if(!num){lo=hi=k;bits=1;}
            else if(k<lo){bits=(lo-k>=64?0:bits<<(lo-k))|1;lo=k;}
            else {if(k-lo<64)bits|=uint64_t(1)<<(k-lo);if(k>hi)hi=k;}
            ++num;
        }
        bool full()const{return hi-lo+1==num;}
        // Order of vanishing at 1 over F_2. Each step computes the
        // coefficients of f(1+x) by the binary binomial transform.
        int order()const{
            uint64_t v=bits;
            v^=(v>>1)&0x5555555555555555ull;
            v^=(v>>2)&0x3333333333333333ull;
            v^=(v>>4)&0x0f0f0f0f0f0f0f0full;
            v^=(v>>8)&0x00ff00ff00ff00ffull;
            v^=(v>>16)&0x0000ffff0000ffffull;
            v^=v>>32;
            int k=0;
            while(v&&!(v&1)){v>>=1;++k;}
            return k;
        }
    };
#ifdef KAP_DERIVED_BOUNDS64
    using Mask=uint64_t;
    static int degree(Mask a){return 63-__builtin_clzll(a);}
    static Mask divrem(Mask& a,Mask b){
        int d=degree(b);
        Mask q=0;
        while(a&&degree(a)>=d){
            int k=degree(a)-d;
            q|=Mask(1)<<k;
            a^=b<<k;
        }
        return q;
    }
    static bool compress64(Mask p,Mask q,bool outer,int n,int m){
        if(!p||!q||!m)return false;
        Mask d=p,r=q;
        while(r){
            divrem(d,r);
            std::swap(d,r);
        }
        if(!outer&&d==1)return false;
        Mask a=divrem(p,d),b=divrem(q,d);
        int w=__builtin_popcountll(a)+__builtin_popcountll(b);
        // Inner form sends the GCD to the second factor. Its weight is
        // bounded by m times the weight of the GCD. No exact size assumed.
        if(!outer)return w<n&&m*__builtin_popcountll(d)<
            std::min(Chains63::minimum(w),Chains63::minimum(w-1));
        // Outer form permits cancellation and further multiplication by
        // 1+t^s. Correlations of each quotient give its resulting weight.
        int threshold=std::min(n,Chains63::minimum(m));
        if(w<threshold)return true;
        if(threshold>4)for(int s=1;s<=std::max(degree(a),degree(b));s++)
            if(2*(w-__builtin_popcountll(a&(a>>s))-__builtin_popcountll(b&(b>>s)))<threshold)return true;
        return false;
    }
#endif
    template<bool mixed,bool reverse=false>
    static bool attempt(int n,int m,int x,int y,const Word* a,const Word* b,int k){
        Side left,right;
        for(int p=0;p<n;p++){
            Word w=a[p];
            if(!w.n){left.push(0);continue;}
            auto letter=[&](int i){return w[reverse?w.n-1-i:i];};
            if constexpr(!mixed){
                int first=letter(0)==y;
                if(first<w.n&&std::abs(letter(first))!=x)return false;
                for(int t=first+1;t<w.n;t++)if(letter(t)!=letter(first))return false;
                (first?right:left).push(w.n==first?0:(letter(first)>0?w.n-first:first-w.n));
            }else{
                // Either (x^-1 y)^d or x (x^-1 y)^d, freely reduced.
                const bool odd=letter(0)>0;
                if((w.n&1)!=int(odd))return false;
                const bool pos=odd?letter(0)==y:letter(0)==-x;
                const int u=pos?-x:-y,v=pos?y:x;
                for(int t=0;t<w.n;t++)if(letter(t)!=((t+odd)&1?v:u))return false;
                (odd?right:left).push(pos?(w.n+1)/2:-(w.n/2));
            }
        }
        if(!left.num||!right.num)return false;
        // A translate of exactly the same polynomial factors through
        // a binomial. Compare all coefficients, not merely their hashes.
        if(left.hi-left.lo<64&&right.hi-right.lo<64&&left.bits==right.bits)return true;
        if constexpr(reverse){
            // P(t)+Q(t)x. Both left blocks force >=4 H-cosets in beta
            // and >=8 terms. Odd beta additionally forces equal orders.
            if(Chains63::twoCosets(n,m)||(left.full()&&right.full()&&(Chains63::twoPaths(n,m)||
               (std::min(left.num,right.num)==1&&Chains63::longPath(n,m)))))return true;
            if((m&1)&&left.hi-left.lo<64&&right.hi-right.lo<64&&
               left.order()!=right.order())return true;
            if constexpr(mixed){x=-x;y=-y;} // t is y x^-1, up to inversion
        }else if(left.full()&&right.full()){
            if(Chains63::twoPaths(n,m)||
               (std::min(left.num,right.num)==1&&Chains63::longPath(n,m)))return true;
        }
        // With a monomial on one side, transfer it to the other
        // by translation and apply the same test for an outer shift.
        if(Chains63::twoCosets(n,m)&&(left.num==1||right.num==1))return true;
#ifdef KAP_DERIVED_BOUNDS64
        if(left.hi-left.lo<64&&right.hi-right.lo<64&&
           compress64(left.bits,right.bits,reverse,n,m))return true;
#endif
        if(k+4<=m || k>32)return false;
        // In the actual group two cosets may merge but never split.
        // Count distinct formal H b_i, allowing every unseen column to
        // form a new class. For t=x^-1 y use the four-colour test below
        // only for powers forming a prefix, a sufficient comparison.
        Word seen[4];int count=m-k,used=0;
        for(int i=0;i<k;i++){
            Word w=b[i];
            if constexpr(!mixed){
                while(w.n&&std::abs(w[0])==x){++w.p;--w.n;}
            }else{
                while(w.n>=2&&((w[0]==-x&&w[1]==y)||(w[0]==-y&&w[1]==x))){
                    w.p+=2;w.n-=2;
                }
            }
            int j=0;
            while(j<used&&(seen[j].n!=w.n||(w.n&&std::memcmp(seen[j].p,w.p,w.n*sizeof(*w.p)))))++j;
            if(j==used){
                if(++count>=4)return false;
                seen[used++]=w;
            }
        }
        return true;
    }
public:
    static bool reject(int n,int m,int active,const Engine& e){
        if(e.rank!=2||n<4)return false;
        auto a=e.rows();
        int x=0,y=0;
        for(int p=1;p<n;p++)if(a[p].n==1&&a[p][0]>0){
            if(!x)x=a[p][0];
            else if(!y)y=a[p][0];
            else return false;
        }
        if(!y||x==y)return false;
        return attempt<false>(n,m,x,y,a,e.columns(),active)
            || attempt<false>(n,m,y,x,a,e.columns(),active)
            || attempt<true>(n,m,x,y,a,e.columns(),active);
    }
    static bool left(int n,int m,int active,const Engine& e){
        if(e.rank!=2||n<4)return false;
#ifdef KAP_DERIVED_BOUNDS64
        if(m>=Chains63::minimum(3))
#endif
        if(!Chains63::twoCosets(n,m)&&!Chains63::twoPaths(n,m)&&!Chains63::longPath(n,m)&&
           ((n&1)||(!(m&1)&&active+4<=m)))return false;
        const auto* a=e.rows();
        int x=0,y=0;
        for(int p=1;p<n;p++)if(a[p].n==1&&a[p][0]>0){
            if(!x)x=a[p][0];
            else if(!y)y=a[p][0];
            else return false;
        }
        if(!y||x==y)return false;
        return attempt<false,true>(n,m,x,y,a,e.columns(),active)
            || attempt<false,true>(n,m,y,x,a,e.columns(),active)
            || attempt<true,true>(n,m,x,y,a,e.columns(),active);
    }
};
}
