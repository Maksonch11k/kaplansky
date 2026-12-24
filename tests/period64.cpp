#include "charts.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace kap;
static Word ref(Word w){
    while(w.n>=2 && w[0]==-w[w.n-1]) { ++w.p; w.n-=2; }
    for(int p=1;p*2<=w.n;p++) {
        if(w[p]!=w[0] || w.n%p) continue;
        int i=p+1;
        while(i<w.n && w[i]==w[i-p]) ++i;
        if(i==w.n){w.n=p;break;}
    }
    return w;
}
static int old(Word w){
    if(!w.n||w.n>relation_data::cost)return 1;
    int p=w[0],cost=w.n;
    uint32_t key=4+2*(std::abs(p)-1)+(p<0);
    for(int j=1;j<w.n;j++){
        const int v=w[j];
        if((p<0)==(v<0)){
            key=key*4+(std::abs(v)-1);
            ++cost;
        }else key=key*2+1;
        p=v;
    }
    cost+=((p<0)==(w[0]<0));
    return cost>relation_data::cost?1:relation_data::ids[key];
}
Charts charts;
int count=0;
int32_t b[256];
void check(int n,int cost){
    if(n&&b[0]!=-b[n-1]){
        ++count;Word w{b,n};
        assert(old(w)==Coverage::label(w));
        auto u=charts.lookup(w),v=Charts::compute(w);
        assert(!std::memcmp(u.id,v.id,sizeof(u.id)));
    }
    for(int i:{1,2,-1,-2}){
        if(n&&i==-b[n-1])continue;
        int c=cost+1+(n&&(b[n-1]<0)==(i<0));
        if(c<=16){b[n]=i;check(n+1,c);}
    }
}
int main(){
    check(0,0);
    std::mt19937 rnd(5034);unsigned cases=0;
    for(int n=0;n<=128;++n)for(int period=1;period<=n+1;++period)for(int j=0;j<20;++j){
        uint8_t x[128];
        for(int i=0;i<n;++i){
            if(i<period)b[i]=(rnd()%2?-1:1)*(1+int(rnd()%3));else b[i]=b[i-period];
            x[i]=(std::abs(b[i])-1)*2+(b[i]<0);
        }
        auto p=Engine::root({b,n}),q=ref({b,n});
        assert(p.n==q.n&&p.p==q.p);
        int k=0;
        for(int i=0;i<n;++i)if(k&&b[k-1]==-b[i])--k;else b[k++]=b[i];
        q=ref({b,k});
        auto t=x;int len=TrialTable<3,3072>::primitive(t,n);
        assert(len==q.n);
        for(int i=0;i<len;++i)assert(t[i]==(std::abs(q[i])-1)*2+(q[i]<0));
        ++cases;
    }
    std::cout<<count<<" cyclic labels, "<<cases<<" periodic words OK\n";
}
