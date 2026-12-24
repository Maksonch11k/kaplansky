#include "kap_engine.hpp"
#include <iostream>
using namespace kap;
using namespace std;
Engine eng;
int main(){
 int n,q,a[48],hits=0,opens=0;
 while(cin>>n>>q){
   for(int i=0;i<4*q;++i)cin>>a[i];
   int r=eng.pattern(3,n,a,q);
   if(r==3)r=eng.certificate();
   if(r>0){++hits;continue;}
   ++opens;
   for(int i=0;i<4*q;++i)cout<<a[i];
   cout<<endl;
 }
 cout<<hits<<" "<<opens<<endl;
}
