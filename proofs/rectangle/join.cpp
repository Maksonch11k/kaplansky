#include "base.hpp"
struct Component {
 int n,s;uint64_t mask;
 vector<pair<int,int>> pairs;
 W base[12],ports[44],b[12],v[12];
 int nb=0,nv=0;
 vector<W> relations;
 bool read(){
  if(!(cin>>n>>s>>mask))return false;
  for(int j=0;j<(4*n-__builtin_popcountll(mask))/2;j++){
    int u,w;cin>>u>>w;pairs.push_back({u,w});
  }
  return true;
 }
 void install(int i){
   for(int a=0;a<4;a++){
    W f;if(a&2)f.put(2);if(a&1){f.put(1);if(i==s)f.put(1);}
    ports[4*i+a].product(f,base[i]);
   }
 }
 void solve(int flip){
   nb=nv=0;relations.clear();install(0);
   bool known[11]={true};
   for(int i=1;i<n;i++){
     for(auto [u,w]:pairs){
       u^=flip;w^=flip;
       if(u/4==i)swap(u,w);
       if(w/4!=i||u/4>=i)continue;
       W f;if(w&2)f.put(2);if(w&1){f.put(1);if(i==s)f.put(1);}
       base[i].invprod(f,ports[u]);install(i);known[i]=true;break;
     }
     assert(known[i]);
   }
   for(auto [u,w]:pairs){
     W tmp,z;
     Word t=tmp.relation(ports[u^flip],ports[w^flip]);
     if(!t.n)continue;
     for(int x:t)z.put(x);
     relations.push_back(z);
   }
   for(int i=0;i<n;i++){
     b[nb++]=base[i];
     if(i==s){
       W t;t.put(1);b[nb++].product(t,base[i]);
     }
   }
   for(int j=0;j<4*n;j++)if(mask>>j&1)v[nv++]=ports[j^flip];
 }
};
struct Join:Audit{
 long rows=0,passed=0;
 void run(Component& a,Component& b){
   ++rows;
   eq.r=r=2;eq.words.clear();
   assert(a.nb+b.nb==12&&a.nv+b.nv==12&&a.nb>b.nv&&b.nb<b.nv);
   for(auto f:{&a,&b})for(auto& R:f->relations){
     Word w{R.p,R.n};
     if(eliminate(w))return;
     eq.words.push_back(w);
   }
   ++passed;
   for(int l=0;l<a.nv;l++)P[l]=a.v[l];
   for(int i=0;i<=b.nv;i++)for(int j=0;j<a.nv;j++){
     W z;z.relation(a.v[j],a.b[i]);
     for(int l=0;l<a.nb;l++)B[l].product(z,a.b[l]);
     // i indexes the first B of the larger component sent internally.
     // Each other B with no admissible internal image must cross.
     int forced=i;
     for(int u=i+1;u<a.nb;u++){
       bool ok=false;
       for(int v=0;v<a.nv;v++)if(v!=j){
         W tmp;auto w=tmp.relation(B[u],a.v[v]);
         if(!w.n||!eliminate(w)){ok=true;break;}
       }
       if(!ok){++forced;if(forced>b.nv)break;}
     }
     if(forced>b.nv)continue;
     ++opens;
   }
 }
};
int main(){
 auto s=make_unique<Join>();
 while(1){
  Component a,b;if(!a.read())break;
  assert(b.read());a.solve(0);
  for(int f:{0,2}){b.solve(f);s->run(a,b);}
 }
 cout<<"rows "<<s->rows<<" compatible "<<s->passed<<" trials "<<s->trials<<" opens "<<s->opens<<endl;
 return s->opens!=0;
}
