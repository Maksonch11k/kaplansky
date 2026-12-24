#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
namespace small_support {
constexpr int min_exact(int n){
    int k=n<3?1000000:n==3?38:n==4?16:n<=10?16-n:n<=15?5:n<=37?4:3;
    return k+((k&n)&1);
}
// Minimum over nonempty sizes at most n, not the bound for exact n.
constexpr int min_under(int n){
    return n<3?1000000:n==3?38:n==4?16:n==5?12:n<=7?10:n<=9?8:n<=11?6:
           n<=15?5:n<=37?4:3;
}
// Use only with a proven nonconstant integer character on the row group.
// The grades of active columns must be computed in that group.
inline bool reject_grading(int* A,int n,int* B,int k,int m){
    if(!m||m<k||n<1||k<1)return false;
    if(n<2*min_under(m))return true;
    std::sort(A,A+n);
    if(A[0]==A[n-1])return false;
    int least=n,lo=0,hi=0;
    bool even=false;
    for(int i=0;i<n;){
        int j=i+1;while(j<n&&A[j]==A[i])++j;
        if(!i)lo=j-i;
        if(j==n)hi=j-i;
        least=std::min(least,j-i);
        even|=(j-i)&1;
        i=j;
    }
    int L=min_exact(lo),H=min_exact(hi);
    if(m<std::max(L,H)||(even&&(m&1)))return true;
    L+=(L&even);H+=(H&even);
    std::sort(B,B+k);
    if(B[0]==B[k-1]){
        // With only one active grade there may be a solution with one
        // grade per H-coset. In that case every row layer annihilates beta.
        if(least>=min_exact(m))return false;
        // A second grade must exist. If the observed grade becomes an
        // interior grade, all L+H terms at the two ends are additional.
        return m<std::min(L+std::max(k,H),H+std::max(k,L));
    }
    int required=0;
    for(int i=0;i<k;){
        int j=i+1;while(j<k&&B[j]==B[i])++j;
        int need=j-i;
        if(i==0)need=std::max(need,L);
        if(j==k)need=std::max(need,H);
        required+=need+(need&even);
        i=j;
    }
    return required>m;
}

using Mask=uint64_t;
inline int degree(Mask a){return 63-__builtin_clzll(a);}
inline Mask divrem(Mask& a,Mask b){
    int d=degree(b);
    Mask q=0;
    while(a&&degree(a)>=d){
        int diff=degree(a)-d;
        q|=Mask(1)<<diff;
        a^=b<<diff;
    }
    return q;
}
inline Mask gcd(Mask a,Mask b){
    while(b){
        divrem(a,b);
        std::swap(a,b);
    }
    return a;
}
inline int size(Mask w){return __builtin_popcountll(w);}
// A=P(t)+Q(t)x for outer, P(t)+xQ(t) for inner. Independent shifts
// of the two minima are allowed. The cyclic generator must be nontrivial.
inline bool reject_masks(Mask P,Mask Q,bool outer,int m){
    if(!P||!Q||m<1||m>512)return false;
    Mask d=gcd(P,Q);
    Mask a=divrem(P,d),b=divrem(Q,d);
    int w=size(a)+size(b);
    if(!outer)return m*size(d)<min_under(w);
    const int threshold=min_exact(m);
    if(w<threshold)return true;
    // Number of nonzero coefficients after multiplication by 1+t^s.
    for(int s=1;s<=std::max(degree(a),degree(b));s++)
        if(2*(w-size(a&(a>>s))-size(b&(b>>s)))<threshold)return true;
    return false;
}
}
