#include "triples64fast.hpp"
#include <cassert>
#include <algorithm>
#include <iostream>
using namespace std;
int main(){
 int32_t x[24],y[24];
 int c=0;
 int expected;
 while(cin>>expected){
   ++c;
   for(auto &a:x){cin>>a;assert(cin);}
   int p[6]={0,1,2,3,4,5};
   do{
     for(int i=0;i<6;i++) {
       int j=20-4*i;
       y[j]=9;y[j+1]=9-x[4*i+1];
       y[j+2]=p[x[4*i+2]];y[j+3]=p[x[4*i+3]];
     }
     assert(kap::Triples64::excluded(6,10,y)==expected);
   }while(next_permutation(p,p+6));
   assert(!kap::Triples64::excluded(6,9,x));
   assert(!kap::Triples64::excluded(7,10,x));
 }
 assert(c==2076);
 cout<<"verified "<<c*720<<" stars\n";
}
