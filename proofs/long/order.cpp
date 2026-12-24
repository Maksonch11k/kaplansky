#include <bits/stdc++.h>
using namespace std;
using U=uint64_t;
struct Order{
 int n,E,d[11],A[11],V[11],best[11],marks[11];
 int taken[11],mask[11],used;
 int encode(int m){
  int w=0;
  for(int j=0;j<n;j++)if(m>>j&1)w|=1<<taken[j];
  return w;
 }
 int cnt(int x){return __builtin_popcount(x);}
 U path(string g){
  n=g[0]-63;assert(n<=11);fill_n(A,n,0);
  for(int j=1,t=0;j<n;j++)for(int i=0;i<j;i++,t++)if((g[1+t/6]-63)>>(5-t%6)&1)A0(i,j);
  for(int i=0;i<n;i++)d[i]=cnt(A[i]);
  U top=0,ans=0;
  for(int f=0;f<n;f++){
   fill_n(mask,n,0);
   U value=0,code=0;
   used=0;
   for(int i=0;i<n;i++){
    int j=f,best=-1;
    if(i)for(int q=0;q<n;q++)if(!(used>>q&1)){
       int r=cnt(mask[q])*65536+(d[q]<<11)-mask[q];
       if(r>best)best=r,j=q;
    }
    value=value*8+cnt(mask[j]);
    code=code<<i|mask[j];taken[j]=i;V[i]=j;used|=1<<j;
    for(int u=A[j];u;u&=u-1)mask[__builtin_ctz(u)]|=1<<i;
   }
   assert(value||n==1);
   if(value>top||(value==top&&code<ans)){ans=code;top=value;copy_n(V,n,marks);}
  }
  return ans;
 }
 void A0(int i,int j){A[i]|=1<<j;A[j]|=1<<i;}
};
int main(){
 Order o;string g;vector<U> z;while(cin>>g){U c=o.path(g);z.push_back(c);}
 sort(z.begin(),z.end());
 assert(adjacent_find(z.begin(),z.end())==z.end());
 for(int i=1;i<=o.n;i++){
   int s=o.n*(o.n-1)/2-i*(i-1)/2,k=0;U last=~0ull;
   for(U q:z)if((q>>s)!=last){last=q>>s;k++;}
   cerr<<i<<":"<<k<<" ";
 }
 cerr<<endl;for(auto q:z)cout<<q<<'\n';
}
