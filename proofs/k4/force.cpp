#include "shift_witness.hpp"
#include "tail.hpp"
#include <cassert>
using U=uint64_t;
using namespace kap;
#include "shear.hpp"
#include "tail.hpp"
#include <iostream>
#include <chrono>
#include <sstream>
#include <cassert>
using namespace kap;
using namespace std;
struct W {
 int32_t p[256];int n=0;
 void put(int x){if(n&&p[n-1]==-x)--n;else{assert(n<256);p[n++]=x;}}
 void product(const W& a,const W& b){n=0;for(int i=0;i<a.n;i++)put(a.p[i]);for(int i=0;i<b.n;i++)put(b.p[i]);}
 void invprod(const W& a,const W& b){n=0;for(int i=a.n;i;)put(-a.p[--i]);for(int i=0;i<b.n;i++)put(b.p[i]);}
 Word relation(const W& a,const W& b){n=0;for(int i=0;i<a.n;i++)put(a.p[i]);for(int i=b.n;i;)put(-b.p[--i]);return Engine::root({p,n});}
 bool equal(const W& a)const{return n==a.n&&!memcmp(a.p,p,4*n);}
};
struct Audit{
 Shear shear;
 W A[5],B[12],R[16],P[60];
 Engine eng;Engine::Basis eq;
 EquationCache memo;
 TrialTable<2,7680> t2;TrialTable<3,3072> t3;
 Charts charts;
 long calls=0,hits=0,trials=0,opens=0,shorts=0;
 int r,h;
 bool eliminate(Word w){
    if(r==2&&charts.reject(eq,w))return true;
    EquationCache::Key key;
    bool ok=EquationCache::extend(key,w,r);
    for(auto v:eq.words)if(ok)ok=EquationCache::extend(key,v,r);
    if(ok){
      auto g=memo.lookup(key);if(g>=0){hits++;return g;}
      if(memo.subset(key))return true;
    }
    Shear::Pair s;
    bool saved=eq.words.size()==1&&s.prepare(eq.words[0],w);
    if(saved&&shear.known(s)){if(ok)memo.save(key,true);return true;}
    ++trials;
    bool bad=false;int n=eq.words.size();
    if(n>=r-1&&n<=7){
        Word words[8];copy_n(eq.words.begin(),n,words);words[n]=w;
        bad=r==2?t2.solve<true,true,true>(words,n+1,7680,true):t3.solve<true,true,true>(words,n+1,3072,true);
    }
    if(!bad){
        int result=eng.impose(eq,w);
        if(result==3)result=eng.certificate(true);
        bad=result>0;
    }
    if(saved&&bad)shear.save(s);
    if(ok)memo.save(key,bad);
    return bad;
 }
};

#include <algorithm>
#include <memory>
#include <array>
using U=uint64_t;
int bit(U a){assert(a);return __builtin_ctzll(a);}
int count(U x){return __builtin_popcountll(x);}
struct Triple : Audit {
   struct Block {int code;U mask;int lo;};
   int index,n,q,xy,nums,col[48],pos[48];
   Block block[12];
   U delta,xset,hold;
   W local[48],root[12],out;
   int mode=0;
   long nodes,term,checks,last,cap;
  using Contact=chain_witness::Contact;
  Contact edge[14];
  chain_witness::State state[14];
  long cut0=0,cut1=0,cut2=0,cut3=0;
  bool check(int t,int u,int v,U survivors,U future){
      if((delta>>u)&1)std::swap(u,v);
      edge[t]={col[u],col[v],pos[u],pos[v]};
      state[t+1]=state[t];
      return state[t+1].append(edge,t,edge[t],true);
  }
  int force(int t,U live,int& forced,int& mate){
      auto& w=state[t];
      if(!w.source)return 0;
      int h=w.source,eps=w.image==w.source?1:-1;
      int any=0;
      for(int l=0;l<t;l++)for(int rev=0;rev<=int(w.reverse);rev++){
          auto z=edge[l];
          if(rev)z={z.j,z.i,int(z.b+w.first),int(z.a+w.first+w.delta)};
          for(U f=block[z.i].mask&xset;f;f&=f-1){
               int a=bit(f),d=pos[a]-z.a;
               if((!d&&!rev)||d%h)continue;
               int e=z.b+eps*d;
               if(e<0||e>25)continue;
               int b=loc[z.j][0][e+30];
               if(b<0)continue;
               U pair=(U(1)<<a)|(U(1)<<b);
               if((live&pair)==pair){
                    if(!any)forced=a,mate=b;
                    any=1;continue;
               }
               bool seen=false;
               for(int m=0;m<t;m++){
                   auto q=edge[m];
                   if(q.i==z.i&&q.j==z.j&&q.a==pos[a]&&q.b==pos[b]){seen=true;break;}
               }
               if(!seen)return -1;
          }
      }
      return any;
  }
  int loc[12][2][96];
   bool read(){
      if(!(cin>>index>>n>>q>>xy))return false;
      assert(n<=12&&q>=1);
      shear.found=shear.probes=0;nodes=term=checks=opens=trials=hits=last=0;
      r=eq.r=2;eq.words.clear();
      delta=xset=nums=0;memset(loc,-1,sizeof(loc));
      auto token=[&](int i,int p,bool x){
         local[nums].n=0;
         if(x)local[nums].put(2);
         for(int j=0;j<p;++j)local[nums].put(1);
         col[nums]=i;pos[nums]=p;loc[i][int(x)][p+30]=nums;
         block[i].mask|=U(1)<<nums;
         (x?xset:delta)|=U(1)<<nums;
         ++nums;
      };
      for(int i=0;i<n;++i){
         int p;cin>>p;assert(cin&&p>0&&p<(1<<24));
         block[i]={p,0,nums};
         for(U f=p;f;f&=f-1)token(i,bit(f),true);
         for(U f=p^(p<<1)^(p<<2);f;f&=f-1)token(i,bit(f),false);
      }
      assert(count(delta)==24-2*xy&&count(xset)==12);
      return true;
   }
   void compute(int i){
      for(auto f=block[i].mask;f;f&=f-1){
         int a=bit(f);P[a].product(local[a],root[i]);
         if((xset>>a)&1){
         }
      }
   }
   void terminal(U mask,U bx,int step){
      ++last;
      if(!mask){++opens;return;}
      assert(count(bx)==count(mask));
      int b=bit(bx);
      W known,yy,tr,eqn;
      known.n=0;
      for(int a=1;a<local[b].n;++a)known.put(1);
      tr.product(known,root[col[b]]);
      if(step)yy.product(out,tr);
      for(U f=mask;f&&nodes<cap&&!opens;f&=f-1){
          ++nodes;
          int a=bit(f);
          if(!step){
             // The block at index 0 has exponent 0 in slot 0 and is normalized.
             assert(!tr.n);
             out=P[a];
          }else{
             auto word=eqn.relation(yy,P[a]);
             if(word.n&&eliminate(word))continue;
             if(word.n)eq.words.push_back(word);
             terminal(mask^(U(1)<<a),bx^(U(1)<<b),step+1);
             if(word.n)eq.words.pop_back();
             continue;
          }
          terminal(mask^(U(1)<<a),bx^(U(1)<<b),step+1);
      }
   }
   void go(U left,U active,U future,U free,int need,int unknown){
      if(nodes++>=cap||opens)return;
      const int t=12-xy-need;
      int a0=0,b0=0;
      int status=force(t,left|future,a0,b0);
      if(status<0){++cut0;return;}
      if(status>0){
          if(!need||!check(t,a0,b0,left|future,future)){++cut1;return;}
          assert((left>>a0&1)&&(left>>b0&1));
          ++cut2;
          go(left^(U(1)<<a0)^(U(1)<<b0),active,future,free,need-1,unknown);
          return;
      }
   choose:
      if(need==0){
          if(!future){++term;terminal(free|left,xset,0);}
          return;
      }
      if(!left||unknown>need)return;
      U all=left|future,remX=all&xset,remD=all&delta;
      int dx=count(remX)-need,dd=count(remD)-need;
      if(dx<0||dd<0)return;
      // Hall for the complete bipartite graph minus same-block pairs.
      int best=INT32_MAX,k=-1;
      for(int i=0;i<n;++i){
         U inside=all&block[i].mask;
         if(count(all^inside)<need)return;
         for(U f=left&inside;f;f&=f-1){
            int a=bit(f);
            bool isX=(xset>>a)&1;
            int partners=count((isX?remD:remX)&~inside);
            int slack=isX?dx:dd;
            int score=partners+3*slack+2*P[a].n;
            if(mode&1)score=partners+(slack?2:0)+4*P[a].n;
            if(mode&2)score=partners+slack*20+P[a].n;
            if(mode&4)score+=isX?0:128;
            if(score<best){best=score;k=a;}
         }
      }
      assert(k>=0);
      U pairs=(((xset>>k)&1)?remD:remX)&~block[col[k]].mask;
      U u=U(1)<<k;
      int prev=-1;
      for(int i=-1;i<n&&nodes<cap&&!opens;++i){
          U group=i<0?left:block[i].mask;
          if(i>=0){
             if(!(group&future)||prev==block[i].code)continue;
             prev=block[i].code;
          }
          if(i<0&&unknown==need)continue;
          for(U f=pairs&group;f&&nodes<cap&&!opens;f&=f-1){
             int a=bit(f);U v=U(1)<<a;
             ++checks;
             if(!check(12-xy-need,k,a,(all^u^v),future))continue;
             if(i<0){
                 W tmp;
                 auto w=tmp.relation(P[a],P[k]);
                 if(w.n&&eliminate(w))continue;
                 if(w.n)eq.words.push_back(w);
                 go(left^u^v,active,future,free,need-1,unknown);
                 if(w.n)eq.words.pop_back();
             }else{
                 root[i].invprod(local[a],P[k]);
                 compute(i);
                 bool bad=false;
                 for(U d=group;d&&!bad;d&=d-1){
                    int j=bit(d);
                    U old=active&(((xset>>j)&1)?xset:delta);
                    for(;old;old&=old-1)if(P[j].equal(P[bit(old)])){bad=true;break;}
                 }
                 if(!bad)go((left^u)|(group^v),active|group,future^group,free,need-1,unknown-1);
             }
          }
      }
      if(((xset>>k)&1)?dx:dd){
          left^=u;free|=u;
          if(nodes<cap&&!opens){++cut3;goto choose;}
      }
   }
   void solve(){
      root[0].n=0;compute(0);
      go(block[0].mask,block[0].mask,(xset|delta)^block[0].mask,0,12-xy,n-1);
   }
};
int main(int argc,char**argv){
 auto z=make_unique<Triple>();
 z->cap=argc>1?atol(argv[1]):100000;
 z->mode=argc>2?atoi(argv[2]):0;
 while(z->read()){
  auto t=clock();z->solve();
  cout<<z->index<<" "<<z->n<<" "<<z->q<<" "<<z->xy<<" "<<z->nodes<<" "<<z->checks<<" "<<z->term<<" "<<z->last<<" "<<z->opens<<" "<<(z->nodes<z->cap)<<" "<<double(clock()-t)/CLOCKS_PER_SEC<<" "<<z->trials<<" "<<z->hits<<" "<<z->cut0<<" "<<z->cut1<<" "<<z->cut2<<" "<<z->cut3<<" "<<z->shear.probes<<" "<<z->shear.found<<endl;
 }
}
