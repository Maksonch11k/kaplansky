#include "kap_engine.hpp"
#include "aliases.hpp"
#include <random>
#include <cassert>
#include <iostream>

using W=std::vector<int32_t>;
kap::Word word(const W& w){return {w.data(),int(w.size())};}
void add(W& w,int k){
 if(!w.empty()&&w.back()==-k)w.pop_back();
 else w.push_back(k);
}

int main(){
 using namespace kap::affine;
 for(int k=0;k<2048;k++){
   Entry a=maps[k],b=maps[(2048-k)&2047];
   assert(a.a*b.a==1u&&a.a*b.b+a.b==0u);
 }
 std::mt19937 rng(140083);
 for(int count=0;count<200000;count++){
   auto letter=[&](){int x=1+(rng()%1200);return (rng()&1)?-x:x;};
   W a,b;
   for(int i=rng()%16;i-->0;)add(a,letter());
   for(int i=rng()%16;i-->0;)add(b,letter());
   W reduced=a;
   for(int x:b)add(reduced,x);
   for(int k=rng()%10;k-->0;){
     int x=letter();add(a,x);
     if(!b.empty()&&b[0]==x)b.erase(b.begin());
     else b.insert(b.begin(),-x);
   }
   auto left=image<true>(word(a)),right=image<false>(word(b)),truth=image<true>(word(reduced));
   assert(left.a*right.b+left.b==truth.b);
   assert(a.size()+b.size()-2*split(word(a),word(b))==reduced.size());
 }
 const W one{1},two{2},three{3},blank{},four{-1,-1},five{-1},six{-1,2},seven{-1,3},eight{1,3};
 kap::Word A[]={word(blank),word(one),word(two),word(three),word(four)};
 kap::Word B[]={word(blank),word(five),word(one),word(six),word(seven),word(eight)};
 int32_t F[]={0,1,0,1, 0,2,1,0, 0,3,2,1, 0,4,3,1, 0,5,4,3, 1,2,0,4, 1,3,2,4, 1,5,3,4};
 auto fnv=[](const W& w){uint32_t h=2166136261u;for(int x:w)h=(h^uint32_t(x))*16777619u;return h;};
 assert(fnv({3,-1})==fnv({-1,3}));
 kap::Aliases checker;
 assert(checker.prune(5,6,6,A,B,F,8,-1));
 std::cout<<"all inverses, 200000 word pairs, and collision fixture passed\n";
}
