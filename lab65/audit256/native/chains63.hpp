#pragma once
#include <algorithm>
#include <numeric>

namespace kap {
// Applies only to a *specified* support, never to the presentation
// cache or to the enumeration of cursor choices. See proofs/SUPPORT_RU.md.
struct Chains63 {
    static constexpr int limit=512;
    static constexpr int minimum(int n){
        // Exact size on the other side. Apply the bound in both
        // orientations and round up by augmentation when n is odd.
#ifdef KAP_DERIVED_BOUNDS64
        // proofs/SUPPORT64_RU.md. Independent cycle searches use the old bound.
        int k=n<3?1000000:n==3?38:n==4?16:n==5?14:n<=10?16-n:n<=13?6:n<=15?5:n<=37?4:3;
#else
        int k=n<3?1000000:n==3?19:n==4?14:n<=10?16-n:n<=13?5:n<=18?4:3;
#endif
        return k+((k&n)&1);
    }
    // Arbitrary gaps in P(t)+Q(t)x. For P(t)+xQ(t) require
    // a monomial block. See TWO_COSETS10 and TWO_COSETS12.
    static bool twoCosets(int /*n*/,int m){
#ifndef KAP_DISABLE_DOUBLE12
        if(m==12)return true;
#endif
        return m<=11;
    }
    static bool twoPaths(int n,int m){
#ifndef KAP_DISABLE_DOUBLE12
        // (4,1) by polynomial code 15 and (3,2) by DOUBLE12_RU.md.
        // Leave MapState::twoPaths alone: it numbers the cursor choices.
        if(n==5&&m==12)return true;
#endif
        return m<=10||(n==4&&m<=15);
    }
    static bool longPath(int n,int m){
        return !(m&1)&&m<=16&&m<=2*n;
    }
    // A chain of k terms contributes at most weight(d,k) terms to
    // S_d times its polynomial, computed over F_2.
    static int weight(int d,int k){
        int a=std::min(d,k);
        return (a&1)?std::max(d,k):a;
    }
    struct Paths {
        int lengths[limit],count=0,gcd=0;
        bool build(int n,const int *from,const int *to,int q){
            int next[limit],incoming[limit];
            std::fill_n(next,n,-1);std::fill_n(incoming,n,0);
            for(int i=0;i<q;i++){
                if(next[from[i]]!=-1||incoming[to[i]])return false;
                next[from[i]]=to[i];incoming[to[i]]=1;
            }
            int seen=0;
            for(int i=0;i<n;i++)if(!incoming[i]){
                int k=1;
                for(int j=next[i];j>=0;j=next[j])++k;
                lengths[count++]=k;seen+=k;
                gcd=std::gcd(gcd,k);
            }
            return seen==n; // a nonidentity translation has no cycles
        }
        int bound(int d)const{
            int total=0;
            for(int j=0;j<count;++j)total+=weight(d,lengths[j]);
            return total;
        }
    };
    // This common subset has independent right and left proofs.
    // The external coset proof allows a larger domain on the outside only.
    static bool few(int n,int m,int paths){
        return paths<=1||(paths==2&&twoPaths(n,m));
    }
    // A triple of equal right shifts p->q->r and e->f,
    // a second midpoint v on p->r, and a column contact.
    // The caller verifies the exact sizes and column contact.
    // See proofs/triples64 and proofs/twelve. Only a sufficient pattern.
    template<class Middle>
    static bool twoMidpoints(const int* from,const int* to,Middle other){
        for(int i=0;i<3;i++)for(int j=0;j<3;j++)if(i!=j&&to[i]==from[j]){
            int k=3-i-j;
            int p=from[i],r=to[j];
            unsigned mask=(1u<<p)|(1u<<to[i])|(1u<<r)|(1u<<from[k])|(1u<<to[k]);
            if(__builtin_popcount(mask)==5&&other(p,__builtin_ctz(63u^mask),r))return true;
        }
        return false;
    }
    static bool internal(int n,int m,const Paths& a,const Paths& b){
        if(few(n,m,a.count))return true;
        if(a.count==2&&std::min(a.lengths[0],a.lengths[1])==1&&longPath(n,m))return true;
        // alpha = A S_d, whence A (S_d beta) = 0. Both factors
        // are nonzero and the *exact* size of A is n/d.
        for(int d=2;d<=a.gcd;d++)if(!(a.gcd%d)&&b.bound(d)<minimum(n/d))return true;
        return false;
    }
    static bool outer(int n,int m,const Paths& a){
        if(few(n,m,a.count)||(a.count==2&&twoCosets(n,m)))return true;
        if(a.count==2&&std::min(a.lengths[0],a.lengths[1])==1&&longPath(n,m))return true;
        // alpha = S_d A permits cancelling S_d. Also (S_d alpha)
        // beta = 0 for every d, with nonzero first factor.
        for(int d=2;d<=a.gcd;d++)if(!(a.gcd%d)&&m<minimum(n/d))return true;
        for(int d=2;d<=std::min(n,8);d++)if(a.bound(d)<std::min(n,minimum(m)))return true;
        return false;
    }
};
}
