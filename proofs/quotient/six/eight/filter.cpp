#include "cut.hpp"
int main(){
 n=k=6;m=16;
 string s;
 while(cin>>s){
  for(int i=0;i<64;i++)E[i]=s[i]-'0';
  if(!reject())cout<<s<<endl;
 }
}
