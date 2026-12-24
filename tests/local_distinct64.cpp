#include <cassert>
#include <random>
#include <iostream>
#include <set>
#include "tail.hpp"

using U=uint64_t;
using V=std::vector<int32_t>;
V inv(const V& w){V y;for(auto i=w.rbegin();i!=w.rend();++i)y.push_back(-*i);return y;}
V concat(V a,const V& b){
  for(int x:b)if(!a.empty()&&a.back()==-x)a.pop_back();else a.push_back(x);
  return a;
}
U exact(V t,int rank){
 while(t.size()>1&&t.front()==-t.back()){t.erase(t.begin());t.pop_back();}
 for(int d=1;d*2<=int(t.size());d++)if(t.size()%d==0){
   V v;
   for(size_t a=0;a<t.size()/d;a++)v.insert(v.end(),t.begin(),t.begin()+d);
   if(v==t){t.resize(d);break;}
 }
 if(t.empty()||(rank==2?(t.size()<5||t.size()>31):t.size()>20))return 0;
 U best=~U(0);
 for(auto w:{t,inv(t)})for(size_t i=0;i<w.size();i++){
    U z=1;
    for(int x:w)z=rank==2?4*z+(x==1?0:x==-1?1:x==2?2:3):8*z+x+3;
    best=std::min(best,z);
    std::rotate(w.begin(),w.begin()+1,w.end());
 }
 return best;
}
int main(){
 std::mt19937 R(72418);
 auto c=std::make_unique<kap::LocalDistinct64>();
 int total=0,passed=0,stored[4]={};
 for(int rank:{2,3})for(int k=0;k<700;k++){
   std::fill_n(c->forbidden,128,U(0));
   std::set<U> allowed;
   for(int count:{7,12}){
      V v[16];
      kap::Word A[16];
      for(int i=1;i<count;i++){
          int n=R()%33;
          while(int(v[i].size())<n){
            int x=(1+int(R()%rank))*(R()%2?1:-1);
            if(v[i].empty()||v[i].back()!=-x)v[i].push_back(x);
          }
          if(i>1&&i%3==0)v[i]=concat(v[i-1],v[i-2]);
          if(i>2&&i%4==0)v[i]=concat(v[i-2],v[i-2]);
          if(v[i].size()>32)v[i].resize(32);
      }
      for(int i=0;i<count;i++){
         A[i]={v[i].data(),int(v[i].size())};
         for(int j=0;j<i;j++){
            auto z=exact(concat(v[i],inv(v[j])),rank);
            if(z)allowed.insert(z);
            total++;
         }
      }
      c->ban(A,count,rank);
   }
   for(auto z:c->forbidden)if(z){assert(c->conflict(z));assert(allowed.count(z));passed++;stored[rank]++;}
   assert(!c->conflict(0));
 }
 assert(total==121800&&stored[2]>0&&stored[3]>0);
 for(int n=1;n<=20;++n)for(int k=0;k<1000;++k){
   V v;
   for(int i=0;i<n;++i)v.push_back((1+R()%3)*(R()%2?1:-1));
   U a=kap::EquationCache::pack3({v.data(),n}),b=~U(0);
   for(auto w:{v,inv(v)})for(int i=0;i<n;++i){
       U z=1;for(int x:w)z=8*z+(x+3);
       b=std::min(b,z);std::rotate(w.begin(),w.begin()+1,w.end());
   }
   assert(a==b);
 }
 int32_t x=4;assert(!kap::EquationCache::pack3({&x,1}));
 std::cout<<total<<" tested "<<passed<<" stored, no false entries\n";
}
