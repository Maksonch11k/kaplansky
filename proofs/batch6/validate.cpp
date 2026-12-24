#include "triples64.hpp"
#include <cassert>
#include <iostream>
using namespace std;
int main(){
 int32_t x[24],y[24];
 int c=0;
 int expected;
 while(cin>>expected){
   ++c;
   for(auto &a:x){cin>>a;assert(cin);}
   assert(kap::Triples64::excluded(6,10,x)==expected);
   assert(kap::Triples64::excluded(6,10,x,true)==expected);
   for(int i=0;i<6;i++) {
      int j=20-4*i;
      y[j]=9;y[j+1]=9-x[4*i+1];
      y[j+2]=5-x[4*i+2];y[j+3]=5-x[4*i+3];
   }
   assert(kap::Triples64::excluded(6,10,y,true)==expected);
   assert(!kap::Triples64::excluded(6,9,x,true));
   assert(!kap::Triples64::excluded(7,10,x,true));
 }
 assert(c==2076);
 cout<<"verified "<<c<<" stars\n";
}

