#pragma once
#include "chains63.hpp"
#include "witness64.hpp"
#include <cstdint>
#include <algorithm>
namespace kap {
// Relative powers of one infinite-order element, one component at a
// time. A component can meet the same actual orbit as another component.
// Factorisation and upper bounds are valid before they are combined.
struct GapBlocks64 {
    using U=uint64_t;
    static constexpr int limit=32;
    int n,blocks,part[limit],pos[limit];
    explicit GapBlocks64(int count):n(count),blocks(count){
        for(int i=0;i<n;++i){part[i]=i;pos[i]=0;}
    }
    // Return true for a contradiction only.
    bool add(int a,int b,int d){
        int delta=pos[a]+d-pos[b],x=part[a],y=part[b];
        if(x==y)return delta!=0;
        for(int i=0;i<n;++i)if(part[i]==y){part[i]=x;pos[i]+=delta;}
        --blocks;
        return false;
    }
    // Polynomials over F2. Both the dividend and the divisor use
    // exponents 0..62. Returns the remainder, and writes the quotient.
    static U divmod(U p,U f,U& q){
        q=0;
        const int offset=__builtin_clzll(f);
        while(p){
            int d=offset-__builtin_clzll(p);
            if(d<0)break;
            p^=f<<d;
            q|=U(1)<<d;
        }
        return p;
    }
    // Called only for a proven t,t^2 row triple and at least one
    // t-contact in the opposite support. See proofs/progression64.
    bool fewBlocks(int rows)const{return rows==5&&n==12&&blocks<=4;}
    static int divide(U p,int d){
        if(d<2||d>63)return -1;
        U q;
        return divmod(p,(U(1)<<d)-1,q)?-1:__builtin_popcountll(q);
    }
    static U gcd(U p,U f){
        U q;
        while(f){U r=divmod(p,f,q);p=f;f=r;}
        return p;
    }
    // |S_len P| is also |S_len reciprocal(P)|. For len<=32 and
    // deg(P)<=62 the product fits in 94 bits on both targets.
    static int productWeight(U f,int len){
        __uint128_t v=f,r=0;
        for(int i=0;i<len;i++){r^=v;v<<=1;}
        return __builtin_popcountll(U(r))+__builtin_popcountll(U(r>>64));
    }
    static bool factor(const Chains63::Paths& a,const U* p,int k,U f){
        // S_d was tested already.
        if(!(f&(f+1)))return false;
        int u=0;
        for(int i=0;i<a.count;++i)u+=productWeight(f,a.lengths[i]);
        int lower=std::min(Chains63::minimum(u),Chains63::minimum(u-1));
        if(k>=lower)return false;
        int w=0;
        for(int i=0;i<k;++i){
            U q;
            if(divmod(p[i],f,q))return false;
            w+=__builtin_popcountll(q);
            if(w>=lower)return false;
        }
        return true;
    }
    static bool common(const Chains63::Paths& a,const U* p,int k){
        U g=p[0];
        for(int i=1;i<k&&g>1;++i)g=gcd(g,p[i]);
        if(g<=3)return false;
        if(factor(a,p,k,g))return true;
        const int degree=63-__builtin_clzll(g);
        const U end=U(1)<<std::min(8,degree/2+1);
        for(U f=3;f<end;f+=2){
            U q;
            if(!divmod(g,f,q)&&(factor(a,p,k,f)||factor(a,p,k,q)))return true;
        }
        return false;
    }
    bool impossible(const Chains63::Paths& a)const{
        int origin[limit],k=0,minDegree=63;
        U poly[limit]{};
        for(int i=0;i<n;++i)origin[i]=1000;
        for(int i=0;i<n;++i)origin[part[i]]=std::min(origin[part[i]],pos[i]);
        for(int i=0;i<n;++i){
            int z=pos[i]-origin[part[i]];
            if(z>=63)return false;
            U v=U(1)<<z;
            if(poly[part[i]]&v)return true;
            poly[part[i]]|=v;
        }
        for(int i=0;i<n;++i)if(poly[i]){
            minDegree=std::min(minDegree,63-__builtin_clzll(poly[i]));
            poly[k++]=poly[i];
        }
        for(int d=2;d<=minDegree+1;d++){
            int u=a.bound(d);
            int lower=std::min(Chains63::minimum(u),Chains63::minimum(u-1));
            if(k>=lower||n>d*(lower-1))continue;
            int w=0;
            for(int i=0;i<k&&w<lower;i++){
                int h=divide(poly[i],d);
                w=h<0?lower:w+h;
            }
            if(w<lower)return true;
        }
        return minDegree>1&&common(a,poly,k);
    }
};

// A = S_j(t) + x S_k(t) + y after a common left translation.
// Test only the cases with an independent non-EA result.
struct ContactRows64 {
    static constexpr int limit=Chains63::limit;
    struct Paths {
        int component[limit],power[limit],len[limit],count=0;
        bool build(int n,const int *from,const int *to,int q){
            int next[limit];bool in[limit];
            std::fill_n(in,n,false);std::fill_n(next,n,-1);
            for(int i=0;i<q;i++){
                if(next[from[i]]>=0||in[to[i]])return false;
                next[from[i]]=to[i];in[to[i]]=true;
            }
            int seen=0;
            for(int i=0;i<n;i++)if(!in[i]){
                int h=0;
                for(int p=i;p>=0;p=next[p]){
                    component[p]=count;power[p]=h++;
                }
                len[count++]=h;
                seen+=h;
            }
            return seen==n;
        }
    };
    static bool allowed(int m,int j,int k,int known){
        if(m==10)return j+k>=4;
        if(m!=12)return false;
        return (k==1&&(j==3||j==4))||(j==3&&k==2)||(j==2&&k==2&&known>0);
    }
    template<class Pairs>
    static bool reject(int n,int m,const int* af,const int* at,int q,
                       const int* bf,const int* bt,int e,Pairs pairs){
        if(q!=n-3||!e||n<5||!(m==10||(m==12&&n<=6)))return false;
        Paths a,b;
        // The labels of the second factor represent its inverses.
        if(!a.build(n,af,at,q)||!b.build(m,bt,bf,e))return true;
        if(a.count!=3)return false;
        int ids[]={0,1,2};
        std::sort(ids,ids+3,[&](int i,int j){return a.len[i]>a.len[j];});
        int first=ids[0],j=a.len[first],k=a.len[ids[1]];
        // For 3+2+2 a single confirmed column contact suffices. The
        // extra proof at exactly one contact is in proofs/p322b.
        bool threePairs=m==10&&j==3&&k==2&&a.len[ids[2]]==2;
        if(!threePairs&&(a.len[ids[2]]!=1||!allowed(m,j,k,e)))return false;
        // One genuine shift is sufficient for the rectangle even if
        // the other t-pairs in B are still unknown (proofs/four).
        if(m==12&&j==2&&k==2)return true;
        // For 3+2+1 the singleton needs its own non-EA theorem (p312).
        bool both=k==1||threePairs||(m==12&&j==3&&k==2&&a.len[ids[2]]==1&&e>=5);
        for(int t=1;t<=(both?2:1);++t){
            int second=ids[t],used=0;
            chain_witness::State state{};
            chain_witness::Contact contacts[48];
            for(int i=0;i<n&&used<48;i++)if(a.component[i]==first)
                for(int l=0;l<n&&used<48;l++)if(a.component[l]==second){
                    if(pairs(i,l,[&](int u,int v){
                        if(used==48)return false;
                        // A_i^-1 A_l = B_u B_v^-1, hence A_l B_v = A_i B_u.
                        chain_witness::Contact z{b.component[v],b.component[u],
                             b.power[v]+a.power[l],b.power[u]+a.power[i]};
                        if(!state.append(contacts,used,z))return true;
                        contacts[used++]=z;return false;
                    }))return true;
                }
        }
        return false;
    }
};
}
