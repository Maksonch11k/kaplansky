// Short cyclic relations on two free generators with marks 1,x,y.
// Unresolved labels are included. No support size or DFS data is used.
#include "kap_engine.hpp"
#include <iostream>
#include <vector>
#include <array>
#include <map>
#include <string>
#include <algorithm>
#include <set>
using namespace std;
using kap::Word;
using Cycle=vector<int>;
kap::Engine eng;
constexpr int n=3;
Cycle canonical(Cycle p,bool perm=false){
 int length=p.size();
 Cycle best;
 for(int k=0;k<length;k+=2)for(int s:{1,-1}){
  int row[10]={},count=0,j=k-(s==-1);
  Cycle r;
  for(int i=0;i<length;i++,j+=s){
   if(j<0)j=length-1;
   if(j==length)j=0;
   int t=p[j]; if(!row[t])row[t]=++count;
   r.push_back(perm?row[t]-1:t);
  }
  if(best.empty()||r<best)best=r;
 }
 return best;
}
vector<Cycle> gen(int g){
 vector<Cycle> res;
 Cycle p(2*g);
 auto go=[&](auto&& self,int l)->void{
  if(l==2*g){
   if(p[0]==p.back()||canonical(p)!=p)return;
   Word w={p.data(),l}; int r=eng.classifyBouquet(n,&w,1,false);
   if(r==3)r=eng.certificate();
   if(r!=1&&r!=2&&r!=4)res.push_back(p);
   return;
  }
  for(int q=0;q<n;q++)if(!l||q!=p[l-1]){p[l]=q;self(self,l+1);}
 };
 go(go,0);return res;
}
bool compatible(Cycle a,Cycle b){
 int labels[]={0,1,2,3,4};
 do{
  for(int i:{0,1}){
   if(i)swap(a,b);
   Cycle x=a,y=b;
   for(int& v:x)v=labels[v];
   for(int& v:y)v=labels[v];
   Word w[2]={{x.data(),(int)x.size()},{y.data(),(int)y.size()}};
   int r=eng.classifyBouquet(n,w,2,false);
   if(r==3)r=eng.certificate();
   if(r==1||r==2||r==4)return false;
  }
 }while(next_permutation(labels,labels+n));
 return true;
}
void print(Cycle a){for(int x:a)cout<<x;}
int main(int argc,char** argv){
 const int lim=argc==2?atoi(argv[1]):0;
 if(lim<4||lim>8)return 1;
 vector<Cycle> all;
 for(int g=2;g<=lim;g++){
  vector<Cycle> a=gen(g);cerr<<"gen n="<<n<<" g="<<g<<" total="<<a.size()<<endl;
  all.insert(all.end(),a.begin(),a.end());
 }
 for(auto c:all){cout<<"* ";print(c);cout<<"\n";}
 for(auto a:all)if(canonical(a,true)==a){
  print(a);
  for(auto b:all)if(a!=b&&compatible(a,b)){cout<<" ";print(b);}
  cout<<endl;
 }
}
