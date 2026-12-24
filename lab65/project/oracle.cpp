#include "families65.hpp"
#include <iostream>
#include <cassert>
#include <random>
using namespace kap;
using V=std::vector<int32_t>;
using K=EquationCache::Key;
using Core=Families65::Core;
Word view(const V& v){return {v.data(),int(v.size())};}
V inv(V u){std::reverse(u.begin(),u.end());for(auto& x:u)x=-x;return u;}
V reduce(V w) {
    V a;
    for(int x:w){
        if(!a.empty()&&a.back()==-x)a.pop_back();
        else a.push_back(x);
    }
    while(a.size()>1&&a.front()==-a.back()){a.erase(a.begin());a.pop_back();}
    for(size_t p=1;p<a.size();p++)if(a.size()%p==0){
        size_t i=p;
        for(;i<a.size();i++)if(a[i]!=a[i%p])break;
        if(i==a.size()){a.resize(p);break;}
    }
    return a;
}
// Solve L z^e R=1 directly as z^e=L^-1 R^-1.
// No cyclic slicing, encoded words or shared reduction routines here.
V substitute(V def,int z,V v){
    auto it=std::find_if(def.begin(),def.end(),[&](int t){return abs(t)==z;});
    assert(it!=def.end());
    V left(def.begin(),it),right(it+1,def.end());
    V pos=inv(left),tmp=inv(right);
    pos.insert(pos.end(),tmp.begin(),tmp.end());
    if(*it<0)pos=inv(pos);
    V neg=inv(pos),out;
    for(int t:v){
        if(abs(t)==z){
            auto& add=t>0?pos:neg;
            out.insert(out.end(),add.begin(),add.end());
        }else out.push_back(t);
    }
    int idx=0,map[4]={};
    for(int i=1;i<=3;i++)if(i!=z) map[i]=++idx;
    for(auto& t:out){assert(abs(t)!=z);t=t>0?map[t]:-map[-t];}
    return reduce(out);
}
V unpack(uint64_t u){
    V r;while(u!=1){assert(u>1);r.push_back(int(u&7)-3);assert(r.back()&&abs(r.back())<=3);u>>=3;}
    std::reverse(r.begin(),r.end());return r;
}
bool oracle(std::vector<V> words){
    Charts charts;
    for(const V& d:words)for(int z=1;z<=3;z++){
        if(std::count(d.begin(),d.end(),z)+std::count(d.begin(),d.end(),-z)!=1)continue;
        Engine::Basis b;b.r=2;
        std::vector<V> storage;storage.reserve(words.size());
        for(const V& w:words){
            auto u=substitute(d,z,w);
            if(u.empty()||u.size()>31)continue;
            storage.push_back(u);
            auto v=view(storage.back());
            if(charts.reject(b,v))return true;
            b.words.push_back(v);
        }
    }
    return false;
}
int main(){
    std::mt19937 g(657550);
    int substitutions=0,cores=0,hits=0,verified=0;
    Families65 f;f.budget=500000;
    Charts chart;
    for(int r=0;r<9000;r++){
        std::vector<V> words(3+g()%4);
        for(auto& w:words){
            do{
                w.clear();
                int n=2+g()%19;
                for(int i=0;i<n;++i)w.push_back((1+int(g()%3))*(g()%2?1:-1));
                w=reduce(w);
            }while(w.size()<2);
        }
        for(const auto& d:words){
            int z=Families65::unique(view(d));if(!z)continue;
            Families65::Definition a(view(d),z);
            for(const auto& w:words){
                int32_t dst[400];auto v=a.apply(view(w),dst);
                V ref=substitute(d,z,w);assert(V(v.begin(),v.end())==ref);
                ++substitutions;
            }
        }
        auto check=[&]{
            Engine::Basis b;b.r=3;K k{};
            for(auto& w:words){b.words.push_back(view(w));assert(EquationCache::extend(k,view(w),3));}
            Word last=b.words.back();b.words.pop_back();
            int prev=f.learned;
            bool ok=f.reject(b,last,&k,chart);
            if(ok){assert(oracle(words));++verified;}
            if(f.learned!=prev){
               ++cores;
               assert(f.covered(k));
            }
            return f.learned!=prev;
        };
        if(check()){
            for(auto& w:words){
                w=inv(w);
                std::rotate(w.begin(),w.begin()+g()%w.size(),w.end());
            }
            std::shuffle(words.begin(),words.end(),g);
            int before=f.reused;check();assert(f.reused==before+1);++hits;
        }
    }
    int valid=0;
    for(int i=0;i<f.slots;i++){
        auto t=f.bank[i];if(!t.a)continue;
        std::vector<V> ws{unpack(t.a),unpack(t.b)};
        if(t.c)ws.push_back(unpack(t.c));
        assert(oracle(ws));++valid;
        // A nonidentical key mapping to the same bucket must miss.
        K key{t.a,t.b,t.c};
        do key.b++;while(f.bin(key)!=i);
        assert(!f.has(key));
    }
    assert(verified&&cores&&valid&&hits);
    f.budget=f.checks;
    Engine::Basis b;b.r=3;K k{};
    assert(!f.reject(b,{},&k,chart));
    std::cout<<"substitutions "<<substitutions<<" proofs "<<verified<<" learned "<<cores<<" replays "<<hits<<" surviving cores "<<valid<<" checks "<<f.checks<<"\n";
}
