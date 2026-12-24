#include "tail.hpp"
#include "shifts.hpp"
#include "polynomial.hpp"
#include <iostream>
#include <array>
#include <chrono>
#include <vector>
#include <numeric>
using namespace std;
using namespace kap;
struct Core{
 Engine g; Polynomial poly; Coverage cover{true}; TailCosets table;
 int raw[120],occ[12],n=0;
 int p[5]={0,1,2,3,4};
 using T=array<int,4>; vector<T> now;
 struct Op{array<int,5> p;bool flip;}; vector<Op> op;
 int tests=0,canon=0,rank2=0,rank3=0,unknown=0,form=0,target=0;
 void add(int i,int j,int x,int y){
  int *e=raw+4*n++;e[0]=i;e[1]=j;e[2]=x;e[3]=y;occ[i]|=1<<x;occ[j]|=1<<y;
 }
 void undo(){
  int*e=raw+4*(--n);occ[e[0]]^=1<<e[2];occ[e[1]]^=1<<e[3];
 }
 bool earlier(){
  for(auto &t:op){
   auto &p=t.p;
   vector<T> alt;
   for(auto [a,b,c,d]:now)alt.push_back(t.flip?T{p[c],p[d],p[a],p[b]}:T{p[a],p[b],p[c],p[d]});
   sort(alt.begin(),alt.end());
   if(alt<now)return true;
  }
  return false;
 }
 void save(){
  ++tests;if(earlier())return;++canon;
  int k=2+target,r=g.classify(5,k,raw,n);
  if(r<0){++unknown;return;}
  if(r!=0&&r!=3)return;
  if((g.rank==2&&poly.check(g.rows(),5,12))||ShiftTest::reject(5,12,k,g)||ShiftTest::left(5,12,k,g))return;
  if(r==3&&g.R.size()>=2&&((g.rank==2&&cover.rejects(g.R))||g.certificate(true,&table,2560,true,true)>0))return;
  if(g.rank==2)++rank2;else if(g.rank==3)++rank3;else{++unknown;return;}
  Engine::Basis basis;g.saveBasis(basis,true);
  cout<<form<<" "<<basis.r<<" "<<k<<" "<<n<<" "<<r;
  for(int j=0;j<4*n;++j)cout<<" "<<raw[j];
  for(auto w:basis.words){cout<<" "<<w.n;for(auto u:w)cout<<" "<<u;}
  cout<<'\n';
 }
 void rec(int k,int a0){
  if(k==2+target){save();return;}
  for(int a=a0;a<5;++a)if(!(occ[0]>>a&1))
   for(int b=0;b<5;++b)if(a!=b)
    for(int c=0;c<5;++c)if(!(occ[1]>>c&1))
     for(int d=0;d<5;++d)if(b!=d&&c!=d){
      add(0,k,a,b);add(1,k,c,d);now.push_back({a,b,c,d});rec(k+1,a+1);now.pop_back();undo();undo();
     }
 }
 void run(int f,int t){
  form=f;target=t;
  int l=f?3:2,h=f?2:1;
  add(0,1,1,0);add(0,1,l,h);
  array<int,5> v{0,1,2,3,4};
  do{
   for(bool flip:{false,true}){
    int a=v[1],b=v[0],c=v[l],d=v[h];
    if(flip)swap(a,b),swap(c,d);
    if(c==1&&d==0)swap(a,c),swap(b,d);
    if(a==1&&b==0&&c==l&&d==h)op.push_back({v,flip});
   }
  }while(next_permutation(v.begin(),v.end()));
  rec(2,0);
  cerr<<form<<" "<<t<<" auto "<<op.size()<<" tested "<<tests<<" canonical "<<canon<<" rank2 "<<rank2<<" rank3 "<<rank3<<" unknown "<<unknown<<endl;
 }
};
int main(){
 auto start=chrono::steady_clock::now();
 for(int t=3;t>=1;t--)for(int f:{0,1}){Core c{};c.run(f,t);}
 cerr<<"elapsed "<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<endl;
}
