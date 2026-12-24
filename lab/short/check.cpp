#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
#include "comparison.hpp"
int main(){
 Engine before,after;
 int proofs=0,tested=0;
 int32_t x[128];
 auto check=[&](int size){
   Word w{x,size};
   before.top=after.top=0;
   bool b=before.reference(w);
   if(after.shortProof(w)!=b||before.top!=after.top||
      std::memcmp(before.arena.get(),after.arena.get(),before.top*sizeof(int32_t)))std::abort();
   ++tested;proofs+=b;
 };
 auto all=[&](auto& self,int i)->void{
   check(i);
   if(i<11)for(int c:{1,2,-1,-2}){
     if(i&&x[i-1]==-c)continue;
     x[i]=c;self(self,i+1);
   }
 };
 all(all,0);
 for(int n=5;n<=128;++n)for(int a:{1,-1,2,-2}){
   const int b=3-std::abs(a);
   std::fill_n(x,n,b);check(n);
   x[0]=a;check(n);
   x[2]=-a;check(n);
   x[2]=b;x[n-2]=-a;check(n);
 }
 std::mt19937 gen(481);
 for(int k=0;k<200000;++k){
   int n=1+gen()%128;
   for(int i=0;i<n;++i)x[i]=int(gen()%2+1)*(gen()%2?1:-1);
   check(n);
 }
 std::cout<<tested<<" words, "<<proofs<<" proofs, no differences\n";
}
