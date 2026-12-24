#include <cassert>
#include "cut.hpp"
int main(){
 n=7;k=4;m=12;
 string s;
 while(cin>>s){
  assert(s.size()==44);
  int b[4]={};
  for(int i=0;i<44;++i)E[i]=s[i]-'0';
  for(int i=0;i<44;i+=4)for(int j=0;j<2;++j)b[E[i+j]]|=1<<E[i+2+j];
  for(int i=0;i<4;i++)for(int j=i+1;j<4;j++)for(int p=0;p<7;p++)if(!(b[i]>>p&1))
    for(int q=0;q<7;q++)if(q!=p&&!(b[j]>>q&1)){
      E[44]=i;E[45]=j;E[46]=p;E[47]=q;
      trials++;
      if(!reject())cout<<s<<i<<j<<p<<q<<endl;
    }
 }
 cerr<<trials<<endl;
}
