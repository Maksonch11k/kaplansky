#define KAP_DERIVED_BOUNDS64 1
#include "map_state.hpp"
#include "differences.hpp"
#include <iostream>
#include <algorithm>
#include <cassert>
#include <array>
using namespace kap;
static void checkForms(){
    std::array<int,7> row{0,1,2,3,4,5,6};
    int checked=0;
    do{
        int image[7];for(int i=0;i<7;++i)image[row[i]]=i;
        for(int variant=0;variant<7;++variant){
            int d[7][7]{};
            auto set=[&](int a,int b,int z){d[a][b]=z;d[b][a]=-z;};
            set(0,1,1);set(1,2,1);
            if(variant>1){set(0,3,2);set(3,2,2);}
            if(variant==0){set(0,4,4);set(1,3,4);set(5,0,3);set(0,3,3);}
            if(variant==1){set(1,4,4);set(2,3,4);set(5,3,1);}
            if(variant==2){set(4,5,1);}
            if(variant==3){set(2,4,1);}
            if(variant==4){set(3,4,1);set(5,4,2);}
            if(variant==5){set(1,4,3);set(3,5,3);}
            if(variant==6){set(1,4,3);set(2,5,3);}
            auto eq=[&](int a,int b,int x,int y){
                int f=d[image[a]][image[b]];
                return f&&f==d[image[x]][image[y]];
            };
            for(int n:{6,7})for(int m:{10,12,14}){
                if(n==6&&row[6]!=6)continue;
                bool got=Progressions64::test(n,m,row[0],row[1],row[2],eq);
                bool truth=n==6?((variant<2&&m==10)||(variant>=3&&m<=12)):variant==4&&m==10;
                assert(got==truth);++checked;
            }
        }
    }while(std::next_permutation(row.begin(),row.end()));
    std::cout<<checked<<" progressions\n";
}
static void twoMidpoints(){
    // Distinct pairs of columns witness t and v. There is no physical
    // five-edge star here. Rewind the final contact and insert it again.
    std::array<int,6> r={0,1,2,3,4,5};
    int checked=0;
    do{
        int32_t a[]={0,1,r[0],r[1],0,1,r[1],r[2],2,3,r[0],r[3],
                     2,3,r[3],r[2],0,1,r[4],r[5]};
        for(int m:{10,12,14}){
            Differences d(true),raw(false);
            assert(!raw.check(6,m,4,a,5));
            int hit=d.check(6,m,4,a,5);
            assert(hit==(m<=12?5:0));
            d.rewind(4);
            assert(!d.check(6,m,4,a,4));
            assert(d.check(6,m,4,a,5)==hit);
            ++checked;
        }
    }while(std::next_permutation(r.begin(),r.end()));
    std::cout<<checked<<" disjoint contacts and rollbacks\n";
}
int main(){
    twoMidpoints();
    checkForms();
    int hits[4]{},n=6,m=10;
    std::array<int32_t,24> a;
    int count=0,x;
    while(std::cin>>x){
        for(int& v:a)assert(std::cin>>v);
        MapState s(n,m);
        int k=0;
        for(int i=0;i<24;i+=4){
            s.add(a[i],a[i+1],a[i+2],a[i+3]);k=std::max(k,a[i+1]+1);
        }
        s.seal();
        bool hit=s.forbiddenSix(0)||s.extendedStar(0);
        assert(!x||hit);
        Differences dif(true);
        int v=dif.check(n,m,k,a.data(),6);
        dif.rewind(0);
        assert(dif.check(n,m,k,a.data(),6)==v);
        Differences raw(false);
        int plain=raw.check(n,m,k,a.data(),6);
        hits[0]+=hit;hits[1]+=x;hits[2]+=!!v;hits[3]+=!!plain;
        ++count;
    }
    assert(count==2076&&hits[1]==865&&hits[0]>=884);
    std::cout<<count<<" stars: "<<hits[0]<<" geometric, "<<hits[1]<<" table, "<<hits[2]<<" with support, "<<hits[3]<<" raw\n";
}
