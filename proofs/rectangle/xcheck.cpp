#include <bits/stdc++.h>
using namespace std;
using U=uint64_t;
struct Canon {
 int n,e,A[11],original[11];
 U best;
 int count;
 void dfs(int m,int *colors,U code){
   if(m==n){
      if(code<best){best=code;count=0;}
      if(code==best)count++;
      return;
   }
   int minColor=INT_MAX;
   for(int i=0;i<n;i++)if(colors[i]>=0)minColor=min(minColor,colors[i]);
   for(int i=0;i<n;i++)if(colors[i]==minColor){
     int c[11];
     for(int j=0;j<n;j++)
       c[j]=i==j||colors[j]<0?-1:colors[j]|(((A[i]>>j)&1)<<(4+m));
     dfs(m+1,c,(code<<m)|(colors[i]>>4));
   }
 }
 pair<U,int> canonical(U g){
   assert((g>>(n*(n-1)/2))==0&&__builtin_popcountll(g)==e);
   fill_n(A,n,0);
   for(int j=n-1;j>0;j--){
     int a=g&((1u<<j)-1);assert(a!=0);
     g>>=j;
     for(int i=0;i<j;i++)if(a>>i&1){A[i]|=1<<j;A[j]|=1<<i;}
   }
   for(int j=0;j<n;j++){original[j]=__builtin_popcount(A[j]);assert(original[j]<=4);}
   best=~U(0);count=0;dfs(0,original,0);assert(count>0);
   return {best,count};
 }
};
int main(int argc,char**argv){
 for(int i=1;i<argc;i++){
  Canon t;string path=argv[i];
  assert(sscanf(path.substr(path.find_last_of('/')+1).c_str(),"o-%d-%d.dat",&t.n,&t.e)==2);
  ifstream f(path);U g,sum=0,fac=1;
  for(int j=1;j<=t.n;j++)fac*=j;
  unordered_set<U> seen;
  while(f>>g){
    auto [s,aut]=t.canonical(g);assert(seen.insert(s).second);
    assert(fac%aut==0);sum+=fac/aut;
  }
  assert(f.eof());
  cout<<t.n<<" "<<t.e<<" "<<seen.size()<<" "<<sum<<endl;
 }
}
