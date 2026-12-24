#define KAP_DERIVED_BOUNDS64 1
#include "gaps64.hpp"
#include <cassert>
#include <random>
#include <iostream>
#include <vector>
#include <array>
using namespace kap;
using U=uint64_t;
static U byConstant(U p,U f){
    U q=0;
    for(int i=0;p&&i<64;i++){
        if(p&1){q|=U(1)<<i;p^=f;}
        p>>=1;
    }
    return p?0:q;
}
// A has chain lengths 3,1,1. Enumerate every monic nonconstant
// divisor directly, from the low bit up, without a gcd or degree split.
static bool independent(const std::vector<U>& p,bool series){
    U low=*std::min_element(p.begin(),p.end());
    for(U f=3;f<(U(1)<<(64-__builtin_clzll(low)));f+=2){
        if(series&&(f&(f+1)))continue;
        int w=0;
        for(U x:p){
            U q=byConstant(x,f);
            if(!q){w=0;break;}
            w+=__builtin_popcountll(q);
        }
        int u=2*__builtin_popcountll(f)+__builtin_popcountll(f^(f<<1)^(f<<2));
        if(w&&w<std::min(Chains63::minimum(u),Chains63::minimum(u-1)))return true;
    }
    return false;
}
static void checkGaps(){
    constexpr int n=18;
    for(int count:{11,12,13})for(int rows:{4,5,6})for(int k:{2,3,4,5,6}){
        GapBlocks64 set(count);
        for(int i=0;i<count-k;i++)assert(!set.add(i,i+1,1+(i%2)));
        assert(set.blocks==k&&set.fewBlocks(rows)==(rows==5&&count==12&&k<=4));
    }
    int checked=0;
    for(int d=2;d<=10;d++){
        std::vector<int> oracle(1<<n,-1);
        for(unsigned q=1;q<(1u<<(n+1-d));q++){
            unsigned p=0;for(int j=0;j<d;j++)p^=q<<j;
            assert(oracle[p]==-1);oracle[p]=__builtin_popcount(q);
        }
        for(unsigned p=1;p<(1u<<n);p++){
            auto a=GapBlocks64::divide(p,d);
            assert(a==oracle[p]);
            ++checked;
        }
    }
    std::cout<<checked<<" polynomial divisions checked\n";
    std::mt19937 rnd(38201);
    int edges[11];for(int i=0;i<11;i++)edges[i]=i;
    Chains63::Paths a;
    int from[]={0,1},to[]={1,2};
    assert(a.build(5,from,to,2));
    int hits=0,added=0;
    for(unsigned f=1;f<256;f+=2)for(unsigned p=1;p<4096;++p){
        U q,r=GapBlocks64::divmod(p,f,q);
        assert((!r?q:0)==byConstant(p,f));
        if(p<33){
            U product=0;for(int i=0;i<int(p);i++)product^=U(f)<<i;
            assert(GapBlocks64::productWeight(f,p)==__builtin_popcountll(product));
        }
    }
    for(unsigned i=0;i<10000;i++){
        U f=U(rnd())<<30|1|rnd();
        int len=rnd()%32+1,weight=0;
        for(int j=0;j<94;j++){
            int t=0;for(int h=0;h<len;h++)if(j>=h&&j-h<63)t^=int(f>>(j-h)&1);
            weight+=t;
        }
        assert(GapBlocks64::productWeight(f,len)==weight);
    }
    for(int gaps=0;gaps<2048;gaps++){
        unsigned long long m=1;
        for(int i=0;i<11;i++)m=(m<<(1+(gaps>>i&1)))|1;
        int expected=0;
        for(int d=2;d<25;d++){
            int u=a.bound(d),threshold=std::min(Chains63::minimum(u),Chains63::minimum(u-1));
            int w=GapBlocks64::divide(m,d);
            if(w>0&&w<threshold)expected=1;
        }
        if(!expected){expected=1;++added;} // One cyclic orbit, factor m itself.
        hits+=expected;
        for(int rev=0;rev<2;rev++){
            GapBlocks64 b(12);
            std::shuffle(edges,edges+11,rnd);
            for(int i:edges)assert(!b.add(i+rev,i+1-rev,1+(gaps>>i&1)));
            assert(b.blocks==1&&b.impossible(a)==bool(expected));
            assert(b.add(0,11,1));
        }
    }
    assert(hits==2048&&added>0);
    std::cout<<hits<<" cyclic profiles, 4096 joins with reflection\n";
    hits=added=0;
    for(int test=0;test<8192;test++){
        // Two, three or four components and a total of 12 points.
        int k=2+test%3;
        std::vector<U> p(k,1);
        for(int i=k;i<12;i++){
            int h=rnd()%k;
            while(p[h]>=512)h=(h+1)%k;
            p[h]=(p[h]<<(1+(rnd()&1)))|1;
        }
        GapBlocks64 b(12);
        int z=0;
        for(U x:p){
            int base=z++;
            for(int j=1;x>>j;++j)if(x>>j&1)assert(!b.add(base,z++,j));
        }
        assert(z==12&&b.blocks==k);
        bool yes=independent(p,false);
        assert(b.impossible(a)==yes);
        hits+=yes;
        if(yes&&!independent(p,true))++added;
    }
    assert(hits>0&&hits<8192&&added>0);
    std::cout<<hits<<" exclusions out of 8192, "<<added<<" extra factors\n";
}
static void checkWitness(){
    for(int j=1;j<=256;++j)for(int k=1;k<=j;k++){
        assert(ContactRows64::allowed(10,j,k,1)==(j+k>=4));
        assert(!ContactRows64::allowed(14,j,k,1));
    }
    using namespace chain_witness;
    State z; Contact a[]={{0,1,1,1},{0,1,3,5}};
    assert(z.append(a,0,a[0]));assert(z.append(a,1,a[1]));
    assert(z.source==2&&z.image==4&&z.changes_scale());
    assert(!z.append(a,2,{0,1,5,8}));
    State w;assert(w.square(4,5));assert(w.square(5,6)&&w.proves_ea());assert(!w.square(5,7));
    State x;assert(!x.append(a,0,{1,1,5,9}));
    int af[]={0,1},at[]={1,2},bf[]={1,3},bt[]={0,2};
    for(int m:{10,12,14})for(int kind:{0,1}){
        bool cut=ContactRows64::reject(5,m,af,at,2,bf,bt,2,[&](int i,int j,auto test){
            if(j!=3||i!=0)return false;
            return test(2,0)||(kind&&test(3,1));
        });
        assert(cut==(m!=14&&kind));
    }
    int src[]={0,1,3,5},dst[]={1,2,4,6};
    for(int m:{10,12,14})for(int count:{0,1,2})for(int row:{3,5})for(int same:{0,1}){
        bool cut=ContactRows64::reject(7,m,src,dst,4,bf,bt,count,[&](int i,int j,auto test){
            return i==0&&j==row&&test(same?1:2,0);
        });
        assert(cut==(m==10&&count>=1&&same));
    }
    int from[]={1,3,5,7,9,11},to[]={0,2,4,6,8,10};
    for(int count:{0,1,4,5,6})for(int row:{3,5})for(int same:{0,1}){
        bool cut=ContactRows64::reject(6,12,src,dst,3,from,to,count,[&](int i,int j,auto test){
            return i==0&&j==row&&test(same?1:2,0);
        });
        assert(cut==(same&&count&&(row==3||count>=5)));
    }
    std::cout<<"contacts, powers and size limits OK\n";
}
int main(){checkGaps();checkWitness();}
