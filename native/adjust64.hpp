#pragma once
#include "tail.hpp"
namespace kap {
namespace adjust64 {
using Str=std::vector<int32_t>;
using List=std::vector<Str>;
static void push(Str& v,int32_t x){if(!v.empty()&&v.back()==-x)v.pop_back();else v.push_back(x);}
static Str shift(const Str& a,const Str& b,bool row){
 Str result;
 if(row)for(auto i=b.rbegin();i!=b.rend();++i)push(result,-*i);
 for(auto x:a)push(result,x);
 if(!row)for(auto i=b.rbegin();i!=b.rend();++i)push(result,-*i);
 return result;
}
static Str moveOne(const Str& a,int u,int v){
 Str r;
 for(auto x:a){if(x==-u)push(r,-v);push(r,x);if(x==u)push(r,v);}
 return r;
}
static int score(const List& w,int n,int k){
 int sum=0;
 for(int i=0;i<n;++i)sum+=(int)w[i].size()*3;
 for(int j=n;j<n+k;++j)sum+=(int)w[j].size();
 for(int i=n+k;i<(int)w.size();++i)sum+=(int)w[i].size()*4;
 // In eight rows favour a basis shortening all prospective
 // row differences A_i^-1 A_j, invariant under a common left shift.
 if(n==8)for(int i=1;i<n;++i)for(int j=0;j<i;++j){
    const int a=int(w[i].size()),b=int(w[j].size());
    int z=0;
    while(z<std::min(a,b)&&w[i][z]==w[j][z])++z;
    sum+=a+b-2*z;
 }
 return sum;
}
static void apply(Engine::Basis& b){
 int n=b.n,k=b.k,r=b.r;
 List orig;
 for(auto w:b.words)orig.emplace_back(w.begin(),w.end());
 auto best=orig;
 int old=score(orig,n,k);
 for(int pass=0;pass<6;pass++){
    orig=best;
    for(int u=-r;u<=r;u++)for(int v=-r;v<=r;v++){
       if((!u&&v)||(u&&(!v||std::abs(v)==std::abs(u))))continue;
       auto tmp=orig;
       if(u)for(auto& x:tmp)x=moveOne(x,u,v);
       {
          int low=score(tmp,n,k);auto bx=tmp;
          for(int j=n;j<n+k;j++){
             auto cur=tmp;
             for(int i=n;i<n+k;++i)cur[i]=shift(cur[i],tmp[j],false);
             int q=score(cur,n,k);if(q<low){low=q;bx=cur;}
          }
          tmp=bx;
       }
       for(int j=-1;j<n;++j){
          auto cur=tmp;
          if(j>=0)for(int i=0;i<n;i++)cur[i]=shift(cur[i],tmp[j],true);
          int q=score(cur,n,k);if(q<old){old=q;best=cur;}
       }
    }
    if(orig==best)break;
 }
 b.words.clear();b.letters.clear();
 for(auto& x:best)b.letters.insert(b.letters.end(),x.begin(),x.end());
 auto p=b.letters.data();
 for(auto& x:best){b.words.push_back({p,(int)x.size()});p+=x.size();}
}
}
}
