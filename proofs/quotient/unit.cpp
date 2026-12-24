#include "quotient64.hpp"
#include <cassert>
#include <iostream>
using namespace kap;
struct Support {
    std::vector<std::vector<int32_t>> words;
    std::vector<Word> v;
    Support(std::initializer_list<std::string> input){
        for(auto& s:input){
            words.emplace_back();
            for(char c:s)words.back().push_back(c>='a'?c-'a'+1:'A'-1-c);
        }
        for(auto& w:words)v.push_back({w.data(),int(w.size())});
    }
};
int main(){
    auto f=[](const Support& a,const Support& b,bool inner,bool five){
        return Quotient64::hit(a.v.data(),a.v.size(),b.v.data(),b.v.size(),a.v.size()==6?12:10,inner,five);
    };
    Support lhs1={"","a","b","ab","c","aaac"},lhs2={"","a","b","aab","c","aac"};
    Support lhs3={"","a","aa","b","aaab","c","aaac"};
    for(auto& a:{lhs1,lhs2})assert(!f(a,{},false,false)&&f(a,{},false,true));
    assert(f(lhs3,{},false,false));
    Support rhs1={"","a","b","ba","c","caaa"},rhs2={"","a","b","baa","c","caa"};
    Support rhs3={"","a","aa","b","baaa","c","caaa"};
    Support b1={"","a","b","ab","c","ac","d","ad","e","ae","f","af"};
    Support b2={"","aa","b","aab","c","aac","d","aad","e","aae","f","aaf"};
    Support b3={"","aaa","b","aaab","c","aaac","d","aaad"};
    for(auto& a:{rhs1,rhs2})assert(!f(a,b1,true,false)&&f(a,b1,true,true));
    assert(f(rhs2,b2,true,true)&&!f(rhs2,b2,true,false));
    assert(!f(rhs1,b2,true,true)&&f(rhs3,b3,true,true)&&!f(rhs3,b3,true,false));
    assert(!f(rhs3,{},true,true)&&!f(lhs2,{},true,true));
    std::cout<<"OK\n";
}
