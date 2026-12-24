#include<bits/stdc++.h>
#include "base.hpp"
struct Component {
 int n,L[9],nb,nv;
 unsigned mask;
 vector<pair<int,int>> pairs;
 W base[10],ports[36],b[12],v[12];
 vector<W> relations;
 void read(){
   assert(cin>>n>>mask);
   for(int i=0;i<n;i++)cin>>L[i];
   pairs.clear();for(int j=0;j<(4*n-__builtin_popcount(mask))/2;j++){
     int u,w;assert(cin>>u>>w);pairs.emplace_back(u,w);
   }
 }
 W factor(int u){
   W f;if(u&2)f.put(2);if(u&1)for(int j=0;j<L[u/4];j++)f.put(1);return f;
 }
 void solve(int flip){
   nb=nv=0;relations.clear();
   for(int i=0;i<n;i++){
     if(i){
       bool ok=false;
       for(auto [u,w]:pairs){
         u^=flip;w^=flip;
         if(u/4==i)swap(u,w);
         if(w/4!=i||u/4>=i)continue;
         base[i].invprod(factor(w),ports[u]);ok=true;break;
       }
       assert(ok);
     }
     for(int j=4*i;j<4*i+4;j++)ports[j].product(factor(j),base[i]);
     W h;for(int j=0;j<L[i];j++){b[nb++].product(h,base[i]);h.put(1);}
   }
   for(auto [u,w]:pairs){
     W tmp,z;
     Word t=tmp.relation(ports[u^flip],ports[w^flip]);
     if(!t.n)continue;
     for(int x:t)z.put(x);
     relations.push_back(z);
   }
   for(int j=0;j<4*n;j++)if(mask>>j&1)v[nv++]=ports[j^flip];
 }
};
struct Join:Audit{
 Component c[6];int nc;
 int from[12],to[12];W left[12],right[12],z;
 long rows=0,passed=0,balanced=0,anchors=0;
 void install(int d,const W& u){
   for(int i=0;i<12;i++){
     if(from[i]==d)B[i].product(left[i],u);
     if(to[i]==d)P[i].product(right[i],u);
   }
 }
 void dfs(int I,int J,int known){
   ++calls;
   if(!I){assert(!J);++opens;return;}
   int i=-1,j=-1;
   for(int k=0;k<12;k++)if(I>>k&1&&known>>from[k]&1){i=k;break;}
   if(i<0)for(int k=0;k<12;k++)if(J>>k&1&&known>>to[k]&1){j=k;break;}
   if(i<0&&j<0){
     int d=from[__builtin_ctz(I)];install(d,W{});dfs(I,J,known|(1<<d));return;
   }
   bool forward=i>=0;
   for(int m=forward?J:I;m;m&=m-1){
     int idx=__builtin_ctz(m);
     if(forward)j=idx;else i=idx;
     if(r==3&&from[i]==to[j])continue;
     int d=forward?to[j]:from[i],len=eq.words.size();W tmp;
     if(known>>d&1){
       auto w=tmp.relation(B[i],P[j]);
       if(w.n&&eliminate(w))continue;
       if(w.n)eq.words.push_back(w);
     }else{
       if(forward)tmp.invprod(right[j],B[i]);else tmp.invprod(left[i],P[j]);
       install(d,tmp);
     }
     dfs(I^(1<<i),J^(1<<j),known|(1<<d));
     eq.words.resize(len);
   }
 }
 void start(int d,int i,int j){
   ++anchors;
   r=eq.r=i<0?3:2;
   if(i<0){z.n=0;z.put(3);}
   else z.relation(c[d].v[j],c[d].b[i]);
   int u=0,v=0,I=4095,J=4095;
   for(int a=0;a<nc;a++){
     if(a==d&&i>=0){I^=1<<(u+i);J^=1<<(v+j);}
     for(int b=0;b<c[a].nb;b++){from[u]=a;left[u++].product(z,c[a].b[b]);}
     for(int b=0;b<c[a].nv;b++){to[v]=a;right[v++]=c[a].v[b];}
   }
   assert(u==12&&v==12);
   install(d,W{});dfs(I,J,1<<d);
 }
 void run(){
   ++rows;
   eq.r=r=2;eq.words.clear();
   for(int a=0;a<nc;a++)for(auto& R:c[a].relations){
     Word w{R.p,R.n};
     if(eliminate(w))return;
     eq.words.push_back(w);
   }
   ++passed;
   for(int d=0;d<nc;d++){
     int end=min(c[d].nb,13-c[d].nv);
     for(int i=0;i<end;i++)for(int j=0;j<c[d].nv;j++)start(d,i,j);
     if(c[d].nb+c[d].nv>12)return;
   }
   ++balanced;start(0,-1,-1);
 }
};
int main(){
 auto s=make_unique<Join>();
 while(cin>>s->nc){
   assert(s->nc>=2&&s->nc<=6);
   for(int j=0;j<s->nc;j++)s->c[j].read();
   for(int f=0;f<1<<(s->nc-1);f++){
     for(int j=0;j<s->nc;j++)s->c[j].solve((f<<1>>j&1)*2);
     s->run();
   }
   if(s->rows%20000==0)cerr<<s->rows<<' '<<s->passed<<' '<<s->balanced<<' '<<s->opens<<endl;
 }
 cout<<"rows "<<s->rows<<" compatible "<<s->passed<<" anchors "<<s->anchors<<" calls "<<s->calls<<" trials "<<s->trials<<" balanced "<<s->balanced<<" opens "<<s->opens<<endl;
 return s->opens!=0;
}
