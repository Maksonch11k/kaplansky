#include "base.hpp"
#include <memory>
#include <array>
using U=uint64_t;
struct Tri:Audit{
   int index,xy;
   int map[3][30],xmask,ymask;
   W columns[3],tmp[64];
   long nn=0,links=0;
   int low(int z){return __builtin_ctz(z);}
   bool read(){
      if(!(cin>>index>>xy))return false;
      memset(map,-1,sizeof(map));int k=0;
      for(int q=0;q<3;++q){
         U v;cin>>v;for(;v;v&=v-1)map[q][low(v)]=k++;
      }
      assert(k==12);return true;
   }
   void dfs(int x,int y,int step){
      ++nn;
      if(!x){assert(!y);++opens;return;}
      int a=low(x);
      for(int m=y;m;m&=m-1){
         int j=low(m);
         if(j==a)continue;
         auto w=tmp[step].relation(P[a],P[12+j]);
         if(w.n&&eliminate(w))continue;
         if(w.n)eq.words.push_back(w);
         dfs(x^(1<<a),y^(1<<j),step+1);
         if(w.n)eq.words.pop_back();
      }
   }
   void solve(){
      ++links;eq.r=r=3;eq.words.clear();
      for(auto& c:columns)c.n=0;
      int h=24-2*xy;array<int,5> edges[25];
      int x=4095,y=4095;
      for(int l=0;l<h;++l){
          auto& [s,i,p,j,q]=edges[l];cin>>s>>i>>p>>j>>q;
          assert(cin&&s>=0&&s<=1&&map[i][p]>=0);
          int& used=s?y:x;
          int a=1<<map[i][p];
          assert(used&a);used^=a;
          if(i==1&&q==0){
             assert(j==2*s);
             columns[j].put(2+s);
             for(int z=0;z<p;z++)columns[j].put(1);
          }
      }
      assert(columns[0].n&&columns[2].n);
      for(int i=0;i<3;i++)for(int j=0;j<30;j++)if(map[i][j]>=0){
         int b=map[i][j];W t;
         for(int s=0;s<j;s++)t.put(1);
         B[b].product(t,columns[i]);
         for(int s=0;s<2;s++){
             W a;a.put(s+2);
             P[s*12+b].product(a,B[b]);
         }
      }
      for(int l=0;l<h;++l){
         auto [s,i,p,j,q]=edges[l];W f,z;
         for(int t=0;t<q;t++)f.put(1);
         z.product(f,columns[j]);
         auto w=tmp[l].relation(P[s*12+map[i][p]],z);
         if(w.n&&eliminate(w))return;
         if(w.n)eq.words.push_back(w);
      }
      dfs(x,y,h);
   }
};
int main(){
    auto t=make_unique<Tri>();
    while(t->read())t->solve();
    cout<<t->links<<" assignments "<<t->nn<<" nodes "<<t->trials<<" trials "<<t->opens<<" open"<<endl;
}
