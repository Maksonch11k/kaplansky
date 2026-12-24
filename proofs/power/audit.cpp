#if __has_include("../rectangle/base.hpp")
#include "../rectangle/base.hpp"
#else
#include "../../rectangle/base.hpp"
#endif
struct Check:Audit{
 int left=0,right=0,from[12],to[12];
 W C[12],V[12],Y[4],Z;
 bool word(W& w){
   int a,b;if(!(cin>>a>>b))return false;
   for(int i=0;i<abs(a);i++)w.put(a<0?-2:2);
   for(int i=0;i<abs(b);i++){
      w.put(b<0?2:1);w.put(b<0?-1:-2);
   }
   return true;
 }
 bool read(){
   int n;
   Z.put(3);
   for(int j=0;j<4;j++){
     if(!(cin>>n)){assert(!j);return false;}
     while(n--){
       W w;assert(word(w));C[left].product(Z,w);from[left++]=j;
     }
     cin>>n;
     while(n--){assert(word(V[right]));to[right++]=j;}
   }
   assert(left==12&&right==12);
   eq.r=r=3;
   R[0].put(1);R[0].put(1);R[0].put(-2);R[0].put(-2);eq.words.push_back({R[0].p,4});
   return true;
 }
 void go(int u,int v,int installed){
   ++calls;
   if(!u){++opens;return;}
   int i=-1;
   for(auto m=u;m;m&=m-1){
      int a=__builtin_ctz(m);
      if(!(installed>>from[a]&1))continue;
      if(i<0||Y[from[a]].n+C[a].n<Y[from[i]].n+C[i].n)i=a;
   }
   if(i<0){++shorts;return;}
   W p;p.product(C[i],Y[from[i]]);
   for(auto m=v;m;m&=m-1){
     int j=__builtin_ctz(m),h=to[j];
     if(h==from[i])continue;
     int k=eq.words.size();
     W q,w;
     if(installed>>h&1){
       q.product(V[j],Y[h]);auto t=w.relation(p,q);
       if(t.n&&eliminate(t))continue;
       if(t.n)eq.words.push_back(t);
     }else Y[h].invprod(V[j],p);
     go(u^(1<<i),v^(1<<j),installed|(1<<h));eq.words.resize(k);
   }
 }
};
int main(){
 int n=0;
 for(;;){
   auto p=make_unique<Check>();
   if(!p->read())break;
   p->go(4095,4095,1);
   cout<<++n<<" calls "<<p->calls<<" trials "<<p->trials<<" opens "<<p->opens<<" shorts "<<p->shorts<<endl;
   assert(!p->opens);
 }
 assert(n==4);
}
