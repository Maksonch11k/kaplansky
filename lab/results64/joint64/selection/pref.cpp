#include "kap_engine.hpp"
#include <iostream>
using namespace kap;
int main(){
 auto e=std::make_unique<Engine>();
 int n,m,i,d;int32_t E[32];
 while(std::cin>>n>>m>>i>>d){
   if(n<5||n>8||d!=n)return 2;
   for(int a=0;a<4*d;++a)if(!(std::cin>>E[a]))return 2;
   int c=e->classify(n,4,E,d);
   if((c!=0&&c!=3)||e->rank!=2||!e->R.empty())continue;
   Engine::Basis b;e->saveBasis(b,true);
   if(b.r!=2||b.words.size()!=size_t(n+4))continue;
   int marks=0;
   for(int j=0;j<n;++j){
     auto w=b.words[j];if(!w.n)marks|=1;
     if(w.n==1&&w[0]>0&&w[0]<=2)marks|=1<<w[0];
   }
   if(marks!=7)continue;
   std::cout<<n<<" "<<m<<" "<<i<<" "<<n;
   for(int a=0;a<4*d;++a)std::cout<<" "<<E[a];
   std::cout<<"\n";
 }
}
