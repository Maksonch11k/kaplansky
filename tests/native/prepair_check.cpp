#include "prepair.hpp"
#include <vector>
#include <map>
#include <cstdint>
#include <iostream>
using namespace kap;
struct W {
    const std::vector<int>& w;
    int n;
    explicit W(const std::vector<int>& v):w(v),n(int(w.size())){}
    auto begin()const{return w.begin();}
    auto end()const{return w.end();}
};
int main(){
    PrePair q;
    std::map<std::vector<int>,int> expected;
    uint32_t seed=102;
    auto random=[&](){return seed=1664525u*seed+1013904223u;};
    int visited=0;
    for(int k=0;k<200000;k++){
        std::vector<int> a,b;
        for(auto p:{&a,&b}){
            int length=1+(random()>>16)%31;
            for(int j=0;j<length;j++){
                int x=random()>>30;
                p->push_back((x&1?-1:1)*(1+(x>>1)));
            }
        }
        if(a>b)std::swap(a,b);
        auto key=a;key.push_back(0);key.insert(key.end(),b.begin(),b.end());
        int before=q.lookup(W(a),W(b));
        if(before&&before!=expected[key])return 1;
        if(!before){
            const int r=(k%3)*2;
            q.save(r);
            if(r)expected[key]=r;
            if(q.lookup(W(b),W(a))!=r)return 2;
        }
        ++visited;
    }
    const std::vector<int> a={1},b={2},c={3},d(32,1);
    if(q.lookup(W(a),W(c))||q.lookup(W(b),W(d)))return 3;
    std::cout<<"checked "<<visited<<" rank-two pairs\n";
}
