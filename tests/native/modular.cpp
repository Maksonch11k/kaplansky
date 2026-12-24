#include "modular.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>
using Vec=std::vector<int>;
using kap::Word;
using kap::Modular;
static int bare(const Vec& w) {
    for(int i=0;i<int(w.size());++i){
        Vec z=w;std::rotate(z.begin(),z.begin()+i,z.end());
        int n=int(z.size()),j=1;
        if(n<5||std::abs(z[0])==std::abs(z[1]))continue;
        while(j<n&&z[j]==z[1])++j;
        if(j>=n-1||z[j]!=-z[0]||std::abs(z[j+1])!=std::abs(z[1]))continue;
        if(!std::all_of(z.begin()+j+1,z.end(),[&](int a){return a==z.back();}))continue;
        if(j-1!=n-j-1)return 1;
        if(z[1]==z[j+1])return 2;
    }
    return false;
}
static bool nielsen(const Vec& w,int kind,int depth=0){
    if(bare(w)==kind)return true;
    if(depth==8)return false;
    for(int x:{1,2})for(int y:{x-3,3-x}){
        Vec v;
        for(int a:w){
            if(a==-x)v.push_back(-y);
            v.push_back(a);
            if(a==x)v.push_back(y);
        }
        for(unsigned i=0;i+1<v.size();){
            if(v[i]==-v[i+1]){v.erase(v.begin()+i,v.begin()+i+2);i=i?i-1:0;}
            else ++i;
        }
        while(v.size()>1&&v.front()==-v.back()){v.erase(v.begin());v.pop_back();}
        if(v.size()<w.size()&&nielsen(v,kind,depth+1))return true;
    }
    return false;
}
long long tested=0,basic=0,extra=0,negative=0,negativeExtra=0;
void exhaust(Vec& v,int budget){
    if(!v.empty()&&v.front()!=-v.back()){
        Word w{v.data(),int(v.size())};
        ++tested;
        int b=Modular::character(w,false);
        assert(b==bare(v));basic+=b==1;negative+=b==2;
        if(int kind=Modular::character(w)){assert(nielsen(v,kind));extra+=!b&&kind==1;negativeExtra+=!b&&kind==2;}
        else assert(!b);
    }
    if(!budget)return;
    for(int x:{1,-1,2,-2})if(v.empty()||x!=-v.back()){
        v.push_back(x);exhaust(v,budget-1);v.pop_back();
    }
}
Vec read(const char* s){
    Vec v;
    for(;*s;++s)v.push_back(*s>='a'?*s-'a'+1:-(*s-'A'+1));
    return v;
}
static void test(int n,std::initializer_list<const char*> rels,bool yes,int m=0){
    kap::Engine e;std::vector<Vec> raw;std::vector<Word> words;
    for(auto line:rels){
        Vec v=read(line);
        raw.emplace_back();
        Vec& z=raw.back();
        while(!v.empty()){
            int a=v.back();v.pop_back();
            z.push_back(std::max(a,0));z.push_back(std::max(-a,0));
        }
        words.push_back({z.data(),int(z.size())});
    }
    int result=e.classifyBouquet(n,words.data(),int(words.size()));
    const bool answer=result==3&&Modular::proof(e,n,m);
    if(answer!=yes||result!=3){
        std::fprintf(stderr,"bad n=%d rank=%d status=%d wanted=%d actual=%d ",n,e.rank,result,yes,answer);
        for(auto s:rels)std::fprintf(stderr,"%s ",s);
        std::fprintf(stderr,"\n");std::abort();
    }
}
static void test_grades(){
    int tested=0;
    for(int p=0;p<216;++p)for(int e=0;e<2;++e){
        int seen[]={0,p%6,p/6%6,p/36%6,0};
        std::vector<int> g;
        for(int i=1;i<=3;++i)for(int j=0;j<seen[i];++j)g.push_back(i);
        if(g.empty())continue;
        int want=Modular::missing(g.data(),int(g.size()),e);
        int smallest=100;
        // Two fresh external levels allow either old extreme to
        // become interior. One fresh level on each side suffices.
        for(int x=0;x<3125;++x){
            int a=x,lo=5,hi=-1,f[5],sum=0;bool ok=true;
            for(int i=0;i<5;++i){
                f[i]=seen[i]+a%5;sum+=a%5;a/=5;
                if(e&&f[i]%2){ok=false;break;}
                if(f[i]){lo=std::min(lo,i);hi=i;}
            }
            if(ok&&f[lo]>=3&&f[hi]>=3)smallest=std::min(smallest,sum);
        }
        assert(want==smallest);++tested;
    }
    std::printf("grade completions=%d\n",tested);
}

int main(){
    test_grades();
    Vec v;exhaust(v,11);
    std::printf("rank2 cyclic words=%lld direct=%lld extra=%lld\n",tested,basic,extra);
    std::printf("rank2 sign direct=%lld extra=%lld\n",negative,negativeExtra);
    test(4,{"baaBaa","caaCAA"},true,15);
    test(4,{"baaBaa","caaCaa"},false,15);
    test(4,{"baaBaa","caaCAA"},false,16);
    test(4,{"baaBaa","caa"},true,15);
    test(3,{"baaBAAA"},true);
    test(3,{"baaBAA"},false);
    test(3,{"baaabbaa"},false);
    test(4,{"baaBAAA"},false);
    test(4,{"baaBAAA","caaCAA"},true);
    test(4,{"baaBAAA","cacA"},true);
    test(4,{"BABa","caaCa"},true);
    test(4,{"baaBAAA","cbbCBB"},false);
    test(5,{"baaBAAA","caaCAA","daDa"},true);
    test(5,{"baaBAAA","caaCAA"},false);
    test(5,{"baaBAAA","abbABB"},true);
    test(5,{"baaBAAA","aacc","dccDDcc"},false);
    test(5,{"baaBAAA","aacc","dccDCC"},true);
    test(5,{"baaBAAA","aacc","bbcc"},true);
    // Dense names are c->1, e->2. Detect a genuinely small extreme,
    // and leave both extremes with three rows inconclusive.
    test(6,{"eccECCC","aCC","bECEce","dCCC"},true);
    test(6,{"eccECCC","aCC","bECEce","dECCECe"},false);
    std::puts("rank and support tests passed");
}
