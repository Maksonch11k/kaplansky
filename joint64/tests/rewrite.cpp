#include "batch.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace kap;
using Vec=std::vector<int32_t>;
static void push(Vec& v,int x){
    if(!v.empty()&&v.back()==-x)v.pop_back();
    else v.push_back(x);
}
// Independent exact model of a torsion-free nonabelian group of
// affine maps on dyadic rationals, a(z)=2z and b(z)=z+1.
static bool identity(Word w,int a){
    assert(w.n<=31);
    int power=0;
    __int128 offset=0;
    for(int x:w){
        if(std::abs(x)==a)power+=x>0?1:-1;
        else offset+=(x>0?1:-1)*(__int128(1)<<(32+power));
    }
    return power==0&&!offset;
}
static Vec law(int a,int k){
    int b=3-a;
    Vec w{a};
    for(int j=0;j<k;j++)w.push_back(b);
    w.push_back(-a);
    for(int j=0;j<2*k;j++)w.push_back(-b);
    return w;
}
static Word wrap(Vec& v){return {v.data(),int(v.size())};}
int main(){
    std::mt19937 rnd(80868);
    auto s=std::make_unique<Residue64>();
    int yes=0,no=0,shorter=0;
    Vec old;
    for(int trial=0;trial<1200;trial++){
        const int a=1+(trial&1);
        Vec rules[4];
        s->rel.words.clear();
        int depth=1+rnd()%4;
        for(int i=0;i<depth;i++){
            rules[i]=law(a,1+rnd()%9);
            auto w=wrap(rules[i]);assert(identity(w,a));
            s->tags[i]=++s->stamp;
            s->addRule(w,i);s->rel.words.push_back(w);
        }
        auto check=[&](Vec v){
            if(v.size()>31)return;
            Word w=Engine::root(wrap(v));
            int32_t buf[64];auto out=s->reduce(w,buf);
            const bool ok=identity(w,a);
            assert(ok==identity(out,a)&&out.n<=w.n);
            if(ok)++yes;else ++no;
            if(out.n<w.n)++shorter;
        };
        if(!old.empty()){
            assert(!identity(wrap(old),a)); // stale sibling, reused slot
            check(old);
        }
        for(int t=0;t<40;++t){
            Vec v=rules[rnd()%depth];
            if(t&1){std::reverse(v.begin(),v.end());for(auto& x:v)x=-x;}
            std::rotate(v.begin(),v.begin()+rnd()%v.size(),v.end());
            if(t%3==1)for(int j=0;j<6;++j)push(v,int(1+rnd()%2)*(rnd()%2?1:-1));
            if(t%3==2)for(int x:rules[rnd()%depth])push(v,x);
            check(v);
        }
        old=rules[0];
    }
    assert(shorter>10000&&no>5000&&yes>5000);
    std::cout<<"Affine identity "<<yes<<" nonidentity "<<no<<" shorter "<<shorter<<std::endl;
}
