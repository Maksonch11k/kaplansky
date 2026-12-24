#include<bits/stdc++.h>
using namespace std;
struct Table{
 struct Node{short root,next,tail,size;};
 Node d[1024];
 int n,E,steps;
 int q1[8192],q2[8192];
 int l(int a,int b){return a*n+b;}
 int root(int a){return d[a].root;}
 void add(int i,int j){if(root(i)!=root(j)){assert(steps<8192);q1[steps]=i;q2[steps++]=j;}}
 void init(int k){
   n=k;E=n*n;assert(2*E<=1024);
   steps=0;
   for(int i=0;i<2*E;i++){d[i].root=d[i].tail=i;d[i].next=-1;d[i].size=1;}
 }
 bool solve(const int* group=nullptr){
   while(steps){
     int u=root(q1[--steps]),v=root(q2[steps]);if(u==v)continue;
     int off=u<E?0:E;
     if(d[u].size<d[v].size)swap(u,v);
     int a=(u-off)/n,b=u%n,c=(v-off)/n,f=v%n;
     if(group&&!off&&((group[a]==group[b])!=(group[c]==group[f])))return false;
     add(off+l(b,a),off+l(f,c));
     for(int i=v;i>=0;i=d[i].next){
       c=(i-off)/n;f=i%n;
       for(int j=u;j>=0;j=d[j].next){
          a=(j-off)/n;b=j%n;
          if(a==c||b==f||(a==f&&c==b))return false;
          add(E-off+l(a,c),E-off+l(b,f));
       }
     }
     for(int i=v;i>=0;i=d[i].next)d[i].root=u;
     d[d[u].tail].next=v;d[u].tail=d[v].tail;d[u].size+=d[v].size;
   }
   for(int i=0;i<2*E;i++)if(root(i)==i&&d[i].size>2){
     int m[32];fill_n(m,n,-1);
     for(int j=i;j>=0;j=d[j].next)m[j%E/n]=j%n;
     for(int j=i;j>=0;j=d[j].next){
       int b=j%n,p=b;
       while(m[p]>=0){int a=m[p];m[p]=-1;p=a;if(b==p)return false;}

     }
   }
   return true;
 }
};
struct Gen{
 int n,k,L[8],a[8],b[8],m;
 long calls=0,passed=0;
 Table table;
 void check(){
   ++calls;
   if(m==n){
     if(a[0]>=n)return;
   }
   int x=-1,t=-1,j=2*n;
   table.init(k+n);
   auto record=[&](int& r,int u,int v){
     int e=table.l(u,v);if(r<0)r=e;else table.add(r,e);
   };
   for(int i=0;i<2*n-1;i++)if(i+1!=m)record(x,i,i+1);
   for(int i=0;i<n;i++){
     int p=a[i];
     for(int r=1;r<L[i];r++){record(t,p,j);p=j++;}
     record(t,p,b[i]);
   }
   if(!table.solve())return;
   t=table.root(t);
   if(x>=0){
    x=table.root(x);
    if(t==x)return;
    for(int i=0;i<2*n;i++)for(int j=0;j<2*n;j++)if(table.root(table.l(i,j))==x&&(i+1!=j||j==m))return;
    for(int i=0;i<2*n;i++)for(int j=0;j<2*n;j++)if((i<m)==(j<m)&&table.root(table.l(i,j))==t)return;
   }
   cout<<n<<" "<<m;for(int i=0;i<n;i++)cout<<" "<<L[i]<<" "<<a[i]<<" "<<b[i];cout<<"\n";++passed;
 }
 void go(int i,int used){
  if(i==n){check();return;}
  for(int z=used;z;z&=z-1){
   int u=__builtin_ctz(z);
   if(i&&L[i]==L[i-1]&&u<a[i-1])continue;
   for(int y=used^(1<<u);y;y&=y-1){
     int v=__builtin_ctz(y);
     if((u<m)==(v<m)&&(L[i]==1||abs(u-v)==1))continue;
     a[i]=u;b[i]=v;
     go(i+1,used^(1<<u)^(1<<v));
   }
  }
 }
 void start(){
  k=0;
  for(int i=0;i<n;i++){cin>>L[i];k+=L[i];}
  calls=passed=0;
  for(m=1;m<=n;m++)go(0,(1<<(2*n))-1);
  for(int i=0;i<n;i++)cerr<<L[i];cerr<<" "<<calls<<" "<<passed<<endl;
 }
};
int main(){Gen g;while(cin>>g.n)g.start();return 0;}
